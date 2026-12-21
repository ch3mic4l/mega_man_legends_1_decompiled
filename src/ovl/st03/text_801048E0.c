/* DATA-OK: decompiled code, not game data. The hex literals are record offsets, flag masks and addresses read from the asm; the 1,024-literal limit is passed only because the file is long and commented. */
#include "common.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "ovl/titlectl.h"
#include "objhdr.h"
#include "psyq/libc.h"
#include "scene.h"
#include "memmap.h"
#include "playerpos.h"
#include "plwork.h"
#include "actorhelpers.h"
#include "mojislot.h"
#include "stage_id.h"
void Stg_spawn_list_by_index(s32);
s32 Chase_step_toward_player(void *, u8 *);
void St03_dispatch_particle(StgRec *);
void Stg_particle_emitter_step(StgRec *);
void Stg_particle_fade_step(StgRec *);
void Camera_step_scene_script(void);
void Scene_step_script_record(void);
void Stg_leash_obj_hover(StgRec *);
s16 Stg_near_move_speed(StgRec *, s32);
void Moji_work_stop_all(void);
s32 Moji_start_stage_message(s32, s32);
extern s8 Game_work;
void Pool_defer_class60_free(u8 *rec);
void Pool_release_small_effect(u8 *rec);
void Pool_defer_class20_free(u8 *rec);
extern u8 St03_pool_20_handler_rows[];
extern u8 St03_pool_40_handler_rows[];
extern u8 St03_pool_60_handlers[];
extern u8 St03_effect_kind_handlers[];
extern u8 St03_pool_C0_handlers[];
extern u8 St03_pool_E0_handlers[];
void Stg_install_kind_handlers(void);
s32 Sce_flag_test(u32);
extern TitleCtl D_800989F8;
extern s8 D_800C1B61[];
extern s8 D_800C1B62[];
extern u32 St03_area_handler_rows[];
extern u32 St03_entry_scene_handlers[];
typedef s32 TitleFnR(TitleCtl *);
void Stg_area_handler_run(void);
void St03_spawn_area_list_11_unless_flag_2(TitleCtl *h);
void St03_spawn_actor_list_16_4F58_0(TitleCtl *h);
void St03_spawn_actor_list_12_4F58_1(TitleCtl *h);
u8 *Pool_take_class20_actor(void);
void St03_spawn_kind_09_actor_4F7C_0(TitleCtl *h);
void St03_spawn_actor_list_15_4F7C_2(TitleCtl *h);
void St03_idle_area_entry_4FA0_0(TitleCtl *ctl);
void St03_spawn_actor_list_15_4FA0_2(TitleCtl *h);
void St03_spawn_actor_list_17_4FC4_0(TitleCtl *h);
void Stg_area_spawn_list_18_once(TitleCtl *h);
void St03_spawn_actor_list_19_4FC4_2(TitleCtl *h);
void St03_idle_area_entry_4FE8_0(TitleCtl *ctl);
void St03_spawn_actor_list_13_4FE8_1(TitleCtl *h);
void St03_spawn_actor_list_15_4FE8_2(TitleCtl *h);
void St03_spawn_actor_list_1A_500C_0(TitleCtl *h);
void St03_spawn_actor_list_1B_500C_1(TitleCtl *h);
void St03_spawn_actor_list_1C_500C_2(TitleCtl *h);
void St03_spawn_area_list_1D(TitleCtl *h);
void St03_spawn_area_list_1E(TitleCtl *h);
void St03_spawn_area_list_1F(TitleCtl *h);
void Stg_area_spawn_list_20_once(TitleCtl *h);
void St03_spawn_area_list_21(TitleCtl *h);
void St03_spawn_area_list_22_a(TitleCtl *h);
void St03_spawn_actor_list_23_5078_1(TitleCtl *h);
void St03_spawn_actor_list_24_5078_2(TitleCtl *h);
void St03_spawn_area_list_22_b(TitleCtl *h);
void St03_spawn_actor_list_23_509C_1(TitleCtl *h);
void St03_spawn_actor_list_24_509C_2(TitleCtl *h);
s32 Stg_flag_1FF_set(TitleCtl *h);
extern u32 St03_landing_effect_handles[];
void St03_set_forest_landing_effects_state_2(void);
extern u32 St03_dispatch_f04_handlers[];
void Stg_dispatch_f04(StgRec *obj);
void Stg_step_camera_and_scene_scripts(StgHdlRec *scene);
extern u32 St03_dispatch_f04_b_handlers[];
void Stg_dispatch_f04_b(StgRec *obj);
extern u32 St03_dispatch_f04_c_handlers[];
void Stg_dispatch_f04_c(StgRec *obj);
void St03_idle_flag_45_scene_cue(StgHdlRec *scene);
extern u8 D_800C4C48[];
extern SVECTOR St03_forest_approach_turn_target;

/* Set the player's starting pose, wait for the scene cue, then
 * turn toward the target and start the scripted walk. */
void Stg_step_forest_approach_player(StgRec *rec) {
    PL_WORK *player = (PL_WORK *)rec; /* the handler table St03_cue_player_handlers passes the record; this one is the player's work */
    SceneRec *scene = (SceneRec *)D_800C4C48;
    SVECTOR target;
    s32 turn;

    switch (*(s8 *)&player->f0D) { /* lb: the original reads the state byte signed */
    case 0:
        player->savedPos.x = 0x174B;
        player->savedPos.y = -1;
        player->savedPos.z = 0x4DA0;
        player->savedRot.y = 0x524;
        player->savedRot.x = 0;
        player->savedRot.z = 0;
        player->savedFix.x = (u32)(s32)player->savedPos.x << 16;
        player->savedFix.y = (u32)(s32)player->savedPos.y << 16;
        player->savedFix.z = (u32)(s32)player->savedPos.z << 16;
        player->f0D++;
        /* fallthrough */
    case 1:
        player->f448 = 0x30;
        player->f184 = 0;
        player->f0D++;
        break;
    case 2:
        if (scene->second_selector == 3) {
            player->f0D++;
        }
        break;
    case 3:
        target = St03_forest_approach_turn_target;
        turn = Bearing_step_yaw((SVECTOR *)&player->pos, &target, player->rot.y, 0x40);
        player->savedRot.y = (player->savedRot.y + turn) & 0xFFF;
        if ((s16)turn == 0) {
            player->f448 = 0xC;
            player->f0E = 0xA;
            player->f0D++;
        }
        break;
    case 4:
        if (--player->f0E == 0) {
            player->f0D++;
        }
        break;
    case 5:
        Player_move_saved_position(player, 0x50, 0, 0);
        break;
    }
}

extern u32 St03_cue_player_handlers[];

/* Calls the handler St03_cue_player_handlers[f0C](rec), then Math_round_fixed_to_s16 on the words at +0x428 and +0x438,
 * and again on the word at +0x1C and pos. */
void Stg_cue_player_run(StgRec *rec) {
    PS1_FN(StgFn, St03_cue_player_handlers[rec->f0C])(rec);
    Math_round_fixed_to_s16(((PlSavedMotionArr *)rec)->savedFix.values, ((PlSavedMotionArr *)rec)->savedPos.values); /* PS1-layout */
    Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values); /* PS1-layout */
}

void Camera_init_scene_motion(s32 offset_x, s32 offset_y, s32 offset_z);
extern s8 Player_work_kind;
extern u8 D_800B51B9;
extern s32 D_800B51BC;
extern u32 D_800BC7F0;
extern u8 St03_flag_45_camera_commands[];
extern u8 St03_flag_45_scene_cues[];

/* Calls Camera_init_scene_motion(0, 0, 0), points D_800BC7F0 at St03_flag_45_camera_commands and fA4 at St03_flag_45_scene_cues, then sets
 * Player_work_kind = 3, D_800B51B9 = 0 and D_800B51BC = 0. */
void St03_init_scene_camera_and_player_mode(StgHdlRec *scene) {
    Camera_init_scene_motion(0, 0, 0);
    D_800BC7F0 = PS1_A(St03_flag_45_camera_commands);
    scene->script_record = PS1_A(St03_flag_45_scene_cues);
    Player_work_kind = 3;
    D_800B51B9 = 0;
    D_800B51BC = 0;
}

/* When f08 is not 0xFF: calls the handler in word +4 of the record that fA4 points to, passing
 * the record. */
void Stg_run_row_handler(StgHdlRec *scene) {
    if (scene->first_selector != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, scene->script_record)[1])(scene);
    }
}

void Cd_enqueue_2(s32, s32, s32);
s32 Scene_check_skip_request(void);
void Fog_first_setup(void);
void Camera_reset_to_player(void);
s32 Actor_end_check(u8 *);
void Actor_work_clear(u8 *);
void Moji_stop_slot(s32 slot);
extern u8 D_800A395C;
extern s8 D_800C1B91;

/* Per frame: a switch on f04. Case 0 calls St03_init_scene_camera_and_player_mode and adds 1 to f04 once
 * Actor_end_check(Player_work) is nonzero. Case 1 adds 1 to f04 when the byte at fA4's target is
 * 0xFF, then sets f04 = 0xA when Scene_check_skip_request() is nonzero, and falls into case 2. Case 2 calls
 * Stg_run_row_handler(rec), Stg_cue_player_run(Player_work), Camera_step_scene_script() and Scene_step_script_record(), then sets
 * f04 = 0xB if f04 is still 2. Case 10 calls Moji_stop_slot(0), Cd_enqueue_2(0, 1, 0),
 * Fog_first_setup(), sets D_800A395C = 1, calls Camera_reset_to_player(), clears mask 0x01 of f06 in the
 * record at f24 and adds 1 to f04. Case 11 calls Actor_work_clear(Player_work), sets D_800C1B91 = 1
 * and f00 = 0, and calls Sce_flag_set(0x45). */
void St03_step_skippable_scene_end_flag_45(StgHdlRec *scene) {
    /* the state byte f04, the flag byte f00 and the link f24 are StgRec fields of the same record: cast at each use (no second pointer local) */
    switch (((StgRec *)scene)->f04) {
    case 0:
        if (Actor_end_check(Player_work) != 0) {
            St03_init_scene_camera_and_player_mode(scene);
            ((StgRec *)scene)->f04++;
        }
        break;
    case 1:
        if (PS1_P(u8, scene->script_record)[0] == 0xFF) {
            ((StgRec *)scene)->f04++;
        }
        if (Scene_check_skip_request() != 0) {
            ((StgRec *)scene)->f04 = 0xA;
        }
        /* fallthrough */
    case 2:
        Stg_run_row_handler(scene);
        Stg_cue_player_run((StgRec *)Player_work);
        Camera_step_scene_script();
        Scene_step_script_record();
        if (((StgRec *)scene)->f04 == 2) {
            ((StgRec *)scene)->f04 = 0xB;
        }
        break;
    case 10:
        Moji_stop_slot(0);
        Cd_enqueue_2(0, 1, 0);
        Fog_first_setup();
        D_800A395C = 1;
        Camera_reset_to_player();
        PS1_P(StgRec, ((StgRec *)scene)->f24)->f06 &= 0xFE;
        ((StgRec *)scene)->f04++;
        break;
    case 11:
        Actor_work_clear(Player_work);
        D_800C1B91 = 1;
        ((StgRec *)scene)->f00 = 0;
        Sce_flag_set(0x45);
        break;
    }
}

/* St03_init_skip_52A_scene_scripts_and_actors installs St03_skip_52A_scene_cues, whose cue rows share this empty callback. */
void St03_idle_flag_52A_scene_cue(StgHdlRec *scene) {}

void Scene_advance_script_record(void);
extern u32 Scene_slot_actors[];
extern u32 D_800C4C70;
extern u32 D_80098A58;

/* Position the player for the forest dialogue and face each actor
 * at its cue. Advance after each of the player's two lines finishes. */
void Stg_step_forest_dialog_player(StgRec *rec) {
    PL_WORK *player = (PL_WORK *)rec;
    SceneRec *scene = (SceneRec *)D_800C4C48;

    switch ((s8)player->f0D) {
    case 0:
        player->savedPos.x = 0x16F7;
        player->savedPos.y = -1;
        player->savedPos.z = 0x4E9A;
        player->savedRot.y = 0xC1C;
        player->f448 = 0x30;
        player->savedRot.x = 0;
        player->savedRot.z = 0;
        player->f184 = 0;
        player->savedFix.x = (u32)player->savedPos.x << 16;
        player->savedFix.y = (u32)player->savedPos.y << 16;
        player->savedFix.z = (u32)player->savedPos.z << 16;
        player->f0D++;
        break;
    case 1:
        player->savedRot.y = (player->savedRot.y + Bearing_step_yaw((SVECTOR *)&player->pos, (SVECTOR *)&PS1_P(StgMove, D_800C4C70)->pos, player->rot.y, 0x800)) & 0xFFF;
        player->f0D++;
        /* fallthrough */
    case 2:
        if (scene->second_selector == 1) {
            Moji_start_stage_message(0, 0xB3);
            player->f0D++;
        }
        break;
    case 4:
        if (scene->second_selector == 5) {
            player->savedRot.y = (player->savedRot.y + Bearing_step_yaw((SVECTOR *)&player->pos, (SVECTOR *)&PS1_P(StgMove, Scene_slot_actors[0])->pos, player->rot.y, 0x800)) & 0xFFF;
            player->f0D++;
        }
        break;
    case 5:
        if (scene->second_selector == 6) {
            Moji_start_stage_message(0, 0xB8);
            player->f0D++;
        }
        break;
    case 3:
    case 6:
        if (!(D_80098A58 & 0x08000000)) {
            player->f0D++;
            Scene_advance_script_record();
        }
        break;
    }
}

extern u32 St03_scene_player_handlers[];

/* Calls the handler St03_scene_player_handlers[f0C](rec), then Math_round_fixed_to_s16 on the words at +0x428 and +0x438,
 * and again on the word at +0x1C and pos. */
void Stg_cue_player_run_b(StgRec *rec) {
    PS1_FN(StgFn, St03_scene_player_handlers[rec->f0C])(rec);
    Math_round_fixed_to_s16(((PlSavedMotionArr *)rec)->savedFix.values, ((PlSavedMotionArr *)rec)->savedPos.values); /* PS1-layout */
    Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values); /* PS1-layout */
}

u8 *Scene_spawn_record(u8 *spawn_record);
extern u8 St03_skip_52A_camera_commands[];
extern u8 St03_skip_52A_spawn_records[];
extern u8 St03_skip_52A_scene_cues[];

/* Calls Camera_init_scene_motion(0, 0, 0), points D_800BC7F0 at St03_skip_52A_camera_commands and fA4 at St03_skip_52A_scene_cues, clears
 * mask 0x20 of byte 6 of the record returned by Scene_spawn_record(St03_skip_52A_spawn_records), calls
 * Scene_spawn_record(St03_skip_52A_spawn_records + 0x14), then sets Player_work_kind = 3, D_800B51B9 = 0 and D_800B51BC = 0. */
void St03_init_skip_52A_scene_scripts_and_actors(StgHdlRec *scene) {
    u8 *rec;

    Camera_init_scene_motion(0, 0, 0);
    D_800BC7F0 = PS1_A(St03_skip_52A_camera_commands);
    scene->script_record = PS1_A(St03_skip_52A_scene_cues);
    rec = Scene_spawn_record(St03_skip_52A_spawn_records);
    rec[6] = rec[6] & 0xDF;
    Scene_spawn_record(St03_skip_52A_spawn_records + 0x14);
    Player_work_kind = 3;
    D_800B51B9 = 0;
    D_800B51BC = 0;
}

/* When f08 is not 0xFF: calls the handler in word +4 of the record that fA4 points to, passing
 * the record. */
void Stg_run_row_handler_b(StgHdlRec *scene) {
    if (scene->first_selector != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, scene->script_record)[1])(scene);
    }
}

void Camera_reset_behind_player(void);

/* Step of the title controller of the st03 screen (a switch on the state byte f04): state 0 waits for Actor_end_check, runs
 * St03_init_skip_52A_scene_scripts_and_actors and Camera_step_scene_script and goes on; state 1 goes on when the callback's first byte is 0xFF and jumps to state 10
 * when Scene_check_skip_request reports an input, and falls into state 2, which runs Stg_run_row_handler_b, Stg_cue_player_run_b for the player,
 * Camera_step_scene_script and Scene_step_script_record and moves to state 11 if the state is still 2; state 10 starts the leave (Moji_stop_slot,
 * Cd_enqueue_2, Camera_reset_to_player, Pool_defer_class20_free for the object at f28, f08 = 8 on the one at f24, Sce_flag_set with 0x52A);
 * state 11 hands the player back (Actor_work_clear), runs Camera_reset_behind_player and clears f00. */
void St03_step_skippable_scene_skip_flag_52A(StgHdlRec *ctl) {
    u32 link; /* one local holds each linked object's address in turn (f28, then f24); two reads straight into the calls give 3 differing lines */
    /* the state byte f04, the flag byte f00 and the links f24/f28 are StgRec fields of the same record: cast at each use */
    switch (((StgRec *)ctl)->f04) {
    case 0:
        if (Actor_end_check(Player_work) != 0) {
            St03_init_skip_52A_scene_scripts_and_actors(ctl);
            Camera_step_scene_script();
            ((StgRec *)ctl)->f04++;
        }
        break;
    case 1:
        if (PS1_P(u8, ctl->script_record)[0] == 0xFF) {
            ((StgRec *)ctl)->f04++;
        }
        if (Scene_check_skip_request() != 0) {
            ((StgRec *)ctl)->f04 = 0xA;
        }
        /* fallthrough */
    case 2:
        Stg_run_row_handler_b(ctl);
        Stg_cue_player_run_b((StgRec *)Player_work);
        Camera_step_scene_script();
        Scene_step_script_record();
        if (((StgRec *)ctl)->f04 == 2) {
            ((StgRec *)ctl)->f04 = 0xB;
        }
        break;
    case 10:
        Moji_stop_slot(0);
        Cd_enqueue_2(0, 1, 0);
        D_800A395C = 1;
        Camera_reset_to_player();
        link = ((StgRec *)ctl)->f28;
        Pool_defer_class20_free(PS1_P(u8, link));
        link = ((StgRec *)ctl)->f24;
        PS1_P(StgRec, link)->f08 = 8;
        Sce_flag_set(0x52A);
        ((StgRec *)ctl)->f04++;
        break;
    case 11:
        Actor_work_clear(Player_work);
        D_800A395C = 1;
        Camera_reset_behind_player();
        ((StgRec *)ctl)->f00 = 0;
        break;
    }
}

void Actor_anim_select_yaw_pose(u8 *, s32, s32);
void Actor_anim_tick_b(void *);
void Shadow_queue_actor(u8 *actor, s32 flags8, s32 div64, s32 top2);
void Stg_face_near_obj_step(StgRec *);
extern u32 St03_roamer_frame_handlers[];
extern u16 Game_stage;

/* Per frame: when Game_stage is 5, calls Stg_face_near_obj_step(rec) and returns. Otherwise copies fAC to
 * fAD, saves pos, fix and rot into pos2, fix2 and rot2, sets f15E = 0x4210, stores rand() in the
 * halfword sub.f2 and calls St03_roamer_frame_handlers[f08](rec). Then calls Actor_anim_select_yaw_pose(rec, fAC, 0) if fAD
 * differs from fAC, else Actor_anim_tick_b(rec). Calls Shadow_queue_actor(rec, 0x30, 0x200, 0) when f00
 * mask 0x02 is set and tail flags mask 0x20 is clear. When f00 mask 0x01 and tail flags mask
 * 0x02 are set, copies pos to the tail position at +0x354, lowers its y by 0x28 and calls
 * Nearobj_append_single. Finally clears the word at +0x35C. */
void Stg_roamer_frame(StgRec *rec) {
    StgTail348 *sub;
    StgPos *tp;
    u8 cur; /* codegen: a u32 or an s32 local each gives 2 differing lines (formlint) */

    if (Game_stage == STAGE_AREA(STAGE_DOWNTOWN, 0)) {
        Stg_face_near_obj_step(rec);
        return;
    }
    rec->prev_anim_id = rec->anim_id;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    rec->f15E = 0x4210;
    STG_SET_BYTE_PAIR_HALF(rec->sub.f2, rec->sub.cnt, rand());
    PS1_FN(StgFn, St03_roamer_frame_handlers[rec->f08])(rec);
    cur = rec->anim_id;
    sub = (StgTail348 *)((u8 *)rec + 0x348); /* PS1-layout: the StgSub and the tail (+0xC position, +0x14 flags/link) from the record base */
    if (rec->prev_anim_id != cur) {
        Actor_anim_select_yaw_pose((u8 *)rec, cur, 0);
    } else {
        Actor_anim_tick_b(rec);
    }
    if ((rec->f00 & 2) && !(sub->flags & 0x20)) {
        Shadow_queue_actor((u8 *)rec, 0x30, 0x200, 0);
    }
    if ((rec->f00 & 1) && (sub->flags & 2)) {
        tp = (StgPos *)((u8 *)sub + 0xC);
        *tp = rec->pos;
        tp->y -= 0x28;
        Nearobj_append_single((u8 *)tp, 0x28, 0, 0x8000, rec->f01, (u8 *)sub + 0x14 /* PS1-layout */,
                      (u16)((StgSubTail *)sub)->countdown | 0x04000000, 0x800000, 0x80);
    }
    *(u32 *)((u8 *)sub + 0x14) = 0; /* PS1-layout: the word f14/f16 of the tail */
}

void Table_lookup_entry_stage(u8 *, u8 *);
void Chase_init(u8 *, u8, u32);
extern u32 D_80098844;
/* Mode slot 0 (init) of the roaming actor (st03 St03_roamer_frame_handlers): sets f00 mask 0x02, its facing from f0C (not for kind f03 & 0xF0 ==
 * 0x50), group flags 0xE, the life f6E/fB0/fB2 from descriptor byte 8 and the ground height; the kind picks the first f09 state
 * and animation. With f0C set it links a child from Pool_take_class60_actor at sub.u38.link, 0x64 above it. Colour 0x4210 last. */
void Stg_roamer_init(StgRec *obj) {
    StgTail348 *sub;
    StgRec *child;

    obj->f00 |= 2;
    sub = (StgTail348 *)((u8 *)obj + 0x348); /* PS1-layout */
    if ((obj->f03 & 0xF0) != 0x50) {
        obj->rot_x = 0;
        obj->rot_z = 0;
        obj->f56 = ((u32)(s32)obj->f0C << 9) & 0xE00;
    }
    STG_SET_HALF_PAIR(obj->f64, obj->f66, 0, 0);
    obj->f0C = obj->f0C & 0xF0;
    Table_lookup_entry_stage((u8 *)obj, 0);
    obj->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(obj, 0x200, 0);
    sub->flags = 0xE;
    STG_SET_HALF_PAIR(sub->timer, sub->f6, 0, 0);
    STG_SET_HALF_PAIR(obj->f350, obj->f352, 0, 0);
    STG_SET_HALF_PAIR(obj->f35C, obj->f35E, 0, 0);
    STG_SET_HALF_PAIR(obj->f360, obj->f362, 0, 0);
    Chase_init((u8 *)obj + 0x36C /* PS1-layout */, 0, -0x60);
    sub->f34 = 0x7FFFFFFF;
    {
        s32 entry8 = PS1_P(u8, PS1_P(u32, D_80098844)[obj->f02])[8];
        obj->f78 = 0;
        obj->f6E = entry8;
        obj->fB0 = entry8;
        obj->fB2 = entry8;
    }
    if ((obj->f03 & 0xF0) != 0x50) {
        s32 ground = Record_height_probe((u8 *)obj);
        obj->pos.y = ground;
        obj->f20 = (u32)ground << 16;
    }
    obj->f08 = 1;
    switch (obj->f03 & 0xF0) {
    case 0x00:
        obj->f09 = 0;
        Actor_anim_select_yaw_pose((u8 *)obj, 0, 0);
        break;
    case 0x10:
        obj->f09 = 0xE;
        Actor_anim_select_yaw_pose((u8 *)obj, 1, 0);
        break;
    case 0x20:
        obj->f09 = 0xD;
        Actor_anim_select_yaw_pose((u8 *)obj, 0xC, 0);
        break;
    case 0x30:
        obj->f09 = 0x10;
        obj->f00 &= 0xFD;
        sub->flags = (sub->flags & 0xFFF9) | 0x20;
        Actor_anim_select_yaw_pose((u8 *)obj, 0xA, 0);
        break;
    case 0x40:
        obj->f09 = 0xF;
        obj->f0D = 0;
        obj->f00 &= 0xFD;
        sub->flags = (sub->flags & 0xFFF9) | 0x20;
        Actor_anim_select_yaw_pose((u8 *)obj, 0, 0);
        break;
    case 0x50:
        obj->f09 = 0xB;
        Actor_anim_select_yaw_pose((u8 *)obj, 0x25, 0);
        break;
    }
    STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
    obj->f03 = obj->f03 & 0xF;
    if (obj->f0C != 0) {
        /* NEEDED: the link is reread from sub->u38.link at each store; a local copy of it gives 752 B against 820 B, 47 differing lines. */
        sub->u38.link = PS1_A(Pool_take_class60_actor());
        if (sub->u38.link != 0) {
            PS1_P(StgRec, sub->u38.link)->f00 = 1;
            PS1_P(StgRec, sub->u38.link)->f02 = 6;
            PS1_P(StgRec, sub->u38.link)->f03 = 0x80;
            PS1_P(StgRec, sub->u38.link)->pos.x = obj->pos.x;
            PS1_P(StgRec, sub->u38.link)->pos.y = (u16)obj->pos.y - 0x64;
            PS1_P(StgRec, sub->u38.link)->pos.z = obj->pos.z;
            child = PS1_P(StgRec, sub->u38.link);
            child->f1C = (u32)(s32)child->pos.x << 16;
            child = PS1_P(StgRec, sub->u38.link);
            child->f20 = (u32)(s32)child->pos.y << 16;
            child = PS1_P(StgRec, sub->u38.link);
            child->f24 = (u32)(s32)child->pos.z << 16;
            PS1_P(StgRec, sub->u38.link)->f08 = 4;
            PS1_P(StgRec, sub->u38.link)->f9C = 0x20;
            PS1_P(StgRec, sub->u38.link)->fA0 = 0x10;
        }
    }
    obj->f15E = 0x4210;
}

s32 Stg_drift_pick_weighted(StgRec *);
s32 Stg_roamer_check_hit(StgRec *);

/* Mode slot 1 (per-frame step) of the roaming actor (st03 St03_roamer_frame_handlers): with group flag 0x04 runs Stg_roamer_check_hit (the pick filter),
 * then its f09 behaviour (St03_roamer_mode_handlers[f09]). When group flag 0x01 says the behaviour ended, picks the next f09 from the current one
 * (Stg_drift_pick_weighted on 1, Pool_defer_class20_free frees it on 8) and clears the phase. Keeps a linked child 0x64 above it; counts
 * sub.fA down. */
void Stg_roamer_step(StgRec *rec) {
    StgTail348 *sub;

    sub = (StgTail348 *)((u8 *)rec + 0x348); /* PS1-layout: the tail from the record base */
    if (rec->sub.flags & 4) {
        Stg_roamer_check_hit(rec);
    }
    PS1_FN(StgFn, St03_roamer_frame_handlers[3 + rec->f09])(rec); /* the handler table starts at St03_roamer_mode_handlers, entry 3 of St03_roamer_frame_handlers */
    if (rec->sub.flags & 1) {
        switch (rec->f09) {
        case 8:
            Pool_defer_class20_free((u8 *)rec);
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
            break;
        case 5:
        case 6:
        case 7:
            /* NEEDED (formlint): f03 read here and twice below; cached, 35 differing lines, size 620 -> 612 B. */
            if (rec->f03 < 2) {
                if (rec->f0C == 0) {
                    goto set_mode_3;
                }
            }
            goto set_mode_2;
        case 9:
        case 10:
        case 11:
            if (rec->f6E > 0) {
                rec->f66 = 0x80;
                rec->f09 = 5;
            } else {
                sub->flags &= 0xFFFB;
                rec->f09 = 8;
            }
            goto clear_state;
        case 13:
        case 14:
            if (rec->f0D != 0) {
                rec->f0D = rec->f0D - 1;
                goto clear_state;
            }
            /* fall through */
        default:
            if (sub->flags & 0x10) {
                if (rec->f03 < 2 && rec->f0C == 0) {
set_mode_3:
                    rec->f09 = 3;
                    goto clear_state;
                }
set_mode_2:
                rec->f09 = 2;
                goto clear_state;
            } else if (rec->f03 & 1) {
                rec->f09 = 0;
            } else {
                rec->f09 = 1;
                Stg_drift_pick_weighted(rec);
            }
clear_state:
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
            break;
        }
        sub->flags &= 0xFFFE;
    }
    if (rec->f0C != 0) {
        /* the link word is reloaded at every access, as the original does (the callee-visible stores may alias it) */
        PS1_P(StgRec, sub->u38.link)->pos.x = rec->pos.x;
        PS1_P(StgRec, sub->u38.link)->pos.y = rec->pos.y - 0x64;
        PS1_P(StgRec, sub->u38.link)->pos.z = rec->pos.z;
        PS1_P(StgRec, sub->u38.link)->f1C = (u32)PS1_P(StgRec, sub->u38.link)->pos.x << 16;
        PS1_P(StgRec, sub->u38.link)->f20 = (u32)PS1_P(StgRec, sub->u38.link)->pos.y << 16;
        PS1_P(StgRec, sub->u38.link)->f24 = (u32)PS1_P(StgRec, sub->u38.link)->pos.z << 16;
    }
    if (sub->fA != 0) {
        sub->fA--;
    }
}

/* Mode slot 2 (release) of the roaming actor (st03 St03_roamer_frame_handlers): with f0C set, clears f08 of the child linked at sub.u38.link, then
 * returns the record to the object pool (Pool_defer_class20_free). */
void Stg_roamer_release(StgRec *rec) {
    if (rec->f0C != 0) {
        PS1_P(u8, *(u32 *)((u8 *)rec + 0x380))[8] = 0; /* PS1-layout */
    }
    Pool_defer_class20_free((u8 *)rec);
}

void Stage_pickup_drop_first(void *, void *);

/* Roaming actor behaviour f09 8 (st03 St03_roamer_mode_handlers entry 8): the defeat. Spawns up to six kind-3 effects at the f180 points, then
 * bounces (moved by f4C/f4E, both halved at each landing, hit mask 0x1000) until the third landing, blinks (f00 mask 0x02 toggled) for
 * sub.f4 frames and sets group flag 0x01; Stg_roamer_step then frees the record. */
void Stg_roamer_defeat(StgRec *rec) {
    StgSub *sub = &rec->sub;
    StgFx *fx;
    s16 i; /* asm: `sll v0,v0,16; sra v0,v0,16` narrows the counter (v0/v0) that an addiu steps */
    u32 left; /* codegen: one temporary per state, as the original has (a shared one takes another register) */
    u32 phase;
    u32 left3;
    u16 pos_y; /* NEEDED: `pos_y` stays u16: as u32 it changes 2 differing lines */

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->sub.f4 = 0x40;
        rec->accel_y = 0x40;
        rec->sub.f6 = 0;
        rec->f0C = 0;
        rec->anim_id = 0;
        rec->accel_x = 0x30;
        rec->sub.flags &= 0xFFFD;
        i = 0;
        do {
            fx = (StgFx *)Pool_take_small_effect();
            if (fx == NULL) {
                break;
            }
            fx->flag = 3;
            fx->kind = 0x83;
            fx->f1C = rec->f180[i].vx;
            fx->f1E = rec->f180[i].vy;
            fx->f20 = rec->f180[i].vz;
            i++;
        } while (i < 6);
        *(s8 *)((u8 *)rec + 0xFB) = -1; /* PS1-layout */
        rec->f103 = -1;
        rec->f107 = -1;
        rec->f10B = -1;
        rec->f10F = -1;
        Stage_pickup_drop_first(rec, rec->f180);
        /* fall through */
    case 1:
        left = *(u16 *)&sub->f4 - 1;
        *(u16 *)&sub->f4 = left;
        if ((s32)(left << 16) <= 0) {
            rec->state = 2;
        } else {
            rec->vel_y = ((u16)rec->accel_x - (s32)left) * 2;
        }
        /* fall through */
    case 2:
        rec->f00 |= 2;
        phase = (*(u16 *)&sub->f6 + 1) & 3;
        *(u16 *)&sub->f6 = phase;
        if (rec->f6E <= 0) {
            if (phase == 0) {
                rec->f00 &= 0xFD;
            }
        }
        Actor_move_by_heading((u8 *)rec, 0, rec->vel_y * 0x10, 0);
        pos_y = rec->pos.y - 0x34;
        *(u16 *)&rec->pos.y = pos_y;
        rec->f20 = (u32)pos_y << 16;
        if (Contact_move_actor((u8 *)rec) & 0x1000) {
            rec->f0B++;
            if (rec->f0B == 3) {
                sub->f4 = 0x16;
                rec->state = 3;
            } else {
                rec->state = 1;
                rec->f00 |= 2;
                rec->accel_x = (s32)((u32)(u16)rec->accel_x << 16) >> 17;
                rec->accel_y = (s32)((u32)(u16)rec->accel_y << 16) >> 17; /* NEEDED: `rec->accel_y` is read again at each of its 2 uses, as the original does: a local for it changes 7 differing lines */
                sub->f4 = rec->accel_y;
            }
        }
        pos_y = rec->pos.y + 0x34;
        *(u16 *)&rec->pos.y = pos_y;
        rec->f20 = (u32)pos_y << 16;
        return;
    case 3:
        rec->f00 ^= 2;
        left3 = *(u16 *)((u8 *)rec + 0x34C) /* PS1-layout: sub.f4 */ - 1;
        *(u16 *)((u8 *)rec + 0x34C) /* PS1-layout: sub.f4 */ = left3;
        if ((s32)(left3 << 16) < 0) {
            rec->sub.flags |= 1;
        }
        return;
    }
}

/* Roaming actor behaviour f09 0 (st03 St03_roamer_mode_handlers entry 0): stands still. Phase 0 sets the timer sub.f4 = 0x78 frames and animation
 * fAC 0; phase 1 counts it down and, once negative, sets group flag 0x01 so Stg_roamer_step picks the next behaviour. */
void Stg_roamer_idle(StgRec *rec) {
    StgSub *sub;
    s16 t; /* NEEDED (formlint): as s32, 11 differing lines, size 108 -> 100 B */
    u32 st;

    sub = &rec->sub;
    st = rec->state;
    switch (st) {
    case 0:
        sub->f4 = 0x78;
        rec->state = 1;
        rec->anim_id = 0;
        /* fallthrough */
    case 1:
        t = sub->f4 - 1;
        sub->f4 = t;
        if (t < 0) {
            sub->flags |= 1;
        }
        return;
    }
}

/* Per frame: state 0 sets state = 1, fAC = 1 and sub.f4 = 0x5A, then falls into state 1. State 1
 * counts sub.f4 down and sets mask 0x01 of sub.flags and returns once it is negative. Otherwise
 * it adds f66 to f56 (mod 0x1000), calls Actor_move_by_heading(rec, 0x30, 0, 0) and Contact_move_actor(rec),
 * and sets pos.y from Record_height_probe(rec). When pos.y is 0x11 or more above pos2.y, sets f09 =
 * 0xC, clears the halfword at +0x0A and restores pos and fix from pos2 and fix2; else, when the
 * Contact_move_actor result has mask 0x0F00, adds 0x800 to f56 (mod 0x1000). */
void Stg_move_arc_timed(StgRec *rec) {
    StgSub *sub;
    s32 hit;
    s32 y;
    s16 t; /* NEEDED (formlint): as s32, 14 differing lines, size 352 -> 348 B */

    sub = &rec->sub;
    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 1;
        sub->f4 = 0x5A;
        /* fallthrough */
    case 1:
        t = sub->f4 - 1;
        sub->f4 = t;
        if (t < 0) {
            sub->flags |= 1;
            return;
        }
        rec->f56 = (rec->f56 + rec->f66) & 0xFFF;
        Actor_move_by_heading((u8 *)rec, 0x30, 0, 0);
        hit = Contact_move_actor((u8 *)rec);
        y = Record_height_probe((u8 *)rec);
        rec->pos.y = y;
        rec->f20 = (u32)y << 16;
        if (rec->pos.y - ((StgMove *)rec)->pos2.y >= 0x11) {
            rec->f09 = 0xC;
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
            ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
            ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
            return;
        }
        if (hit & 0xF00) {
            rec->f56 = (rec->f56 + 0x800) & 0xFFF;
        }
        return;
    }
}

/* Per frame: state 0 sets state = 1, fAC = 0xA and sub.f4 = 0xF, then falls into state 1. State
 * 1 counts sub.f4 down and sets mask 0x01 of sub.flags and returns once it is negative.
 * Otherwise it calls Actor_move_by_heading(rec, 0x80, 0, 0) and Contact_move_actor(rec), and sets pos.y from
 * Record_height_probe(rec). When pos.y is 0x11 or more above pos2.y, sets f09 = 0xC, clears the
 * halfword at +0x0A and restores pos and fix from pos2 and fix2; else, when the Contact_move_actor
 * result has mask 0x0F00, adds 0x800 to f56 (mod 0x1000). */
void Stg_move_straight_timed(StgRec *rec) {
    StgSub *sub;
    s32 hit;
    s32 y;
    s16 t; /* NEEDED (formlint): as s32, 8 differing lines, size 336 -> 332 B */

    sub = &rec->sub;
    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 0xA;
        sub->f4 = 0xF;
        /* fallthrough */
    case 1:
        t = sub->f4 - 1;
        sub->f4 = t;
        if (t < 0) {
            sub->flags |= 1;
            return;
        }
        Actor_move_by_heading((u8 *)rec, 0x80, 0, 0);
        hit = Contact_move_actor((u8 *)rec);
        y = Record_height_probe((u8 *)rec);
        rec->pos.y = y;
        rec->f20 = (u32)y << 16;
        if (rec->pos.y - ((StgMove *)rec)->pos2.y >= 0x11) {
            rec->f09 = 0xC;
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
            ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
            ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
            return;
        }
        if (hit & 0xF00) {
            rec->f56 = (rec->f56 + 0x800) & 0xFFF;
        }
        return;
    }
}

s32 Bearing_in_windows_vec(VECTOR *, s32, s32, VECTOR *, s32, s32);
/* Chase step of a ground enemy: wind up (state 0), then turn toward the player and walk at it (state 1). It switches to its
 * attack action (f09 = 6 or 7 by f0C) when it faces the player within 0x10 and is close enough, to action 5 when the
 * player is within the 0x800 / 0x400 reach test, and to action 0xC (back to its old position) when the ground rises more than 0x10.
 * The same function as st05's Stg_actor_chase_player (identical asm: tools/families.py). */
void Stg_actor_chase_player(StgRec *rec) {
    PL_WORK *player;
    StgTail348 *tail;
    s32 wall_hit;
    s16 turn_step; /* NEEDED: the asm shows the halfword width (s32 gives 572 B, not 600 B) */
    s32 ground_y;

    tail = (StgTail348 *)((u8 *)rec + 0x348); /* PS1-layout: the tail of the record */
    player = (PL_WORK *)Player_work;
    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->vel_x = 8;
        rec->f66 = 0x10;
        if (rec->f0C != 0) { /* a store in each arm */
            STG_SET_HALF_PAIR(rec->f37C, rec->f37E, 0, 0x8);
            rec->anim_id = 9;
        } else {
            STG_SET_HALF_PAIR(rec->f37C, rec->f37E, 0x8000, 0);
            rec->anim_id = 2;
        }
        /* fallthrough */
    case 1:
        if (!(tail->flags & 0x10)) {
            tail->flags |= 1;
            return;
        }
        if (Bearing_in_windows_vec((VECTOR *)&player->fix, player->rot.y, 0x800, (VECTOR *)((u8 *)rec + 0x1C /* PS1-layout */), rec->f56, 0x400) != 0) {
            rec->f66 = 0x80;
            rec->f09 = 5;
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
            rec->anim_id = rec->prev_anim_id;
            return;
        }
        turn_step = Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&player->pos, rec->f56, rec->f66);
        if ((turn_step < 0 ? -turn_step : turn_step) < 0x10 && (u32)rec->f80 < tail->f34) {
            if (rec->f0C == 0) {
                rec->f09 = 7;
            } else {
                rec->f09 = 6;
            }
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
            rec->anim_id = rec->prev_anim_id;
            return;
        }
        rec->f56 = (rec->f56 + turn_step) & 0xFFF;
        Actor_move_by_heading((u8 *)rec, rec->vel_x * 0x10, 0, 0);
        wall_hit = Contact_move_actor((u8 *)rec);
        ground_y = Record_height_probe((u8 *)rec);
        rec->pos.y = ground_y;
        rec->f20 = (u32)ground_y << 16;
        if (rec->pos.y - ((StgMove *)rec)->pos2.y >= 0x11) {
            rec->f09 = 0xC;
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
            ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
            ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
            return;
        }
        if (wall_hit & 0xF00) {
            rec->f56 = (rec->f56 + 0x800) & 0xFFF;
        }
        return;
    }
}

/* Roaming actor behaviour f09 3 (st03 St03_roamer_mode_handlers entry 3): walks toward the player (speed f44 0xC, turn f66 0x18). Near and facing
 * them it starts f09 7 (Stg_roamer_leap_attack) or, with a child (f0C), f09 6 (Stg_roamer_launch_child); a drop of 0x11 or more ahead
 * gives f09 0xC (Stg_roamer_jump_off_ledge), a wall (hit mask 0x0F00) turns it round, and 1 frame in 512 at random gives f09 0xA
 * (Stg_roamer_hop_forward). */
void Stg_roamer_approach_player(StgRec *rec) {
    PL_WORK *pl;
    StgTail348 *sub;
    s32 hit;
    s32 turn; /* s32 holding the s16 result: an s16 local costs a move in the abs */
    s32 ground_y;

    sub = (StgTail348 *)((u8 *)rec + 0x348); /* PS1-layout: the tail of the record */
    pl = (PL_WORK *)Player_work;
    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->vel_x = 0xC;
        rec->f66 = 0x18;
        rec->anim_id = 9;
        if (rec->f0C != 0) { /* a store in each arm: a ?: or a shared temporary hoists the constant into another register */
            STG_SET_HALF_PAIR(rec->f37C, rec->f37E, 0, 0x8);
        } else {
            STG_SET_HALF_PAIR(rec->f37C, rec->f37E, 0x8000, 0);
        }
        /* fallthrough */
    case 1:
        if (!(sub->flags & 0x10)) {
            sub->flags |= 1;
            return;
        }
        /* NEEDED (formlint): the (s16) cast; without it 7 differing lines, size 556 -> 548 B. */
        turn = (s16)Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, rec->f66);
        if (turn < 0) {
            turn = -turn;
        }
        if ((s16)turn < 0x10 && (u32)rec->f80 < sub->f34) {
            if (rec->f0C == 0) { /* a store in each arm: a shared temporary takes v1 and moves the fAD load above the store */
                rec->f09 = 7;
            } else {
                rec->f09 = 6;
            }
            rec->anim_id = rec->prev_anim_id;
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
            return;
        }
        rec->f56 = (rec->f56 + Bearing_step_yaw((SVECTOR *)&pl->pos, (SVECTOR *)&rec->pos, rec->f56, rec->f66)) & 0xFFF;
        Actor_move_by_heading((u8 *)rec, rec->vel_x * 0x10, 0, 0);
        hit = Contact_move_actor((u8 *)rec);
        ground_y = Record_height_probe((u8 *)rec);
        rec->pos.y = ground_y;
        rec->f20 = (u32)ground_y << 16;
        if (rec->pos.y - ((StgMove *)rec)->pos2.y >= 0x11) {
            rec->f09 = 0xC;
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
            ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
            ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
            return;
        }
        if (hit & 0xF00) {
            rec->f56 = (rec->f56 + 0x800) & 0xFFF;
            return;
        }
        if (!(*(u16 *)&sub->f2 & 0x1FF)) {
            rec->f09 = 0xA;
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
        }
        return;
    }
}

/* Roaming actor behaviour f09 4 (st03 St03_roamer_mode_handlers entry 4): turns on the spot. Phase 0 sets animation fAC 1 and clears f350; phase
 * 1 adds the turn speed f66 to the heading f56 (12 bits) each frame until the timer sub.f4 goes negative, then sets group flag
 * 0x01 (behaviour done). */
void Stg_roamer_spin(StgRec *rec) {
    StgSub *sub;
    u16 cnt;

    sub = &rec->sub;
    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 1;
        rec->f350 = 0;
        /* fallthrough */
    case 1:
        cnt = sub->f4 - 1;
        sub->f4 = cnt;
        if ((s16)cnt < 0) {
            sub->flags |= 1;
            return;
        }
        rec->f56 = ((u16)rec->f56 + (u16)rec->f66) & 0xFFF;
        return;
    }
}

/* Turns f56 toward the player, reversing the position arguments when f03 < 2 and f0C is 0.
 * State 0 starts animation 1, advances to state 1 and clears f350; state 1 continues the turn.
 * Bearing_step_yaw limits the turn by f66; a zero step sets sub.flags mask 0x01. */
void Stg_turn_relative_to_player(StgRec *rec) {
    /* D7 R2: own declared StgSub member, initialized once, one flags RMW after
     * one call; asm addiu s1,s0,0x348 at 8010643C precedes jal at 801064B0. */
    StgSub *sub = &rec->sub;
    s32 turn;

    switch (rec->state) {
    case 0:
        rec->anim_id = 1;
        rec->state = 1;
        rec->f350 = 0;
        /* fallthrough */
    case 1:
        break;
    default:
        return;
    }
    if (rec->f03 < 2 && rec->f0C == 0) {
        turn = Bearing_step_yaw((SVECTOR *)&((PL_WORK *)Player_work)->pos, (SVECTOR *)&rec->pos, rec->f56, rec->f66);
    } else {
        turn = Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, rec->f56, rec->f66);
    }
    /* NEEDED (formlint): removing (s16) changes 4 lines, 236 -> 232 B. */
    if ((s16)turn == 0) {
        sub->flags |= 1;
        return;
    }
    rec->f56 = (rec->f56 + turn) & 0xFFF;
}

/* Roaming actor behaviour f09 6 (st03 St03_roamer_mode_handlers entry 6): lets go of the child it carries. Phase 0: animation fAC 0x30 for 0xF
 * frames. Then the child at sub.u38.link gets f08 0, the parent's heading f56 as its f64 and the speeds +0x9C = 0x20, +0xA0 =
 * 0x10; the parent clears f0C (no child any more), waits 8 frames and sets group flag 0x01. */
void Stg_roamer_launch_child(StgRec *rec) {
    StgTail348 *sub = (StgTail348 *)((u8 *)rec + 0x348); /* PS1-layout */
    StgRec *obj;

    switch (rec->state) {
    case 0:
        sub->timer = 0xF;
        rec->anim_id = 0x30;
        rec->state = 1;
        rec->f350 = 0;
    case 1:
        sub->timer = sub->timer - 1;
        if ((s16) sub->timer >= 0) {
            break;
        }
        /* NEEDED (formlint): the link is reread from sub->u38.link at each of its 4 uses; a local copy of it: 32 differing lines, size 240 -> 224 B. */
        PS1_P(StgRec, sub->u38.link)->f08 = 0;
        PS1_P(StgRec, sub->u38.link)->f64 = rec->f56;
        obj = PS1_P(StgRec, sub->u38.link);
        obj->f9C = 0x20;
        obj = PS1_P(StgRec, sub->u38.link);
        obj->fA0 = 0x10;
        rec->f0C = 0;
        sub->timer = 8;
        rec->state = 2;
    case 2:
        sub->timer = sub->timer - 1;
        if ((s16) sub->timer < 0) {
            sub->flags |= 1;
        }
        break;
    }
}


/* Roaming actor behaviour f09 7 (st03 St03_roamer_mode_handlers entry 7): the leap attack. A crouch (animation 0x15, 15 frames), then a leap forward
 * (speed f44 0xF, the vertical speed f46 = 8 - timer) carrying the attack value sub.f8 (byte 0xA of the kind record D_80098844[f02]);
 * the landing (hit mask 0x1000) clears it and, after the recovery (animation 0x23), sets group flag 0x01. */
void Stg_roamer_leap_attack(StgRec *rec) {
    StgTail348 *sub;
    s32 hit;
    s32 ground_y;
    s32 rise;
    /* NEEDED (formlint): local `timer`: u16 -> u32: 3 differing lines. */
    /* NEEDED (formlint): local `timer`: u16 -> s32: 3 differing lines. */
    u16 timer;

    sub = (StgTail348 *)((u8 *)rec + 0x348); /* PS1-layout: the tail from the record base */
    if (((StgTail348 *)((u8 *)rec + 0x348))->hit_flags /* PS1-layout: the hit word StgTail348.hit_flags (StgRec 0x35C) */ & 0x02000000) {
        rec->f350 = 0;
    }
    switch (rec->state) {
    case 0:
        sub->timer = 0xF;
        rec->anim_id = 0x15;
        rec->state = 1;
        /* fall through */
    case 1:
        timer = sub->timer - 1;
        sub->timer = timer;
        if ((s32)((u32)timer << 16) >= 0) {
            return;
        }
        rec->state = 2;
        rec->anim_id = 0x18;
        rec->vel_x = 0xF;
        sub->timer = 0xF;
        sub->f8 = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[0xA]; /* PS1-layout: byte +0xA of the per-kind descriptor that D_80098844[f02] addresses */
        /* fall through */
    case 2:
        sub->timer = sub->timer - 1;
        if (sub->hit_flags & 0x02000000) {
            rec->vel_x = 0;
        }
        rise = 8 - *(u16 *)&sub->timer;
        rec->vel_y = rise * 4;
        /* the offset is the halfword that f46 receives, narrowed again for the call (the plain d * 0x40 differs) */
        Actor_move_by_heading((u8 *)rec, rec->vel_x * 0x10, (s16)(rise * 4) * 0x10, 0);
        hit = Contact_move_actor((u8 *)rec);
        if (hit == 0) {
            return;
        }
        if (hit & 0xF00) {
            rec->vel_x = 0;
        }
        if (!(hit & 0x1000)) {
            return;
        }
        sub->timer = 0xF;
        sub->f8 = 0;
        rec->anim_id = 0x17;
        rec->state = 3;
        return;
    case 3:
        timer = sub->timer - 1;
        sub->timer = timer;
        if ((s32)((u32)timer << 16) < 0) {
            rec->state = 4;
            sub->timer = 0x12;
            rec->anim_id = 0x23;
        } else if (rec->vel_x != 0) {
            rec->vel_x = rec->vel_x - 1;
        }
        Actor_move_by_heading((u8 *)rec, rec->vel_x * 0x10, 0, 0);
        Contact_move_actor((u8 *)rec);
        ground_y = Record_height_probe((u8 *)rec);
        rec->pos.y = ground_y;
        rec->f20 = (u32)ground_y << 16;
        if (rec->pos.y - ((StgMove *)rec)->pos2.y >= 0x11) {
            ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
            ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
        }
        return;
    case 4:
        timer = sub->timer - 1;
        sub->timer = timer;
        if ((s32)((u32)timer << 16) < 0) {
            sub->flags |= 1;
        }
        return;
    }
}

/* Roaming actor behaviour f09 9 (st03 St03_roamer_mode_handlers entry 9), which Stg_roamer_check_hit picks for a hit below the knock-back threshold:
 * the flinch. Animation 0x20 for 10 frames, then 8 for 10 more (f110 7, then 6), then group flags 0x01 and 0x08. */
void Stg_roamer_flinch(StgRec *rec) {
    StgSub *sub;
    s16 left1; /* s16 needed: s32 is 6 differing lines, 208 -> 204 B */
    s16 left2; /* s16 needed: s32 is 6 differing lines, 208 -> 200 B */

    sub = &rec->sub;
    switch (rec->state) {
    case 0:
        sub->f4 = 0xA;
        rec->state = 1;
        rec->anim_id = 0x20;
        rec->f350 = 0;
        sub->flags &= 0xFFF7;
        rec->f110 = 7;
        /* fallthrough */
    case 1:
        left1 = sub->f4 - 1;
        sub->f4 = left1;
        if (left1 < 0) {
            sub->f4 = 0xA;
            rec->anim_id = 8;
            rec->f110 = 6;
        }
        /* fallthrough */
    case 2:
        left2 = sub->f4 - 1;
        sub->f4 = left2;
        if (left2 < 0) {
            sub->flags |= 9;
        }
        return;
    }
}

void Actor_move_by_heading(u8 *, s32, s32, s32);

/* Roaming actor behaviour f09 0xA (st03 St03_roamer_mode_handlers entry 10): a hop forward along the heading (speed f44 0xD, vertical speed f46 from
 * -0x18) after a 4-frame hold, ending at the landing (hit mask 0x1000; animation 0x23) with group flags 0x01 and 0x08.
 * Stg_roamer_check_hit picks it, turned away from the hit, as the knock-back from behind; Stg_roamer_approach_player picks it at
 * random. */
void Stg_roamer_hop_forward(StgRec *obj) {
    StgTail348 *sub = (StgTail348 *)((u8 *)obj + 0x348); /* PS1-layout */
    s32 hit;
    s32 rise;
    s32 timer;

    switch (obj->state) {
    case 0:
        sub->timer = 4;
        obj->state = 1;
        obj->anim_id = 0x21;
        obj->vel_x = 0xD;
        obj->vel_y = -0x18;
        sub->flags &= 0xFFF7;
        obj->f350 = 0;
        obj->f110 = 7;
        obj->f56 &= 0xFFF;
        if (obj->f0C != 0) {
            /* NEEDED: the linked object is reached through sub->u38.link at each store; a local holding the pointer is 13 lines off and 16 B shorter (620 -> 604 B). */
            PS1_P(StgRec, sub->u38.link)->f08 = 0;
            PS1_P(StgRec, sub->u38.link)->f64 = obj->f56;
            PS1_P(StgRec, sub->u38.link)->f9C = 0x20;
            PS1_P(StgRec, sub->u38.link)->fA0 = 0x10;
            obj->f0C = 0;
        }
        /* fallthrough */
    case 1:
        sub->timer--;
        if (sub->timer >= 0) {
            if (sub->timer < 2) {
                Actor_move_by_heading((u8 *)obj, obj->vel_x, obj->vel_y, 0);
                Contact_move_actor((u8 *)obj);
            }
        } else {
            sub->timer = 7;
            obj->state = 2;
            obj->anim_id = 0x22;
    case 2:
            timer = (u16)sub->timer - 1;
            rise = 4 - timer;
            sub->timer = timer;
            obj->vel_y = rise * 8;
            Actor_move_by_heading((u8 *)obj, obj->vel_x * 0x10, (s32)((u32)rise << 0x13) >> 0xC, 0);
            hit = Contact_move_actor((u8 *)obj);
            if (hit != 0) {
                if (hit & 0xF00) {
                    obj->vel_x = 0;
                }
                if ((hit & 0x1000) && sub->timer <= 0) {
                    sub->timer = 0x12;
                    obj->state = 3;
                    obj->anim_id = 0x23;
                }
            }
        }
        break;
    case 3:
        /* NEEDED: the counter is reread through obj->sub.f4 for the test below; a local holding it is 4 lines off. */
        obj->sub.f4 = (u16)obj->sub.f4 - 1;
        if (obj->sub.f4 < 0) {
            sub->flags |= 1;
            obj->f110 = 6;
            sub->flags |= 8;
        }
        break;
    }
    obj->f00 |= 2;
    /* NEEDED: the step counter is reread through sub->f6 for the test below; a local holding it is 4 lines off. */
    sub->f6 = (sub->f6 + 1) & 3;
    if (obj->f6E <= 0 && sub->f6 == 0) {
        obj->f00 &= 0xFD;
    }
}

/* Roaming actor behaviour f09 0xB (st03 St03_roamer_mode_handlers entry 11): a hop backward (speed f44 -0xB, vertical speed f46 from -0x18),
 * releasing a carried child (f0C) first, ending at the landing (hit mask 0x1000; animations 0x25 to 0x28) with group flags 0x01 and
 * 0x08. Stg_roamer_check_hit picks it, facing the hit, as the knock-back from the front. */
void Stg_roamer_hop_back(StgRec *rec) {
    StgTail348 *sub = (StgTail348 *)((u8 *)rec + 0x348); /* PS1-layout: the tail from the record base */
    s32 rise;
    s32 hit;
    s32 timer;

    switch (rec->state) {
    case 0:
        sub->timer = 4;
        sub->f6 = 0;
        sub->f8 = 0;
        sub->flags &= 0xFFF7;
        rec->state = 1;
        rec->anim_id = 0x25;
        rec->vel_x = -0xB;
        rec->vel_y = -0x18;
        rec->f110 = 7;
        rec->f56 &= 0xFFF;
        if (rec->f0C != 0) {
            /* the link is re-read for each store, as the original does */
            PS1_P(StgRec, sub->u38.link)->f08 = 0;
            PS1_P(StgRec, sub->u38.link)->f64 = (rec->f56 + 0x800) & 0xFFF;
            PS1_P(StgRec, sub->u38.link)->f9C = 0x20;
            PS1_P(StgRec, sub->u38.link)->fA0 = 0x10;
            rec->f0C = 0;
        }
        /* fallthrough */
    case 1:
        sub->timer = sub->timer - 1;
        if (sub->timer >= 0) {
            if (sub->timer < 2) {
                Actor_move_by_heading((u8 *)rec, rec->vel_x, rec->vel_y, 0);
                Contact_move_actor((u8 *)rec);
            }
        } else {
            sub->timer = 0xB;
            rec->state = 2;
            rec->anim_id = 0x26;
        case 2:
            timer = (u16)sub->timer - 1; /* codegen: the unsigned halfword load, no mask before the subtract (a u16 local masks it) */
            rise = 8 - timer;
            sub->timer = timer;
            rec->vel_y = rise * 8;
            Actor_move_by_heading((u8 *)rec, rec->vel_x * 0x10, (s32)((u32)rise << 19) >> 12, 0);
            hit = Contact_move_actor((u8 *)rec);
            if (hit != 0) {
                if (hit & 0xF00) {
                    rec->vel_x = 0;
                }
                if ((hit & 0x1000) && sub->timer <= 0) {
                    sub->timer = 0x26;
                    rec->state = 3;
                    rec->anim_id = 0x27;
                }
            }
        }
        break;
    case 3:
        sub->timer = sub->timer - 1;
        if (sub->timer < 0) {
            sub->timer = 0x11;
            rec->state = 4;
            rec->anim_id = 0x28;
        case 4:
            sub->timer = sub->timer - 1;
            if (sub->timer < 0) {
                sub->flags |= 1;
                rec->f110 = 6;
                sub->flags |= 8;
            }
        }
        break;
    }
    rec->f00 |= 2;
    /* NEEDED (formlint): reread `sub->f6` x2 cached in a new local of the field's own type: 4 differing lines. */
    sub->f6 = (sub->f6 + 1) & 3;
    if (rec->f6E <= 0 && sub->f6 == 0) {
        rec->f00 &= 0xFD;
    }
}

/* Roaming actor behaviour f09 0xC (st03 St03_roamer_mode_handlers entry 12), which Stg_roamer_approach_player picks at a drop ahead: jumps forward
 * off the ledge (offset (8, -14), slid in over 14 frames) and moves until it lands (hit mask 0x1000; 0x0F00 stops the forward part),
 * releasing a carried child, then sets group flag 0x01. */
void Stg_roamer_jump_off_ledge(StgRec *obj) {
    StgTail348 *tail;
    /* NEEDED (formlint): local `timer`: u16 -> u32: 3 differing lines. */
    /* NEEDED (formlint): local `timer`: u16 -> s32: 3 differing lines. */
    u16 timer;
    s32 left;
    s32 hit_mask;

    tail = (StgTail348 *)((u8 *)obj + 0x348); /* PS1-layout: the tail of the record */
    switch (obj->state) {
    case 0:
        tail->timer = 5;
        tail->f8 = 0;
        obj->state = 1;
        obj->anim_id = 0x10;
        obj->vel_x = 8;
        obj->vel_y = -0xE;
        /* fallthrough */
    case 1:
        timer = tail->timer - 1;
        tail->timer = timer;
        if ((s16)timer >= 0) {
            return;
        }
        tail->timer = 0xE;
        obj->state = 2;
        obj->anim_id = 0x11;
        /* fallthrough */
    case 2:
        left = (u16)tail->timer - 1;
        tail->timer = left;
        if ((s16)left < 0) {
            obj->state = 3;
            obj->vel_x = 0;
        } else {
            obj->vel_y = (7 - left) * 2;
        }
        /* fallthrough */
    case 3:
        if (obj->state == 3) {
            left = (u16)tail->timer;
            left--; /* matching form: load, then decrement, then both stores */
            tail->timer = left;
            obj->vel_y = (7 - left) * 2;
        }
        Actor_move_by_heading((u8 *)obj, (u32)(s32)obj->vel_x << 4, (u32)(s32)obj->vel_y << 4, 0);
        hit_mask = Contact_move_actor((u8 *)obj);
        if (hit_mask != 0) {
            if (hit_mask & 0xF00) {
                obj->vel_x = 0;
            }
            if (hit_mask & 0x1000) {
                if ((*(u16 *)((u8 *)tail + 2) & 0xF) == 0) { /* PS1-layout: the halfword at tail offset 2 (f2 and the byte after it) */
                    tail->timer = 0xE;
                    obj->state = 4;
                    obj->anim_id = obj->anim_id + 3;
                    if (obj->f0C != 0) {
                        /* NEEDED (formlint): reread `tail->u38.link` x4 cached in a new local of the field's own type: 17 differing lines, size 608 -> 596 B. */
                        PS1_P(StgRec, tail->u38.link)->f08 = 0;
                        PS1_P(StgRec, tail->u38.link)->f64 = (obj->f56 + 0x800) & 0xFFF;
                        PS1_P(StgRec, tail->u38.link)->f9C = 0x20;
                        PS1_P(StgRec, tail->u38.link)->fA0 = 0x10;
                        obj->f0C = 0;
                    }
                    obj->f110 = 7;
                } else {
                    tail->timer = 7;
                    obj->state = 5;
                    obj->anim_id = obj->anim_id + 2;
                }
            }
        }
        break;
    case 4:
        timer = tail->timer - 1;
        tail->timer = timer;
        if ((s16)timer >= 0) {
            break;
        }
        obj->f110 = 6;
        tail->timer = 0x26;
        obj->state = 5;
        obj->anim_id = 0x28;
        /* fallthrough */
    case 5:
        timer = tail->timer - 1;
        tail->timer = timer;
        if ((s16)timer < 0) {
            tail->flags |= 1;
        }
        break;
    }
}

/* Roaming actor behaviour f09 0xD (st03 St03_roamer_mode_handlers entry 13): rests on the spot through three timed animations (0xC for 14 frames, 0xD
 * for 8 to 39 at random, 0xE for 7), then sets group flag 0x01; group flag 0x10 cuts it short with f0D = 0. Stg_roamer_step repeats it
 * f0D times. */
void Stg_roamer_rest(StgRec *rec) {
    StgTail348 *sub = (StgTail348 *)((u8 *)rec + 0x348); /* PS1-layout */

    switch (rec->state) {
    case 0:
        sub->timer = 0xE;
        rec->state = 1;
        rec->f350 = 0;
        rec->anim_id = 0xC;
        /* fallthrough */
    case 1:
        if (--sub->timer < 0) {
            sub->timer = (*(u16 *)((u8 *)sub + 2) & 0x1F) + 8; /* PS1-layout: halfword over sub.f2 and sub.cnt */
            rec->state = 2;
            rec->anim_id = 0xD;
        case 2:
            if (--sub->timer < 0) {
                sub->timer = 7;
                rec->state = 3;
                rec->anim_id = 0xE;
            case 3:
                if (--sub->timer < 0) {
                    sub->flags |= 1;
                }
            }
        }
        break;
    }
    if (sub->flags & 0x10) {
        rec->f0D = 0;
        sub->flags |= 1;
    }
}

/* Roamer state 15 (St03_roamer_mode_handlers slot 15): clears mask 0x02 of f00 and does nothing else; the state byte is left as it is. */
void Stg_roamer_clear_flag_02(StgRec *rec) {
    rec->f00 &= 0xFD;
}

/* Roaming actor behaviour f09 0x10 (st03 St03_roamer_mode_handlers entry 16), driven from outside through its phase: phase 1 shows it (f00 mask 0x02)
 * and rises 4 a frame for 8 frames (animation 0x11), stopping in phase 3; phase 4 drops it 8 a frame for 8 frames and hides it again
 * in phase 6. Phases 0 and 3 wait. */
void Stg_roamer_rise_and_drop(StgRec *rec) {
    StgTail348 *sub = (StgTail348 *)((u8 *)rec + 0x348); /* PS1-layout */

    switch (rec->state) {
    case 0:
        break;
    case 1:
        rec->state = 2;
        rec->anim_id = 0x11;
        rec->f00 |= 2;
        sub->timer = 8;
        sub->f8 = 0;
        rec->f10B = -1;
        rec->f10F = -1;
        /* fallthrough */
    case 2:
        if (--sub->timer < 0) {
            rec->state = 3;
            rec->anim_id = 0xA;
        } else {
            rec->pos.y -= 4;
        }
        break;
    case 3:
        break;
    case 4:
        rec->state = 5;
        rec->anim_id = 0x11;
        sub->timer = 8;
        /* fallthrough */
    case 5:
        if (--sub->timer < 0) {
            rec->state = 6;
            rec->f00 &= 0xFD;
        } else {
            rec->pos.y += 8;
        }
        break;
    }
}

/* Roaming actor behaviour f09 0x11 (st03 St03_roamer_mode_handlers entry 17): takes a child from the pool (Pool_take_class60_actor; none: f09 0xF) and lifts
 * it, rising 4 a frame for 15 frames while turning toward the player with the child 0x64 above, then throws it along the heading
 * (child f08 0, f9C 0x18, fA0 8) and drops back 8 a frame; ends in f09 0xF with f0D = 1. */
void Stg_roamer_throw_child(StgRec *obj) {
    StgTail348 *sub = (StgTail348 *)((u8 *)obj + 0x348); /* PS1-layout */
    s32 timer;

    switch (obj->state) {
    case 0:
        obj->f0D = 0;
        sub->u38.link = PS1_A(Pool_take_class60_actor());
        if (sub->u38.link == 0) {
            obj->f09 = 0xF;
            STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
            obj->f0D = 1;
            return;
        }
        PS1_P(StgRec, sub->u38.link)->f00 = 1;
        PS1_P(StgRec, sub->u38.link)->f08 = 4;
        PS1_P(StgRec, sub->u38.link)->f02 = 6;
        PS1_P(StgRec, sub->u38.link)->f03 = 0x80;
        obj->anim_id = 0x30;
        sub->timer = 0xF;
        obj->state = 1;
        obj->f350 = 0;
        obj->f10B = -1;
        obj->f10F = -1;
        obj->f00 |= 2;
        /* fall through */
    case 1:
        timer = (u16)sub->timer - 1;
        sub->timer = timer;
        if ((s16)timer >= 0) {
            obj->f56 = (obj->f56 + Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)Player_work_pos, obj->f56, 0x40)) & 0xFFF;
            obj->pos.y -= 4;
            obj->f20 = (u32)(s32)obj->pos.y << 16;
            PS1_P(StgRec, sub->u38.link)->pos.x = obj->pos.x;
            PS1_P(StgRec, sub->u38.link)->pos.y = obj->pos.y - 0x64;
            PS1_P(StgRec, sub->u38.link)->pos.z = obj->pos.z;
            PS1_P(StgRec, sub->u38.link)->f1C = (u32)(s32)PS1_P(StgRec, sub->u38.link)->pos.x << 16;
            PS1_P(StgRec, sub->u38.link)->f20 = (u32)(s32)PS1_P(StgRec, sub->u38.link)->pos.y << 16;
            PS1_P(StgRec, sub->u38.link)->f24 = (u32)(s32)PS1_P(StgRec, sub->u38.link)->pos.z << 16;
            return;
        }
        PS1_P(StgRec, sub->u38.link)->f08 = 0;
        PS1_P(StgRec, sub->u38.link)->f64 = obj->f56;
        PS1_P(StgRec, sub->u38.link)->f9C = 0x18;
        PS1_P(StgRec, sub->u38.link)->fA0 = 8;
        obj->f0C = 0;
        sub->timer = 8;
        obj->state = 2;
        /* fall through */
    case 2:
        timer = (u16)sub->timer - 1;
        sub->timer = timer;
        if ((s16)timer < 0) {
            obj->state = 3;
            obj->anim_id = 0x11;
            sub->timer = 8;
            /* fall through */
    case 3:
            timer = (u16)sub->timer - 1;
            sub->timer = timer;
            if ((s16)timer < 0) {
                obj->f09 = 0xF;
                STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
                obj->f0D = 1;
                obj->f00 &= 0xFD;
                return;
            }
            obj->pos.y += 8;
            obj->f20 = (u32)(s32)obj->pos.y << 16;
        } else {
            return;
        }
        break;
    }
}

extern u32 St03_paired_throw_object;
extern u32 St03_paired_companions[];
void Math_aim_at_target(u8 *, u8 *, s32, s32);
/* Roaming actor behaviour f09 0x12 (st03 St03_roamer_mode_handlers entry 18): as Stg_roamer_throw_child with the companion record St03_paired_throw_object in place
 * of a pool child. It lifts it 0x50 above while turning toward the record St03_paired_companions[f0E], aims it there (Math_aim_at_target, speed 0x18)
 * and drops back; ends in f09 0xF with f0D = 1. */
void Stg_roamer_throw_companion(StgRec *rec) {
    StgRec *obj;
    StgSub *sub;
    StgRec *tgt;

    obj = PS1_P(StgRec, St03_paired_throw_object);
    sub = &rec->sub;
    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 0x30;
        rec->f10B = -1;
        rec->f10F = -1;
        sub->f4 = 0xF;
        rec->f0D = 0;
        rec->f350 = 0;
        rec->f00 |= 2;
        obj->f09 = 5;
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        /* fallthrough */
    case 1:
        sub->f4--;
        if (sub->f4 >= 0) {
            rec->f56 = (rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&PS1_P(StgRec, St03_paired_companions[(s8)rec->f0E])->pos, rec->f56, 0x40)) & 0xFFF;
            rec->pos.y -= 4;
            rec->f20 = (u32)(s32)rec->pos.y << 0x10;
            obj->pos.x = rec->pos.x;
            obj->pos.y = rec->pos.y - 0x50;
            obj->pos.z = rec->pos.z;
            obj->f1C = (u32)(s32)obj->pos.x << 0x10;
            obj->f20 = (u32)(s32)obj->pos.y << 0x10;
            obj->f24 = (u32)(s32)obj->pos.z << 0x10;
            obj->f56 = rec->f56;
            return;
        }
        rec->state = 2;
        rec->f0C = 0;
        sub->f4 = 8;
        obj->f09 = 2;
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        /* the table entry is looked up again for each use (a kept pointer takes another register) */
        tgt = PS1_P(StgRec, St03_paired_companions[(s8)rec->f0E]);
        ((StgProbeRec *)tgt)->probe = tgt->f180[0]; /* the probe position at 0xC4 (StgProbeRec, as st1a and st10) */
        *(u16 *)((u8 *)PS1_P(StgRec, St03_paired_companions[(s8)rec->f0E]) + 0xC6) -= 0x140; /* PS1-layout */
        Math_aim_at_target((u8 *)obj, (u8 *)PS1_P(StgRec, St03_paired_companions[(s8)rec->f0E]), 0x18, 0);
        PS1_P(StgRec, St03_paired_companions[(s8)PS1_P(StgRec, St03_paired_companions[(s8)rec->f0E])->f0D])->f0F &= 0xBF;
        /* fallthrough */
    case 2:
        sub->f4--;
        if (sub->f4 >= 0) {
            return;
        }
        rec->state = 3;
        rec->anim_id = 0x11;
        sub->f4 = 8;
        /* fallthrough */
    case 3:
        sub->f4--;
        if (sub->f4 < 0) {
            rec->f09 = 0xF;
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
            rec->f0D = 1;
            rec->f00 &= 0xFD;
            return;
        }
        rec->pos.y += 8;
        rec->f20 = (u32)(s32)rec->pos.y << 0x10;
        break;
    }
}

extern u8 St03_drift_weights_odd[8];
extern u8 St03_drift_weights[6];

/* Sums bytes of St03_drift_weights_odd (mask 0x01 of f03 set) or St03_drift_weights until the sum exceeds the low
 * nibble of the halfword at +0x34A or six entries are used; the index i then selects: 0, 1, 2
 * set f66 = 0, 6, -6; 3 and 4 set f09 = 4, f66 = 0x10 or -0x10, clear the halfword at +0x0A and
 * set sub.f4 = 0x40; anything else sets f09 = 0 and clears the halfword at +0x0A. Returns 1. */
s32 Stg_drift_pick_weighted(StgRec *rec) {
    s16 sum; /* s16: the original sign-extends the running sum (sll/sra 16); s32 changes 20 lines and shrinks it from 256 to 244 B */
    s16 i; /* s16: the original sign-extends the index (sll/sra 16); s32 changes 26 lines and shrinks it from 256 to 240 B */
    u8 *tab;
    StgSub *sub;

    sub = &rec->sub;
    tab = St03_drift_weights;
    if (rec->f03 & 1) {
        tab = St03_drift_weights_odd;
    }
    sum = 0;
    i = 0;
    while (1) { /* exit test in the middle of the body: the sum is tested before the index is stepped */
        sum = sum + *tab;
        if ((*(u16 *)((u8 *)rec + 0x34A) /* PS1-layout */ & 0xF) < sum) {
            break;
        }
        i++;
        if (i >= 6) {
            break;
        }
        tab++;
    }
    switch (i) {
    case 0:
        rec->f66 = 0;
        break;
    case 1:
        rec->f66 = 6;
        break;
    case 2:
        rec->f66 = -6;
        break;
    case 3: /* the two arms repeat the tail stores; the original shares them via a jump, cc1 re-merges them */
        rec->f09 = 4;
        rec->f66 = 0x10;
        STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
        sub->f4 = 0x40;
        break;
    case 4:
        rec->f09 = 4;
        rec->f66 = -0x10;
        STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
        sub->f4 = 0x40;
        break;
    default:
        rec->f09 = 0;
        STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
        break;
    }
    return 1;
}

extern SVECTOR St03_roamer_hit_bearing_origin;
s32 Bearing_between_svec(SVECTOR *a, SVECTOR *b);

/* Hit check of the roaming actor, run by Stg_roamer_step while group flag 0x04 is set; returns 1. On damage this frame (the low 24
 * bits of the +0x35C word, a kind in mask 0x38000000) with group flag 0x08 set it adds it to f352: a strong hit (0x20000000), f352
 * reaching the knock-back threshold (byte 9 of D_80098844[f02]) or being off the ground gives f09 0xA (Stg_roamer_hop_forward) or 0xB
 * (Stg_roamer_hop_back) by the side of the hit, else the flinch f09 9. Hit points at 0 or less clear flag 0x04 and set 0x08. */
s32 Stg_roamer_check_hit(StgRec *rec) {
    SVECTOR reference_pos = St03_roamer_hit_bearing_origin;
    u32 flags = ((StgTail348 *)((u8 *)rec + 0x348))->hit_flags; /* PS1-layout: the hit word StgTail348.hit_flags (StgRec 0x35C) */
    u32 step = flags & 0x00FFFFFF; /* the low 24 bits of the word: a step count, not an OT link */
    u8 *tail = (u8 *)rec + 0x348; /* PS1-layout: the tail group, which the compiler reaches through a register */
    u32 knock;
    s32 bearing;
    s16 bearing16; /* narrow copy of the bearing, kept for the match (a separate register) */

    if (step != 0) {
        if (flags & 0x38000000) {
            if (rec->f6E <= 0) {
                /* NEEDED (formlint): sub.flags and f02 read twice each; cached, 17 and 15 differing lines (524 -> 508 / 512 B). */
                rec->sub.flags = (rec->sub.flags & 0xFFFB) | 8;
                step = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[9];
            }
            if (rec->sub.flags & 8) {
                knock = rec->f352 + step;
                rec->f352 = knock;
                if ((((StgTail348 *)((u8 *)rec + 0x348))->hit_flags & 0x20000000) /* PS1-layout: the hit word StgTail348.hit_flags (StgRec 0x35C) */
                    || (s16)knock >= (s32)PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[9]
                    || rec->pos.y != Record_height_probe((u8 *)rec)) {
                    if (*(u16 *)(tail + 0x22) & 1) { /* PS1-layout */
                        bearing = Bearing_between_svec((SVECTOR *)&rec->pos, (SVECTOR *)(tail + 0x1C)); /* PS1-layout */
                        bearing16 = bearing;
                        if ((((rec->f56 - (s16)bearing) + 0x400) & 0xFFF) < 0x800) {
                            rec->f09 = 0xB;
                            rec->f56 = bearing16;
                        } else {
                            rec->f09 = 0xA;
                            rec->f56 = (bearing + 0x800) & 0xFFF;
                        }
                    } else {
                        bearing = Bearing_between_svec(&reference_pos, (SVECTOR *)(tail + 0x1C)); /* PS1-layout */
                        bearing16 = bearing;
                        if (((((s16)bearing - rec->f56) + 0x400) & 0xFFF) < 0x800) {
                            rec->f09 = 0xA;
                            rec->f56 = bearing16;
                        } else {
                            rec->f09 = 0xB;
                            rec->f56 = (bearing + 0x800) & 0xFFF;
                        }
                    }
                    ((StgSubTail *)tail)->home_heading = 0; /* PS1-layout */
                } else {
                    rec->f09 = 9;
                }
                STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
            }
            rec->f15E = 0x7FFF;
        }
    }
    return 1;
}

extern u32 St03_near_actor_handlers[];

/* The per-frame step of the record whose state table starts Stg_near_actor_init: runs the handler by f08.
 * Runs the state handler of a stage record: calls the function that the table St03_near_actor_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void Stg_near_actor_run(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St03_near_actor_handlers[obj->f08])(obj);
}

extern u8 St03_near_actor_reach_box[];
void Stg_near_actor_step(StgRec *);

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

/* Set-up of a "near actor", a stage object that is stepped, drawn and tested for collision only while the player is near (every stage overlay with such
 * objects carries a copy of this function and of Stg_near_actor_step; identical asm: tools/families.py). Sets bit 1 of the flag byte f00 and registers the record
 * with Table_lookup_entry_stage (passing the address of f03 when f03 is non-zero, else 0; what that does is not read). The kind f02 picks two 16-bit size words: f158 holds
 * the pair and f15C the second one (kind 0x26: 0x1D7; 0x24, 0x30, 0x42, 0x53, 0x5C, 0x44: 0x21A; 0x5E: 0x1C0 and 0x180; any other kind: 0x200). Sets the tint
 * f15E to 0x4210. Fills the block at 0x348 (StgSub348): flags = 2, f8 = 0, the half-width f368 of the near box (0x2710 when bit 4 of f0D is set, else 0x1388), a
 * copy of the position and the heading f56. Then points f10 at a stage-local table, clears f54, f58, f44, f48, f6E, fB0, fB2 and f78, sets f08 = 1 (the state
 * of the table whose handler is Stg_near_actor_step), state = 0, f0B = 0 and f09 = f0D & 7 (the mode), starts animation 0 (Actor_anim_select_yaw_pose) and runs
 * Stg_near_actor_step once. Argument: the actor record. Returns nothing. */
void Stg_near_actor_init(StgRec *actor) {
    StgSub348 *sub = (StgSub348 *)((u8 *)actor + 0x348); /* PS1-layout */
    u32 size_b;
    u32 kind;

    actor->f00 |= 2;
    if (actor->f03 != 0) {
        Table_lookup_entry_stage((u8 *)actor, &actor->f03);
    } else {
        Table_lookup_entry_stage((u8 *)actor, 0);
    }
    kind = actor->f02;
    if (kind == 0x26) {
        actor->scale_xy = 0x1D701D7;
        size_b = 0x1D7;
    } else if (kind == 0x24 || kind == 0x30 || kind == 0x42 || kind == 0x53 || kind == 0x5C || kind == 0x44) {
        actor->scale_xy = 0x21A021A;
        size_b = 0x21A;
    } else if (kind == 0x5E) {
        actor->scale_xy = 0x20001C0;
        size_b = 0x180;
    } else {
        actor->scale_xy = 0x2000200;
        size_b = 0x200;
    }
    STG_SET_SCALEZ_COLOUR(actor, size_b, 0);
    actor->f15E = 0x4210;
    sub->flags = 2;
    sub->f8 = 0;
    /* f0D read twice: caching it in a local gives 16 differing lines (448 -> 444 B) (formlint) */
    if (actor->f0D & 0x10) {
        sub->near_range = 0x2710;
    } else {
        sub->near_range = 0x1388;
    }
    sub->pos = actor->pos;
    sub->home_heading = actor->f56;
    actor->f10 = PS1_A(St03_near_actor_reach_box);
    actor->rot_x = 0;
    actor->rot_z = 0;
    actor->vel_x = 0;
    actor->vel_z = 0;
    actor->f6E = 0;
    actor->fB0 = 0;
    actor->fB2 = 0;
    actor->f78 = 0;
    actor->f08 = 1;
    actor->state = 0;
    actor->f0B = 0;
    actor->f09 = actor->f0D & 7;
    Actor_anim_select_yaw_pose((u8 *)actor, 0, 0);
    Stg_near_actor_step(actor);
}

extern u32 St03_near_actor_draw_parameters[];
extern u32 St03_near_actor_mode_handlers[];
u8 Stg_player_in_front_box(StgRec *, s32, s32);
void Stg_near_selected_mode_set(StgRec *);
s32 Record_height_probe(u8 *);
typedef struct {
    u8 b[8];
} Bytes8;
void Hit_queue_test(u8 *rec, s32 kind, s32 arg, u32 val);

/* An actor's per-frame step while the player is near (state 1 of the state table; Stg_near_actor_init runs it once at the end of its set-up): only when the player
 * is inside the box of half-width f368 around the actor (Stg_player_in_front_box with no look-ahead) it keeps last frame's animation number (fAD = fAC), copies the position,
 * the fixed-point position and the rotation to their second copies, resets the tint f15E to 0x4210, calls Stg_near_selected_mode_set when the sub-record's flag 2 is set, runs the
 * mode handler St03_near_actor_mode_handlers[f09], puts the height f16/f20 on the ground (Record_height_probe) unless bit 0x20 of f0D is set, starts the new animation (Actor_anim_select_yaw_pose) when fAC
 * changed or else steps the current one (Actor_anim_tick_b), draws with the three words of the row St03_near_actor_draw_parameters[f02] (Shadow_queue_actor) when flag 2 of byte f00 is set, and
 * queues the collision test (Hit_queue_test) with kind 1, or 3 when the sub-record's flag 2 is clear. Argument: the actor record. The same function in every stage
 * overlay that has near actors (identical asm: tools/families.py); the two calls with the two kinds stay two calls, a single call with a ternary or a variable
 * for the kind changes 5 lines and the size (440 B vs 444 B). */
void Stg_near_actor_step(StgRec *actor) {
    StgMove *move;
    StgSub *sub;
    u32 *shape;

    shape = St03_near_actor_draw_parameters + actor->f02 * 3;
    sub = &actor->sub;
    if (Stg_player_in_front_box(actor, 0, actor->f368)) {
        move = (StgMove *)actor;
        actor->prev_anim_id = ((u8 *)actor)[0xAC]; /* PS1-layout */
        *(Bytes8 *)&move->pos2 = *(Bytes8 *)&move->pos;
        move->fix2 = move->fix;
        *(Bytes8 *)&move->rot2 = *(Bytes8 *)&move->rot;
        actor->f15E = 0x4210;
        if (sub->flags & 2) {
            Stg_near_selected_mode_set(actor);
        }
        PS1_FN(StgFn, St03_near_actor_mode_handlers[actor->f09])(actor);
        if (!(actor->f0D & 0x20)) {
            actor->pos.y = Record_height_probe((u8 *)actor);
            actor->f20 = (u32)actor->pos.y << 16;
        }
        if (actor->prev_anim_id != ((u8 *)actor)[0xAC]) { /* PS1-layout */
            Actor_anim_select_yaw_pose((u8 *)actor, ((u8 *)actor)[0xAC], 0); /* PS1-layout */
        } else {
            Actor_anim_tick_b(actor);
        }
        if (actor->f00 & 2) {
            Shadow_queue_actor((u8 *)actor, shape[0], shape[1], shape[2]);
        }
        if (sub->flags & 2) {
            Hit_queue_test((u8 *)actor, 1, -1, 0);
        } else {
            Hit_queue_test((u8 *)actor, 3, -1, 0);
        }
    }
}

/* State 2 of the near-actor record (the table of Stg_near_actor_run): the release.
 * Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of Pool_defer_class20_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void Stg_near_actor_release(StgRec *rec) {
    Pool_defer_class20_free((u8 *)rec);
}

extern u32 St03_idle_state_handlers[];

/* Mode 0 of a near actor (the mode table of Stg_near_actor_step): stands, waits and plays its kind's idle action.
 * Runs the state handler of a stage record: calls the function that the table St03_idle_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void Stg_idle_run(StgRec *obj) {
    PS1_FN(StgFn, St03_idle_state_handlers[obj->state])(obj);
}

extern u8 St03_idle_wait_delays[][16];
s32 Stg_near_stand_anim(s32);
/* State 0 of the idle mode: the stand animation and a random wait f350 from the row f0E & 3, then state 1.
 * Sets fAC = Stg_near_stand_anim(f02), f350 = St03_idle_wait_delays[f0E & 3][rand() & 0xF] and increments state. */
void Stg_idle_wait_start(StgRec *rec) {
    u8 *row = St03_idle_wait_delays[rec->f0E & 3];

    rec->anim_id = Stg_near_stand_anim(rec->f02);
    rec->f350 = row[rand() & 0xF];
    rec->state++;
}

s32 Stg_near_action_anim(s32);

/* State 1 of the idle mode: counts the wait f350 down, then starts the kind's idle action animation (state 2; f350 = 0x78 for kind 0x49, else 1).
 * Counts f350 down; when it reaches 0 sets f350 = 0x78 if f02 == 0x49, else 1, sets fAC =
 * Stg_near_action_anim(f02) and increments state. */
void Stg_idle_wait(StgRec *rec) {
    rec->f350--;
    if (rec->f350 == 0) {
        if (rec->f02 == 0x49) {
            rec->f350 = 0x78;
        } else {
            rec->f350 = 1;
        }
        rec->anim_id = Stg_near_action_anim(rec->f02);
        rec->state++;
    }
}

/* State 2 of the idle mode: after the countdown f350, waits for the animation's end mark (fA7 < 0): kind 0x49 then plays animation 9 (state 3), the others start over (state 0).
 * When f350 is 0 or counts down to 0, and fA7 is negative: if f02 == 0x49 sets fAC = 9 and
 * increments state, else sets state = 0. */
void Stg_idle_action_end(StgRec *rec) {
    if (rec->f350 == 0 || --rec->f350 == 0) {
        if (rec->fA7 < 0) {
            if (rec->f02 == 0x49) {
                rec->anim_id = 9;
                rec->state++;
            } else {
                rec->state = 0;
            }
        }
    }
}

/* State 3 of the idle mode (the table of Stg_idle_run): waits for the action animation to end, then the idle starts again.
 * Sets state = 0 when fA7 is negative. */
void Stg_idle_anim_wait(StgRec *rec) {
    if (rec->fA7 < 0) {
        rec->state = 0;
    }
}

extern u32 St03_near_mode1_state_handlers[];

/* Mode 1 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): one of the modes f0D & 7 can start an actor in (a walk along its path with turns and waits).
 * Runs the state handler of a stage record: calls the function that the table St03_near_mode1_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void Stg_near_mode1_run(StgRec *obj) {
    PS1_FN(StgFn, St03_near_mode1_state_handlers[obj->state])(obj);
}


/* State 0 of near-actor mode 1 (the table of Stg_near_mode1_run): sets up the walk leg.
 * Sets f35C = 0, f35E = f366 = f0E * 8, f44 = Stg_near_move_speed(rec, 1), f46 = f48 = 0 and
 * increments state. */
void Stg_near_mode1_begin(StgRec *rec) {
    rec->f35C = 0;
    rec->f35E = rec->f366 = rec->f0E * 8;
    rec->vel_x = Stg_near_move_speed(rec, 1);
    rec->vel_y = 0;
    rec->vel_z = 0;
    rec->state++;
}

extern u8 St03_near_mode1_delays[][16];
extern u8 St03_near_mode1_action_choices[];
s32 Stg_near_walk_anim(u8);
extern u8 St03_near_mode1_turn_delays[];
/* State 1 of near-actor mode 1 (the table of Stg_near_mode1_run): picks the next step of the walk.
 * Picks s = St03_near_mode1_action_choices[(f0D & 0x30) + (rand() & 0xF)]. Case 0 sets fAC = Stg_near_walk_anim(f02) and
 * f44 = Stg_near_move_speed(rec, 1) (row St03_near_mode1_delays[0]); case 1 sets fAC = Stg_near_stand_anim(f02) (row
 * St03_near_mode1_delays[1]); otherwise, when tail f16 equals (s16) tail f1E, s = 0xFF; else sets fAC =
 * Stg_near_walk_anim(f02), f64 from tail fA (plus 0x800, mod 0x1000, when tail f14 is 0) and row
 * St03_near_mode1_turn_delays. Then always sets tail f8 = row[rand() & 0xF] and, unless s is 0xFF, adds s + 1 to
 * state. */
void Stg_near_mode1_pick(StgRec *rec) {
    StgSubTail *t;
    u8 *row = St03_near_mode1_delays[0];
    u8 *idx = St03_near_mode1_action_choices + ((u8)rec->f0D & 0x30);
    /* NEEDED (formlint): local `s`: u8 -> u32: 14 differing lines, size 356 -> 352 B; local `s`: u8 -> s32: 14 differing lines, size 356 -> 352 B. */
    u8 s;

    s = idx[rand() & 0xF];
    t = (StgSubTail *)&rec->sub;
    switch (s) {
    case 0:
        rec->anim_id = Stg_near_walk_anim(rec->f02);
        rec->vel_x = Stg_near_move_speed(rec, 1);
        break;
    case 1:
        rec->anim_id = Stg_near_stand_anim(rec->f02);
        row = St03_near_mode1_delays[1];
        break;
    default:
        if (t->f16 == (s16)t->f1E) {
            s = 0xFF;
            break;
        }
        rec->anim_id = Stg_near_walk_anim(rec->f02);
        /* NEEDED (formlint): reread `t->fA` x2 cached in a new local of the field's own type: 19 differing lines, size 356 -> 340 B. */
        rec->f64 = (t->f14 != 0) ? t->home_heading : (t->home_heading + 0x800) & 0xFFF;
        row = St03_near_mode1_turn_delays;
        break;
    }
    t->countdown = row[rand() & 0xF];
    if (s != 0xFF) {
        s32 st = rec->state + 1;

        rec->state = s + st;
    }
}

/* State 2 of near-actor mode 1 (the table of Stg_near_mode1_run): walks one frame of the leg.
 * Calls Actor_move_by_heading(rec, f44, 0, 0). Counts f35E down; at 0 sets f64 to the low nibble of f0F
 * (f35C nonzero) or the high nibble, shifted left 8, and state = 5. Else counts f350 down; at 0
 * sets state = 1. Else when Stg_player_in_front_box(rec, 0x40, 0x64) is nonzero sets fAC =
 * Stg_near_stand_anim(f02), f350 = 0x3C and state = 9. */
void Stg_near_mode1_walk(StgRec *rec) {
    Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, 0);
    if (--rec->f35E == 0) {
        /* NEEDED (formlint): reread `rec->f0F` x2 cached in a new local of the field's own type: 12 differing lines, size 228 -> 216 B. */
        rec->f64 = ((rec->f35C != 0) ? ((u8)rec->f0F & 0xF) : ((u8)rec->f0F >> 4)) << 8;
        rec->state = 5;
    } else if (--rec->f350 == 0) {
        rec->state = 1;
    } else if (Stg_player_in_front_box(rec, 0x40, 0x64) != 0) {
        rec->anim_id = Stg_near_stand_anim(rec->f02);
        rec->f350 = 0x3C;
        rec->state = 9;
    }
}

/* State 3 of near-actor mode 1 (the table of Stg_near_mode1_run); the same code is Stg_near_mode2_wait and Stg_wander_wait.
 * Countdown step: decrements the halfword at offset 0x350 of a stage record and, when it reaches zero, sets the record's state byte (offset 0x0A) to 1. */
void Stg_near_mode1_wait(StgRec *hdr) {
    /* PS1-layout: halfword countdown at +0x350, loaded with lhu (StgRec.f350 is s16, so it stays raw) */
    if (--*(s16 *)((u8 *)hdr + 0x350) == 0) {
        hdr->state = 1;
    }
}

s32 Bearing_step_toward_angle(s32, s32, s32);

/* State 4 of near-actor mode 1 (the table of Stg_near_mode1_run): turns to walk the leg back.
 * Turns f56 by delta = Bearing_step_toward_angle(f64, f56, 0x40) (mod 0x1000); when delta is 0 also sets
 * state = 1, f35C = 1 - f35C and f35E = f366 - f35E. */
void Stg_near_mode1_turn_around(StgRec *rec) {
    s16 delta;

    delta = Bearing_step_toward_angle(rec->f64, rec->f56, 0x40);
    if (delta == 0) {
        rec->state = 1;
        rec->f35C = 1 - rec->f35C;
        rec->f35E = rec->f366 - rec->f35E;
    }
    rec->f56 = (rec->f56 + delta) & 0xFFF;
}

/* State 5 of near-actor mode 1 (the table of Stg_near_mode1_run): turns to the heading at the end of the leg.
 * Turns f56 by delta = Bearing_step_toward_angle(f64, f56, 0x40) (mod 0x1000); when delta is 0 also sets
 * f350 = 0x14, fAC = Stg_near_stand_anim(f02) and increments state. */
void Stg_near_mode1_leg_end_turn(StgRec *rec) {
    s16 delta = Bearing_step_toward_angle(rec->f64, rec->f56, 0x40);

    if (delta == 0) {
        rec->f350 = 0x14;
        rec->anim_id = Stg_near_stand_anim(rec->f02);
        rec->state++;
    }
    rec->f56 = (rec->f56 + delta) & 0xFFF;
}


/* State 6 of near-actor mode 1 (the table of Stg_near_mode1_run): starts the action at the end of the leg.
 * Counts f350 down; at 0 sets fAC = Stg_near_action_anim(f02), f350 = 0x46 and increments state. */
void Stg_near_mode1_action_start(StgRec *rec) {
    rec->f350--;
    if (rec->f350 == 0) {
        rec->anim_id = Stg_near_action_anim(rec->f02);
        rec->f350 = 0x46;
        rec->state++;
    }
}

/* State 7 of near-actor mode 1 (the table of Stg_near_mode1_run): waits out the action, then heads back along the leg.
 * When fA7 is negative and f02 != 0x49 sets fAC = Stg_near_stand_anim(f02). Counts tail f8 down; at 0:
 * if f02 == 0x49 sets fAC = 9 and state = 10, else fAC = Stg_near_walk_anim(f02) and increments
 * state; then in both cases f64 = tail fA (plus 0x800, mod 0x1000, when tail f14 is 0) and tail
 * f16 = tail f1E. */
void Stg_near_mode1_action_wait(StgRec *rec) {
    StgSubTail *t = (StgSubTail *)&rec->sub;

    if (rec->fA7 < 0 && rec->f02 != 0x49) {
        rec->anim_id = Stg_near_stand_anim(rec->f02);
    }
    if (--t->countdown == 0) {
        if (rec->f02 == 0x49) {
            rec->anim_id = 9;
            rec->state = 10;
        } else {
            rec->anim_id = Stg_near_walk_anim(rec->f02);
            rec->state++;
        }
        /* NEEDED (formlint): reread `t->fA` x2 cached in a new local of the field's own type: 12 differing lines, size 232 -> 216 B. */
        rec->f64 = (t->f14 != 0) ? t->home_heading : (t->home_heading + 0x800) & 0xFFF;
        t->f16 = t->f1E;
    }
}

/* State 8 of near-actor mode 1 (the table of Stg_near_mode1_run): turns to the leg heading, back at the start when the leg is done.
 * Turns f56 by delta = Bearing_step_toward_angle(f64, f56, 0x40) (mod 0x1000). When delta is 0: state = 1;
 * when f35C is nonzero, copies f354 to pos, sets fix from pos << 16 and f56 = f352; then f35C =
 * 1 - f35C. */
void Stg_near_mode1_turn_home(StgRec *rec) {
    StgMove *m = (StgMove *)rec;
    /* NEEDED (formlint): local `delta`: s16 -> s32: 1 differing line, size 188 -> 184 B. */
    s16 delta = Bearing_step_toward_angle(rec->f64, rec->f56, 0x40);

    rec->f56 = (rec->f56 + delta) & 0xFFF;
    if (delta == 0) {
        rec->state = 1;
        if (rec->f35C != 0) {
            rec->pos = rec->f354;
            m->fix.x = (s32)((u32)m->pos.x << 16);
            m->fix.y = (s32)((u32)m->pos.y << 16);
            m->fix.z = (s32)((u32)m->pos.z << 16);
            rec->f56 = rec->f352;
        }
        rec->f35C = 1 - rec->f35C;
    }
}

/* State 9 of near-actor mode 1 (the table of Stg_near_mode1_run): waits while the player blocks the way.
 * Counts f350 down; at 0: when Stg_player_in_front_box(rec, 0x40, 0x64) is nonzero, either sets f350 =
 * 0x3C (f35E >= f366 - 5) or sets fAC = Stg_near_walk_anim(f02), state = 4 and f64 = (f56 + 0x800) &
 * 0xFFF; when it is zero sets state = 1. */
void Stg_near_mode1_blocked_wait(StgRec *rec) {
    if (--rec->f350 == 0) {
        if (Stg_player_in_front_box(rec, 0x40, 0x64)) {
            if (rec->f35E >= rec->f366 - 5) {
                rec->f350 = 0x3C;
            } else {
                rec->anim_id = Stg_near_walk_anim(rec->f02);
                rec->state = 4;
                rec->f64 = (rec->f56 + 0x800) & 0xFFF;
            }
        } else {
            rec->state = 1;
        }
    }
}


/* State 10 of near-actor mode 1 (the table of Stg_near_mode1_run): waits for the animation to end.
 * When fA7 is negative sets state = 8 and fAC = Stg_near_walk_anim(f02). */
void Stg_near_mode1_anim_wait(StgRec *rec) {
    if (rec->fA7 < 0) {
        rec->state = 8;
        rec->anim_id = Stg_near_walk_anim(rec->f02);
    }
}

extern u32 St03_near_mode2_state_handlers[];

/* Mode 2 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): one of the modes f0D & 7 can start an actor in (a walk to and fro; the meaning of its tail flags is not read).
 * Runs the state handler of a stage record: calls the function that the table St03_near_mode2_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void Stg_near_mode2_run(StgRec *obj) {
    PS1_FN(StgFn, St03_near_mode2_state_handlers[obj->state])(obj);
}

/* State 0 of near-actor mode 2 (the table of Stg_near_mode2_run): sets up the to-and-fro walk.
 * Sets f35C, f35E, f362, f46 and f48 to 0, f366 = f360 = f0E << 3 and increments state. */
void Stg_near_mode2_begin(StgRec *rec) {
    u32 state = rec->state;
    u32 e = rec->f0E;
    s32 v;
    rec->f35C = 0;
    rec->f35E = 0;
    rec->f362 = 0;
    rec->vel_y = 0;
    rec->vel_z = 0;
    state++;
    v = e << 3;
    rec->f366 = v;
    rec->f360 = v;
    rec->state = state;
}

extern u8 St03_near_mode2_delays[][16];
extern u8 St03_near_mode2_action_choices[];
/* Tail fields used by the random action chooser (PS1-layout, offsets from record +0x348). */
typedef struct {
    u8 pad0[8];
    s16 countdown; /* +0x08: countdown, record +0x350 */
    u8 padA[12];
    s16 turn_phase;     /* +0x16: record +0x35E */
    u8 pad18[4];
    s16 heading;  /* +0x1C: heading, record +0x364 */
} StgChoiceTail;
PS1_LAYOUT(StgChoiceTail, 0x1E);

/* State 1 of near-actor mode 2 (the table of Stg_near_mode2_run): picks the next step of the walk.
 * Chooses a state action from St03_near_mode2_action_choices, updating the actor's animation and turn target.
 * Case 0 uses f35E and mask 0x08 of f0D; case 2 stores the opposite heading.
 * A second random draw from the selected St03_near_mode2_delays row sets the countdown.
 * The actor and table meanings are unknown, so their address names remain. */
/* FAKEMATCH(countdown-row): the countdowns row pointer is formed before rand() and read once after it (refused 2026-11-07) */
void Stg_near_mode2_pick(StgRec *rec) {
    StgChoiceTail *tail;
    u8 *countdowns = St03_near_mode2_delays[0];
    s32 action = St03_near_mode2_action_choices[rand() & 0xF];

    tail = (StgChoiceTail *)((u8 *)rec + 0x348); /* PS1-layout: f16, heading and countdown are distinct fields (D7 ruling). */
    switch (action) {
    case 0:
        if (tail->turn_phase == 0) {
            rec->state++;
        } else {
            rec->state += 2;
        }
        if (rec->f0D & 8) {
            rec->vel_x = Stg_near_move_speed(rec, 2);
            rec->anim_id = 2;
        } else {
            rec->vel_x = Stg_near_move_speed(rec, 1);
            rec->anim_id = Stg_near_walk_anim(rec->f02);
        }
        countdowns = St03_near_mode2_delays[0];
        break;
    case 1:
        rec->anim_id = Stg_near_stand_anim(rec->f02);
        countdowns = St03_near_mode2_delays[1];
        rec->state += 3;
        break;
    case 2:
        rec->anim_id = Stg_near_walk_anim(rec->f02);
        countdowns = St03_near_mode2_delays[2];
        tail->heading = (rec->f56 + 0x800) & 0xFFF;
        rec->state += 4;
        break;
    }
    tail->countdown = countdowns[rand() & 0xF];
}

/* State 2 of near-actor mode 2 (the table of Stg_near_mode2_run): walks one frame of the to-and-fro leg.
 * Per frame: when f362 is 0 and f35C is 0 and f360 == f366, loads f56 from f352 and pos from
 * f354; when f362 is nonzero, tail f14 is 0 and tail f18 is 1, loads f56 = (tail fA + 0x800) &
 * 0xFFF and pos from tail +0xC; either load then sets f1C/f20/f24 to the position << 16. Then
 * calls Actor_move_by_heading(rec, f44, 0, 0) and counts tail f18 down; at 0 sets f64 = (f56 + 0x800) &
 * 0xFFF, tail f16 = 1 - tail f16 and state = 1; else counts tail f8 down, at 0 state = 1,
 * otherwise when Stg_player_in_front_box(rec, 0x40, 0x64) is nonzero sets fAC = Stg_near_stand_anim(f02), tail
 * f8 = 0x3C and state = 6. */
void Stg_near_mode2_walk(StgRec *rec) {
    StgSubTail *tail;

    tail = (StgSubTail *)((u8 *)rec + 0x348); /* PS1-layout: the tail of the record from +0x348 */
    if (rec->f362 == 0) {
        if ((rec->f35C == 0) && (rec->f360 == rec->f366)) {
            rec->f56 = rec->f352;
            rec->pos = rec->f354;
            goto snap;
        }
        /* codegen: the original reloads f362 through the tail pointer (+0x1A, same halfword as rec->f362, so this is always true here); rec->f362 compiles
         * differently (StgSubTail now declares f1A at +0x1A; raw tail + 0x1A form kept as-is) */
        if (*(s16 *)((u8 *)tail + 0x1A) == 0) { /* PS1-layout */
            goto step;
        }
    }
    if (tail->f14 == 0) {
        if (tail->f18 == 1) {
            rec->f56 = (tail->home_heading + 0x800) & 0xFFF;
            rec->pos = *(StgPos *)((u8 *)tail + 0xC); /* PS1-layout */
snap:
            rec->f1C = (s32)((u32)(s32)rec->pos.x << 16);
            rec->f20 = (u32)(s32)rec->pos.y << 16; /* the position's y, between x and z */
            rec->f24 = (u32)(s32)rec->pos.z << 16;
        }
    }
step:
    Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, 0);
    tail->f18--;
    if (tail->f18 == 0) {
        rec->f64 = (rec->f56 + 0x800) & 0xFFF;
        tail->f16 = 1 - tail->f16;
        rec->state = 1;
    } else {
        tail->countdown--;
        if (tail->countdown == 0) {
            rec->state = 1;
        } else if (Stg_player_in_front_box(rec, 0x40, 0x64)) {
            rec->anim_id = Stg_near_stand_anim(rec->f02);
            tail->countdown = 0x3C;
            rec->state = 6;
        }
    }
}

/* Stg_turn_step: heading step of a stage record, a mode handler the overlay's handler table calls with the record (obj). turn is the shortest signed turn
 * Bearing_step_toward_angle returns for the record's f64, its heading f56 and the byte f0F; it is made non-negative when f362 is 0 and non-positive otherwise. A zero
 * turn flips two flags of the tail block at +0x348 (f14 and f16 each become 1 - f), copies the tail's f1E to f18 and sets state 1; otherwise a countdown in
 * the tail (f8) ends in state 1, or, when Stg_player_in_front_box(obj, 0x40, 0x64) reports a hit, the countdown is reloaded with 0x3C, fAC gets Stg_near_stand_anim(f02),
 * state 6 is set and the function returns. In the other cases the heading f56 advances by turn (mod 0x1000) and Actor_move_by_heading is called with the record, f44,
 * 0 and 0. What the tail flags and the countdown stand for is not known. */
void Stg_turn_step(StgRec *obj) {
    StgSubTail *tail;
    s32 turn;

    turn = Bearing_step_toward_angle(obj->f64, obj->f56, (s8)obj->f0F);
    tail = (StgSubTail *)((u8 *)obj + 0x348); /* PS1-layout: the tail of the record from +0x348 */
    if (obj->f362 == 0 ? (s16)turn < 0 : (s16)turn > 0) { /* codegen: one combined condition and one negation reproduce the original branch layout; two nested ifs do not */
        turn = -turn;
    }
    if ((s16)turn == 0) {
        tail->f14 = 1 - tail->f14;
        tail->f18 = tail->f1E;
        tail->f16 = 1 - tail->f16;
        obj->state = 1;
    } else if (--tail->countdown == 0) {
        obj->state = 1;
    } else if (Stg_player_in_front_box(obj, 0x40, 0x64)) {
        obj->anim_id = Stg_near_stand_anim(obj->f02);
        tail->countdown = 0x3C;
        obj->state = 6;
        return;
    }
    obj->f56 = (obj->f56 + (s16)turn) & 0xFFF;
    Actor_move_by_heading((u8 *)obj, obj->vel_x, 0, 0);
}

/* State 4 of near-actor mode 2 (the table of Stg_near_mode2_run); the same code as Stg_near_mode1_wait.
 * Countdown step: decrements the halfword at offset 0x350 of a stage record and, when it reaches zero, sets the record's state byte (offset 0x0A) to 1. */
void Stg_near_mode2_wait(StgRec *hdr) {
    /* PS1-layout: halfword countdown at +0x350, loaded with lhu (StgRec.f350 is s16, so it stays raw) */
    if (--*(s16 *)((u8 *)hdr + 0x350) == 0) {
        hdr->state = 1;
    }
}

/* State 5 of near-actor mode 2 (the table of Stg_near_mode2_run): turns to walk the leg back.
 * Turns f56 by delta = Bearing_step_toward_angle(f364, f56, f350) (mod 0x1000). When delta is 0: toggles
 * f35C when f35E is nonzero, sets state = 1, f362 = 1 - f362 and f360 = f366 - f360 + 1. */
void Stg_near_mode2_turn_around(StgRec *rec) {
    s32 delta = Bearing_step_toward_angle(rec->f364, rec->f56, rec->f350);

    if ((s16)delta == 0) {
        if (rec->f35E != 0) {
            rec->f35C = 1 - rec->f35C;
        }
        rec->state = 1;
        rec->f362 = 1 - rec->f362;
        rec->f360 = rec->f366 - rec->f360 + 1;
    }
    rec->f56 = (rec->f56 + (s16)delta) & 0xFFF;
}

/* State 6 of near-actor mode 2 (the table of Stg_near_mode2_run): waits while the player blocks the way.
 * Counts f350 down; at 0: when Stg_player_in_front_box(rec, 0x40, 0x64) is nonzero sets fAC =
 * Stg_near_walk_anim(f02), f350 = 0x64, state = 5 and f364 = (f56 + 0x800) & 0xFFF; otherwise sets
 * state = 1. */
void Stg_near_mode2_blocked_wait(StgRec *rec) {
    if (--rec->f350 == 0) {
        if (Stg_player_in_front_box(rec, 0x40, 0x64)) {
            rec->anim_id = Stg_near_walk_anim(rec->f02);
            rec->f350 = 0x64;
            rec->state = 5;
            rec->f364 = (rec->f56 + 0x800) & 0xFFF;
        } else {
            rec->state = 1;
        }
    }
}

extern u32 St03_wander_state_handlers[];

/* Mode 3 of a near actor (the mode table of Stg_near_actor_step): wanders around its home position inside a box.
 * Runs the state handler of a stage record: calls the function that the table St03_wander_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void Stg_wander_run(StgRec *obj) {
    PS1_FN(StgFn, St03_wander_state_handlers[obj->state])(obj);
}

/* State 0 of the wander mode: the walk speed and the home box size (f35C = f0E * 16, f35E = f0F * 16), then state 1 (Stg_wander_pick).
 * Sets f44 = Stg_near_move_speed(rec, 1), f46 = f48 = 0, f35C = f0E * 0x10, f35E = f0F * 0x10 and
 * increments state. */
void Stg_wander_init(StgRec *rec) {
    rec->vel_x = Stg_near_move_speed(rec, 1);
    rec->vel_y = 0;
    rec->vel_z = 0;
    rec->f35C = rec->f0E * 0x10;
    rec->f35E = rec->f0F * 0x10;
    rec->state++;
}

extern u8 St03_wander_action_choices[], St03_wander_kind_2A_action_choices[], St03_wander_fast_walk_choices[], St03_wander_kind_2A_fast_walk_choices[], St03_wander_delays[];

/* The tail at 0x348 of the record as Stg_wander_pick sees it (PS1-layout: offsets from 0x348 in the comments): the home position at +0xC (StgRec f354) and the
 * box width / depth at +0x14 / +0x16 (f35C / f35E; inside means |pos - home| < size / 2), the countdown at +8 (f350) and the flag at +0x1E (f366). */
typedef struct {
    u8 pad0[0x8];
    s16 countdown;         /* 0x08 (StgRec f350) */
    u8 padA[0x2];
    StgPos pos;     /* 0x0C (StgRec f354) */
    u16 box_extent_x;        /* 0x14 (StgRec f35C) */
    u16 box_extent_z;        /* 0x16 (StgRec f35E) */
    u8 pad18[0x6];
    u16 state_after_turn;        /* 0x1E (StgRec f366) */
} StgSubBox;
PS1_LAYOUT(StgSubBox, 0x20);

/* State 1 of the wander mode (Stg_wander_run): draws an action from a random row (one row for kind 0x2A, one for the others): 0 walk
 * (state 2; animation 2 and Stg_near_move_speed sel 2 when f0D has mask 0x08 or a second random row says so), 1 stand (state 3), 2 walk in a circle
 * (state 4; only while the actor is inside its home box, f354 +- half of f35C / f35E, else no action this time), 3 turn to a random
 * heading (state 5, then back to 1). Then draws the countdown f350 from a third row. */
void Stg_wander_pick(StgRec *enemy) {
    StgSubBox *box = (StgSubBox *)((u8 *)enemy + 0x348); /* PS1-layout */
    u8 *row; /* the action table for this kind of enemy */
    u8 *away; /* the table that decides whether a walk goes away from the player */
    u8 *pause_row; /* the table the next pause (box f8) is drawn from */
    s32 box_w;
    s32 box_d;
    u16 dx; /* u16: the box test is unsigned on the halfword (andi at the compare); widening dx changes 32 lines (552 -> 548 B), dz 22 */
    u16 dz;
    u8 action; /* u8: the row byte is kept narrow (andi 0xFF at the 0xFF test); widening it changes 33 lines (552 -> 548 B) */

    if (enemy->f02 == 0x2A) {
        row = St03_wander_kind_2A_action_choices;
        away = St03_wander_kind_2A_fast_walk_choices;
        pause_row = St03_wander_delays; /* set in each arm: cc1 cross-jumps the two loads to the join, before rand() (one assignment after the if is scheduled after the call) */
    } else {
        row = St03_wander_action_choices;
        away = St03_wander_fast_walk_choices;
        pause_row = St03_wander_delays;
    }
    action = row[rand() & 0xF];
    switch (action) {
    case 0:
        if ((enemy->f0D & 8) || away[rand() & 0xF] != 0) {
            enemy->anim_id = 2;
            enemy->vel_x = Stg_near_move_speed(enemy, 2);
        } else {
            enemy->anim_id = Stg_near_walk_anim(enemy->f02);
            enemy->vel_x = Stg_near_move_speed(enemy, 1);
        }
        break;
    case 1:
        enemy->anim_id = Stg_near_stand_anim(enemy->f02);
        break;
    case 2:
        box_w = box->box_extent_x;
        box_d = box->box_extent_z;
        dx = enemy->pos.x - box->pos.x + ((s16)box_w >> 1);
        dz = enemy->pos.z - box->pos.z + ((s16)box_d >> 1);
        if (dx < (s16)box_w && dz < (s16)box_d) {
            enemy->vel_x = Stg_near_move_speed(enemy, 1);
            enemy->anim_id = 2;
        } else {
            action = 0xFF;
        }
        break;
    default:
        enemy->f64 = rand() & 0xFFF;
        enemy->anim_id = Stg_near_walk_anim(enemy->f02);
        box->state_after_turn = 1;
        break;
    }
    box->countdown = pause_row[rand() & 0xF];
    if (action != 0xFF) {
        s32 next = enemy->state + 1;

        enemy->state = action + next;
    }
}

/* State 2 of the wander mode: walks along the heading, kept inside the home box (at an edge it mirrors the heading and turns, state 5) until the countdown f350 ends; a player in front ends it (state 1, or for kind 0x2A the turn away, state 6).
 * When Stg_player_in_front_box(rec, 0x40, 0x64) (low byte) is nonzero: if f02 == 0x2A saves state in f360
 * and fAC in f362 and sets state = 6, else sets state = 1; returns either way. Otherwise calls
 * Actor_move_by_heading(rec, f44, 0, 0), clamps pos.x to f354.x +/- the halfword f35C and pos.z to the
 * halfword at +0x358 +/- the halfword f35E; on any clamp sets state = 5, an f64 target (0x1000 -
 * f56 for x; (0x800 - f56) & 0xFFF for z), f366 = 2 (x) or f1E = 2 (z) and adds 0xA to f350.
 * Then syncs f1C/f20/f24 to pos << 16 and counts f350 down; at 0 sets state = 1. */
void Stg_wander_walk(StgRec *rec) {
    StgSubTail *t = (StgSubTail *)((u8 *)rec + 0x348); /* PS1-layout */
    /* matching form: separate locals per axis, and the clamp arm written twice (cc1 would otherwise share it and change the registers) */
    s16 lo;
    s16 half;
    s32 cur;
    /* NEEDED (formlint): local `lo2`: s16 -> s32: 18 differing lines, size 416 -> 412 B. */
    s16 lo2;
    /* NEEDED (formlint): local `half2`: s16 -> s32: 17 differing lines, size 416 -> 412 B. */
    s16 half2;
    s32 cur2;

    if (Stg_player_in_front_box(rec, 0x40, 0x64)) {
        if (rec->f02 == 0x2A) {
            u32 old = rec->state;

            rec->state = 6;
            rec->f360 = old;
            /* NEEDED (formlint): cast `(u8)` removed: 10 differing lines, size 416 -> 424 B. */
            rec->f362 = (u8)rec->anim_id;
            return;
        }
        rec->state = 1;
        return;
    }
    Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, 0);
    lo = rec->f354.x;
    half = rec->f35C;
    cur = rec->pos.x;
    if ((lo + half) < cur) {
        rec->pos.x = lo + half;
        rec->state = 5;
        rec->f366 = 2;
        /* NEEDED (formlint): reread `rec->f56` x4 cached in a new local of the field's own type: 11 differing lines, size 416 -> 412 B. */
        rec->f64 = 0x1000 - rec->f56;
        rec->f350 = rec->f350 + 0xA;
    } else if (cur < (lo - half)) {
        rec->pos.x = lo - half;
        rec->state = 5;
        rec->f366 = 2;
        rec->f64 = 0x1000 - rec->f56;
        rec->f350 = rec->f350 + 0xA;
    }
    lo2 = t->centre_z;
    half2 = t->f16;
    cur2 = rec->pos.z;
    if ((lo2 + half2) < cur2) {
        rec->pos.z = lo2 + half2;
        rec->state = 5;
        rec->f64 = (0x800 - rec->f56) & 0xFFF;
        t->f1E = 2;
        t->countdown = t->countdown + 0xA;
    } else if (cur2 < (lo2 - half2)) {
        rec->pos.z = lo2 - half2;
        rec->state = 5;
        rec->f64 = (0x800 - rec->f56) & 0xFFF;
        t->f1E = 2;
        t->countdown = t->countdown + 0xA;
    }
    rec->f1C = (s32)((u32)(s32)rec->pos.x << 16);
    rec->f20 = (u32)(s32)rec->pos.y << 16;
    rec->f24 = (u32)(s32)rec->pos.z << 16;
    if (--t->countdown == 0) {
        rec->state = 1;
    }
}

/* State 3 of the wander mode (the table of Stg_wander_run); the same code as Stg_near_mode1_wait.
 * Countdown step: decrements the halfword at offset 0x350 of a stage record and, when it reaches zero, sets the record's state byte (offset 0x0A) to 1. */
void Stg_wander_wait(StgRec *hdr) {
    /* PS1-layout: halfword countdown at +0x350, loaded with lhu (StgRec.f350 is s16, so it stays raw) */
    if (--*(s16 *)((u8 *)hdr + 0x350) == 0) {
        hdr->state = 1;
    }
}

/* State 4 of the wander mode: walks in a circle (heading + 0x80 a frame) until the countdown f350 ends; a player in front starts the turn away (state 6).
 * When Stg_player_in_front_box(rec, 0x40, 0x64) is nonzero: f360 = state, f362 = fAC, state = 6, fAC =
 * Stg_near_stand_anim(f02). Otherwise counts f350 down (at 0 sets state = 1), calls Actor_move_by_heading(rec,
 * f44, 0, 0) and adds 0x80 to f56 (mod 0x1000). */
void Stg_wander_circle(StgRec *rec) {
    if (Stg_player_in_front_box(rec, 0x40, 0x64)) {
        rec->f360 = rec->state;
        /* NEEDED (formlint): cast `(u8)` removed: 9 differing lines, size 168 -> 176 B. */
        rec->f362 = (u8)rec->anim_id;
        rec->state = 6;
        rec->anim_id = Stg_near_stand_anim(rec->f02);
    } else {
        if (--rec->f350 == 0) {
            rec->state = 1;
        }
        Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, 0);
        rec->f56 = (rec->f56 + 0x80) & 0xFFF;
    }
}

s32 Bearing_step_toward_angle(s32, s32, s32);

/* State 5 of the wander mode: turns the heading toward f64 by the step Bearing_step_toward_angle(f64, f56, 0x40) returns; once there, the state f366 (1, or 2 back to the walk).
 * Turns f56 by delta = Bearing_step_toward_angle(f64, f56, 0x40) (mod 0x1000); when delta is 0 also sets
 * state = f366. */
void Stg_wander_turn(StgRec *rec) {
    s16 delta;

    delta = Bearing_step_toward_angle(rec->f64, rec->f56, 0x40);
    if (delta == 0) {
        rec->state = rec->f366;
    }
    rec->f56 = (rec->f56 + delta) & 0xFFF;
}

/* State 6 of the wander mode (the player stood in front): f64 = the heading + 0x800, the walk animation, then the turn (state 5) and back to state 1.
 * Sets f64 = (f56 + 0x800) & 0xFFF, fAC = Stg_near_walk_anim(f02), f366 = 1 and state = 5. */
void Stg_wander_turn_away(StgRec *rec) {
    rec->f64 = (rec->f56 + 0x800) & 0xFFF;
    rec->anim_id = Stg_near_walk_anim(rec->f02);
    rec->f366 = 1;
    rec->state = 5;
}

extern u32 St03_near_mode4_step_handlers[];

/* Mode 4 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): its state table starts with a turn to face the player.
 * Runs the state handler of a stage record: calls the function that the table St03_near_mode4_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode4_run(StgRec *obj) {
    PS1_FN(StgFn, St03_near_mode4_step_handlers[obj->sub.cnt])(obj);
}

void Player_post_request(s32, s32, s32, s32);
/*
 * State 0 of near-actor mode 4 (the table of Stg_near_mode4_run): saves heading and animation, starts the turn to face the player.
 * Sub-state 0 of a stage object's "turn to face the player" routine: a handler picked by the object's sub-state counter
 * obj->sub.cnt (entry 0 of the state tables of near-actor modes 4 and 5: the mode 4 and mode 5 copies are identical code).
 *   - steps sub.cnt on, keeps the current heading f56 in sub.f4 and the animation byte fAC in sub.f2 (the last state puts
 *     the animation back);
 *   - sets fAC to the animation the stage helper picks for the object's kind (f02);
 *   - sets the turn limit sub.f6 to an eighth of the absolute angle from the heading to the player's position
 *     (Bearing_step_yaw with the limit 0x800, so the angle comes back unlimited);
 *   - calls Player_post_request with the object's position, 0, 0 and its byte f0C (what that starts is not read).
 * Reads Player_work_pos (the player's position). Returns nothing.
 */
void Stg_near_mode4_face_begin(StgRec *obj) {
    StgSub *sub;

    obj->sub.cnt++;
    obj->sub.f4 = obj->f56;
    obj->sub.f2 = obj->anim_id;
    obj->anim_id = Stg_near_stand_anim(obj->f02);
    sub = &obj->sub;
    /* (s16) casts kept: removing one gives 4, 8 or 6 differing lines (236 -> 228 B) (formlint) */
    sub->f6 = ((s16)Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)Player_work_pos, obj->f56, 0x800) < 0) ? ((u32)-(s16)Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)Player_work_pos, obj->f56, 0x800) >> 3)
                                                              : ((s16)Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)Player_work_pos, obj->f56, 0x800) >> 3);
    Player_post_request((s32)PS1_A(&obj->pos), 0, 0, (u8)obj->f0C);
}

extern s8 D_800987B0[];
/*
 * State 1 of near-actor mode 4 (also state 1 of mode 6): faces the player until the window flag, then the animation wait.
 * Sub-state 1 of a stage object's "turn to face the player" routine (the mode 4 copy, also state 1 of mode 6; the mode 5 copy is identical code). Every frame, unless bit 6 of f0D is set, it turns the heading f56 toward the player's position
 * by at most the turn limit sub.f6 (Bearing_step_yaw, result added modulo 0x1000). When bit 21 of the message window flags D_80098A58
 * is set it switches fAC to the stage helper's second animation pick for the object's kind (f02) and steps sub.cnt on.
 * Independently, when the byte D_800987B0[0] is 0 it aborts: sub.cnt = 3, clears bit 2 of sub.flags and sets fAC back to the
 * first animation pick. Reads Player_work (the player record). Returns nothing.
 */
void Stg_near_mode4_face_track(StgRec *obj) {
    StgSub *sub = &obj->sub;
    PL_WORK *pl = (PL_WORK *)Player_work;

    if (!((u8)obj->f0D & 0x40)) {
        obj->f56 = (obj->f56 + Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, sub->f6)) & 0xFFF;
        if (D_80098A58 & 0x200000) {
            obj->anim_id = Stg_near_action_anim(obj->f02);
            sub->cnt++;
        }
    }
    if (D_800987B0[0] == 0) {
        sub->cnt = 3;
        sub->flags &= 0xFFFB;
        obj->anim_id = Stg_near_stand_anim(obj->f02);
    }
}

extern s8 D_800987B0[];
/* State 2 of near-actor mode 4 (also of mode 6): keeps facing the player; when the animation ends (fA7 < 0) back to state 1.
 * Turns f56 toward the vector at Player_work_pos with Bearing_step_yaw(pos, ..., f56, sub.f6) (mod
 * 0x1000). When fA7 is negative sets fAC = Stg_near_stand_anim(f02) and decrements sub.cnt. When
 * D_800987B0[0] is 0 sets sub.cnt = 3, clears mask 0x04 of sub.flags and sets fAC =
 * Stg_near_stand_anim(f02). */
void Stg_near_mode4_face_anim_wait(StgRec *rec) {
    rec->f56 = (rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, rec->sub.f6)) & 0xFFF;
    if (rec->fA7 < 0) {
        rec->anim_id = Stg_near_stand_anim(rec->f02);
        rec->sub.cnt--;
    }
    if (D_800987B0[0] == 0) {
        rec->sub.cnt = 3;
        rec->sub.flags &= 0xFFFB;
        rec->anim_id = Stg_near_stand_anim(rec->f02);
    }
}

/* The early-end test of the face-the-player routine's last state (Stg_near_mode4_face_end and its mode 5 twin).
 * Returns a u8 flag from sub.f2 and state: for sub.f2 == 1, 1 when state is 4, 5 or 8; for
 * sub.f2 == 3, 1 when state is 4 or 5; otherwise 0. */
u8 Stg_near_face_skip_turn_back(StgRec *rec) {
    s32 s;

    switch (rec->sub.f2) {
    case 1:
        s = rec->state;
        if (s >= 4) {
            if (s < 6) {
                return 1;
            }
            if (s == 8) {
                return 1;
            }
        }
        return 0;
    case 3:
        s = rec->state;
        if (s < 6) {
            if (s < 4) {
                return 0;
            }
            return 1;
        }
        return 0;
    default:
        return 0;
    }
    s = 0; /* dead code: the original has 8 more bytes after the switch */
    do {
    } while (s);
}

u8 Stg_near_face_skip_turn_back(StgRec *);
/*
 * State 3 of near-actor mode 4 (also of mode 6): turns back to the saved heading and hands the actor back to its mode f0D & 7.
 * Last sub-state (sub.cnt 3) of a stage object's "turn to face the player" routine (the mode 4 copy, also state 3 of mode 6; the mode 5 copy is identical code): turns the heading f56 back toward the heading saved in sub.f4 by at most sub.f6 per call (Bearing_step_toward_angle gives
 * the limited signed turn). When that turn is 0, or bit 7 of f0D is set, or the stage's own predicate on the object (it
 * looks at sub.f2 and the state byte) says so, the routine ends: fAC gets the animation byte saved in sub.f2, bit 1 of
 * sub.flags is set and f09 = f0D & 7. Otherwise f56 is turned by the delta (modulo 0x1000). Returns nothing.
 */
void Stg_near_mode4_face_end(StgRec *obj) {
    StgSub *sub = &obj->sub;
    /* s16 kept: widening `delta` to s32 gives 3 differing lines (196 -> 192 B) (formlint) */
    s16 delta = Bearing_step_toward_angle(sub->f4, obj->f56, sub->f6);

    if (delta == 0 || ((u8)obj->f0D & 0x80) || Stg_near_face_skip_turn_back(obj)) {
        obj->anim_id = sub->f2;
        sub->flags |= 2;
        obj->f09 = (u8)obj->f0D & 7;
    } else {
        obj->f56 = (obj->f56 + delta) & 0xFFF;
    }
}

extern u32 St03_near_mode5_step_handlers[];

/* Mode 5 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): its state table starts with a turn to face the player.
 * Runs the state handler of a stage record: calls the function that the table St03_near_mode5_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode5_run(StgRec *obj) {
    PS1_FN(StgFn, St03_near_mode5_step_handlers[obj->sub.cnt])(obj);
}

/*
 * State 0 of near-actor mode 5 (the table of Stg_near_mode5_run): the same code as Stg_near_mode4_face_begin.
 * Sub-state 0 of a stage object's "turn to face the player" routine: a handler picked by the object's sub-state counter
 * obj->sub.cnt (entry 0 of the state tables of near-actor modes 4 and 5: the mode 4 and mode 5 copies are identical code).
 *   - steps sub.cnt on, keeps the current heading f56 in sub.f4 and the animation byte fAC in sub.f2 (the last state puts
 *     the animation back);
 *   - sets fAC to the animation the stage helper picks for the object's kind (f02);
 *   - sets the turn limit sub.f6 to an eighth of the absolute angle from the heading to the player's position
 *     (Bearing_step_yaw with the limit 0x800, so the angle comes back unlimited);
 *   - calls Player_post_request with the object's position, 0, 0 and its byte f0C (what that starts is not read).
 * Reads Player_work_pos (the player's position). Returns nothing.
 */
void Stg_near_mode5_face_begin(StgRec *obj) {
    StgSub *sub;

    obj->sub.cnt++;
    obj->sub.f4 = obj->f56;
    obj->sub.f2 = obj->anim_id;
    obj->anim_id = Stg_near_stand_anim(obj->f02);
    sub = &obj->sub;
    /* (s16) casts kept: removing one gives 4, 8 or 6 differing lines (236 -> 228 B) (formlint) */
    sub->f6 = ((s16)Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)Player_work_pos, obj->f56, 0x800) < 0) ? ((u32)-(s16)Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)Player_work_pos, obj->f56, 0x800) >> 3)
                                                              : ((s16)Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)Player_work_pos, obj->f56, 0x800) >> 3);
    Player_post_request((s32)PS1_A(&obj->pos), 0, 0, (u8)obj->f0C);
}

/*
 * State 1 of near-actor mode 5: the same code as Stg_near_mode4_face_track; here sub.cnt + 1 is the turn back.
 * Sub-state 1 of a stage object's "turn to face the player" routine (the mode 5 copy; the mode 4 copy is identical code). Every frame, unless bit 6 of f0D is set, it turns the heading f56 toward the player's position
 * by at most the turn limit sub.f6 (Bearing_step_yaw, result added modulo 0x1000). When bit 21 of the message window flags D_80098A58
 * is set it switches fAC to the stage helper's second animation pick for the object's kind (f02) and steps sub.cnt on.
 * Independently, when the byte D_800987B0[0] is 0 it aborts: sub.cnt = 3, clears bit 2 of sub.flags and sets fAC back to the
 * first animation pick. Reads Player_work (the player record). Returns nothing.
 */
void Stg_near_mode5_face_track(StgRec *obj) {
    StgSub *sub = &obj->sub;
    PL_WORK *pl = (PL_WORK *)Player_work;

    if (!((u8)obj->f0D & 0x40)) {
        obj->f56 = (obj->f56 + Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, sub->f6)) & 0xFFF;
        if (D_80098A58 & 0x200000) {
            obj->anim_id = Stg_near_action_anim(obj->f02);
            sub->cnt++;
        }
    }
    if (D_800987B0[0] == 0) {
        sub->cnt = 3;
        sub->flags &= 0xFFFB;
        obj->anim_id = Stg_near_stand_anim(obj->f02);
    }
}

/*
 * State 2 of near-actor mode 5: the same code as Stg_near_mode4_face_end.
 * Last sub-state (sub.cnt 2 in mode 5) of a stage object's "turn to face the player" routine (the mode 5 copy; the mode 4 copy is identical code): turns the heading f56 back toward the heading saved in sub.f4 by at most sub.f6 per call (Bearing_step_toward_angle gives
 * the limited signed turn). When that turn is 0, or bit 7 of f0D is set, or the stage's own predicate on the object (it
 * looks at sub.f2 and the state byte) says so, the routine ends: fAC gets the animation byte saved in sub.f2, bit 1 of
 * sub.flags is set and f09 = f0D & 7. Otherwise f56 is turned by the delta (modulo 0x1000). Returns nothing.
 */
void Stg_near_mode5_face_end(StgRec *obj) {
    StgSub *sub = &obj->sub;
    /* s16 kept: widening `delta` to s32 gives 3 differing lines (196 -> 192 B) (formlint) */
    s16 delta = Bearing_step_toward_angle(sub->f4, obj->f56, sub->f6);

    if (delta == 0 || ((u8)obj->f0D & 0x80) || Stg_near_face_skip_turn_back(obj)) {
        obj->anim_id = sub->f2;
        sub->flags |= 2;
        obj->f09 = (u8)obj->f0D & 7;
    } else {
        obj->f56 = (obj->f56 + delta) & 0xFFF;
    }
}

extern u32 St03_near_mode6_step_handlers[];

/* Mode 6 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): the mode Stg_near_selected_mode_set picks for kind 0x34 when the player selects the actor.
 * Runs the state handler of a stage record: calls the function that the table St03_near_mode6_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode6_run(StgRec *obj) {
    PS1_FN(StgFn, St03_near_mode6_step_handlers[obj->sub.cnt])(obj);
}

/* State 0 of near-actor mode 6 (kind 0x34 when selected): a player in front gets the face-the-player states 1..3 (message f0C), else states 4..5 (f0C + 1).
 * Saves f56 in sub.f4 and fAC in sub.f2, then r = Stg_player_in_front_box(rec, 0xFA, 0xC8). When r is
 * nonzero it sets fAC = Stg_near_stand_anim(f02), sub.f6 = the absolute value of the (s16) turn
 * Bearing_step_yaw(pos, player pos at +0x14, f56, 0x800) >> 3, sub.cnt++, k = f0C. Otherwise sub.f6
 * = whether the turn from Bearing_step_yaw(..., 0x20) is positive, fAC = 3 or 4 from that, sub.cnt
 * = 4, k = f0C + 1. Then calls Player_post_request(&pos, 0, 0, k). */
void Stg_near_mode6_begin(StgRec *rec) {
    StgSub *sub;
    u32 r;
    PL_WORK *pl = (PL_WORK *)Player_work;
    s32 k;

    rec->sub.f4 = rec->f56;
    rec->sub.f2 = rec->anim_id;
    r = Stg_player_in_front_box(rec, 0xFA, 0xC8);
    sub = &rec->sub;
    if (r) {
        rec->anim_id = Stg_near_stand_anim(rec->f02);
        /* NEEDED (formlint): cast `(s16)` removed: 7 differing lines, size 340 -> 332 B; cast `(s16)` removed: 6 differing lines, size 340 -> 336 B. */
        sub->f6 = ((s16)Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x800) < 0) ? ((u32)-(s16)Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x800) >> 3)
                                                                      /* NEEDED (formlint): cast `(s16)` removed: 9 differing lines, size 340 -> 332 B. */
                                                                      : ((s16)Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x800) >> 3);
        sub->cnt++;
        /* NEEDED (formlint): cast `(u8)` removed: 1 differing line. */
        k = (u8)rec->f0C;
    } else {
        /* NEEDED (formlint): cast `(s16)` removed: 5 differing lines, size 340 -> 336 B. */
        s32 g = (s16)Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x20) > 0;

        sub->f6 = g;
        rec->anim_id = g ? 3 : 4;
        sub->cnt = 4;
        k = (u8)rec->f0C + 1;
    }
    Player_post_request((s32)PS1_A(&rec->pos), 0, 0, (u8)k);
}

extern s8 D_800987B0[];

/* State 4 of near-actor mode 6 (the player was not in front): waits for the posted request (D_800987B0) to end, then animation 5 or 6 by the side.
 * When D_800987B0[0] is 0: clears mask 0x04 of sub.flags, sets fAC = 5 if sub.f6 is nonzero,
 * else 6, and increments sub.cnt. */
void Stg_near_mode6_behind_wait(StgRec *rec) {
    StgSub *s = &rec->sub;

    if (D_800987B0[0] == 0) {
        s->flags &= 0xFFFB;
        if (s->f6 != 0) {
            rec->anim_id = 5;
        } else {
            rec->anim_id = 6;
        }
        s->cnt++;
    }
}


/* State 5 of near-actor mode 6: when the animation ends, restores the saved animation and hands the actor back to its mode f0D & 7.
 * When fA7 is negative: sets fAC = Stg_near_stand_anim(f02) and then overwrites it with sub.f2, sets
 * mask 0x02 of sub.flags and f09 = f0D & 7. */
void Stg_near_mode6_behind_end(StgRec *rec) {
    if (rec->fA7 < 0) {
        rec->anim_id = Stg_near_stand_anim(rec->f02);
        rec->anim_id = rec->sub.f2;
        rec->sub.flags |= 2;
        rec->f09 = rec->f0D & 7;
    }
}

extern u32 St03_near_mode7_step_handlers[];

/* Mode 7 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): the mode Stg_near_selected_mode_set picks for kind 0x11 when the player selects the actor.
 * Runs the state handler of a stage record: calls the function that the table St03_near_mode7_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode7_run(StgRec *obj) {
    PS1_FN(StgFn, St03_near_mode7_step_handlers[obj->sub.cnt])(obj);
}

extern u8 D_800B51BA;
void Camera_move_start_scene_hold(s32 *, s32, s32, s32);
extern s32 D_800A396C;
/* State 0 of near-actor mode 7 (kind 0x11 when selected): player byte +9 = 0x10 and flag 2 off, the scene camera on the actor, the turn to face the player.
 * Saves f56 in sub.f4 and fAC in sub.f2, sets D_800B51B9 = 0x10, D_800B51BA = 0 and clears mask
 * 0x02 of PL_WORK f00. Builds a vector from pos (y minus 0x30) and calls
 * Camera_move_start_scene_hold(v, 0x100, Bearing_between_svec(pos, player pos), D_800A396C + 0x6C).
 * Then sets fAC = Stg_near_stand_anim(f02), sub.f6 = the absolute value of the (s16) turn
 * Bearing_step_yaw(pos, player pos, f56, 0x800) >> 3, and increments sub.cnt. */
void Stg_near_mode7_camera_begin(StgRec *rec) {
    s32 v[4]; /* Camera_move_start_scene_hold passes it on to a copy of four words */
    SVECTOR from;
    PL_WORK *pl = (PL_WORK *)Player_work;
    StgSub *sub;

    rec->sub.f4 = rec->f56;
    rec->sub.f2 = rec->anim_id;
    D_800B51B9 = 0x10;
    D_800B51BA = 0;
    pl->f00 &= 0xFD;
    from = *(SVECTOR *)&rec->pos;
    v[0] = rec->pos.x;
    v[1] = rec->pos.y - 0x30;
    v[2] = rec->pos.z;
    PS1_RESIDUE(v[3]); /* the fourth word is stack residue on the PS1; the copy reads it, so it is zero on the host */
    Camera_move_start_scene_hold(v, 0x100, Bearing_between_svec(&from, (SVECTOR *)&pl->pos), D_800A396C + 0x6C);
    rec->anim_id = Stg_near_stand_anim(rec->f02);
    sub = &rec->sub;
    /* Matching form: repeat the bearing call in each arm, as in the original; do not cache the sign-test result. */
    sub->f6 = ((s16)Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x800) < 0)
                  ? ((u32)-(s16)Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x800) >> 3)
                  : ((s16)Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x800) >> 3); /* matching: the (s16) cast of the turn (without it 6 differing lines, 352 -> 344 B) */
    sub->cnt++;
}

u32 Camera_is_blending(void);
void Player_post_request(s32, s32, s32, s32);
/* State 1 of near-actor mode 7: once Camera_is_blending is 0, posts request 0xD (f0C) and goes on; faces the player meanwhile.
 * When Camera_is_blending() is 0: calls Player_post_request(&pos, 0xD, 0, f0C) and increments sub.cnt. In
 * every case then turns f56 toward the player (+0x14 of Player_work) with Bearing_step_yaw(pos, ...,
 * f56, sub.f6) (mod 0x1000). */
void Stg_near_mode7_request_post(StgRec *rec) {
    PL_WORK *pl = (PL_WORK *)Player_work;

    if (Camera_is_blending() == 0) {
        Player_post_request((s32)PS1_A(&rec->pos), 0xD, 0, (u8)rec->f0C);
        rec->sub.cnt++;
    }
    rec->f56 = (rec->f56 +  Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, rec->sub.f6)) & 0xFFF;
}

s32 Camera_move_end_scene_restore(void);
/* State 2 of near-actor mode 7: faces the player; request done: camera back and state 4; main state 6 entered: state 3.
 * Turns f56 toward the vector at Player_work_pos with Bearing_step_yaw(pos, ..., f56, sub.f6) (mod
 * 0x1000). When D_800987B0[0] is 0: clears mask 0x04 of sub.flags, adds 2 to sub.cnt, sets fAC =
 * Stg_near_stand_anim(f02) and calls Camera_move_end_scene_restore(); else when Game_work == 6
 * increments sub.cnt. */
void Stg_near_mode7_face_track(StgRec *rec) {
    rec->f56 = (rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, rec->sub.f6)) & 0xFFF;
    if (D_800987B0[0] == 0) {
        rec->sub.flags &= 0xFFFB;
        rec->sub.cnt += 2;
        rec->anim_id = Stg_near_stand_anim(rec->f02);
        Camera_move_end_scene_restore();
    } else if (Game_work == 6) {
        rec->sub.cnt++;
    }
}

/* State 3 of near-actor mode 7: waits for main state 3 (Game_play_state) to come back, stops the texts and goes back to state 2.
 * When Game_work == 3: calls Moji_work_stop_all(), Moji_start_stage_message(0, 0xDC) and decrements
 * sub.cnt. */
void Stg_near_mode7_play_wait(StgRec *rec) {
    if (Game_work == 3) {
        Moji_work_stop_all();
        Moji_start_stage_message(0, 0xDC);
        rec->sub.cnt--;
    }
}

extern u8 D_800B51B9;
/* State 4 of near-actor mode 7: turns back to the saved heading; then clears player byte +9, sets its flag 2 and hands the actor back to its mode f0D & 7.
 * delta = Bearing_step_toward_angle(sub.f4, f56, sub.f6). When (s16)delta is 0 or mask 0x80 of f0D is set,
 * and Camera_is_blending() is 0: sets D_800B51B9 = D_800B51BA = 0, mask 0x02 of PL_WORK f00, fAC =
 * sub.f2, mask 0x02 of sub.flags and f09 = f0D & 7. Always adds (s16)delta to f56 (mod 0x1000). */
void Stg_near_mode7_face_end(StgRec *rec) {
    StgSub *sub = &rec->sub;
    PL_WORK *pl = (PL_WORK *)Player_work;
    s32 delta = Bearing_step_toward_angle(sub->f4, rec->f56, sub->f6);

    if ((s16)delta == 0 || ((u8)rec->f0D & 0x80)) {
        if (Camera_is_blending() == 0) {
            D_800B51B9 = 0;
            D_800B51BA = 0;
            pl->f00 |= 2;
            rec->anim_id = sub->f2;
            sub->flags |= 2;
            rec->f09 = (u8)rec->f0D & 7;
        }
    }
    rec->f56 = (rec->f56 + (s16)delta) & 0xFFF;
}

extern u32 St03_near_mode8_step_handlers[];

/* Mode 8 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): the mode Stg_near_selected_mode_set picks for kind 0x49 when the player selects the actor.
 * Runs the state handler of a stage record: calls the function that the table St03_near_mode8_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode8_run(StgRec *obj) {
    PS1_FN(StgFn, St03_near_mode8_step_handlers[obj->sub.cnt])(obj);
}

/* State 0 of near-actor mode 8 (kind 0x49 when selected): animation 8, saves heading and animation, starts the turn to face the player (request f0C).
 * Sets sub.f2 = the old fAC, fAC = 8, increments sub.cnt, sub.f4 = f56 and sub.f6 = the absolute
 * value of the (s16) turn Bearing_step_yaw(pos, Player_work_pos, f56, 0x800) >> 3, then calls
 * Player_post_request(&pos, 0, 0, f0C). */
void Stg_near_mode8_face_begin(StgRec *rec) {
    StgSub *sub;
    u8 old = rec->anim_id;

    rec->anim_id = 8;
    rec->sub.cnt++;
    rec->sub.f4 = rec->f56;
    rec->sub.f2 = old;
    sub = &rec->sub;
    sub->f6 = ((s16)Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, 0x800) < 0) ? ((u32)-(s16)Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, 0x800) >> 3)
                                                              : ((s16)Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, 0x800) >> 3);
    Player_post_request((s32)PS1_A(&rec->pos), 0, 0, (u8)rec->f0C);
}

/* State 1 of near-actor mode 8: faces the player until the posted request (D_800987B0) ends, then animation 9.
 * Turns f56 toward the vector at Player_work_pos with Bearing_step_yaw(pos, ..., f56, sub.f6) (mod
 * 0x1000). When D_800987B0[0] is 0: sets fAC = 9, clears mask 0x04 of sub.flags and increments
 * sub.cnt. */
void Stg_near_mode8_face_track(StgRec *rec) {
    rec->f56 = (rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, rec->sub.f6)) & 0xFFF;
    if (D_800987B0[0] == 0) {
        rec->anim_id = 9;
        rec->sub.flags &= 0xFFFB;
        rec->sub.cnt++;
    }
}

/* State 2 of near-actor mode 8: turns back to the saved heading; with the animation ended, restores it and hands the actor back to its mode f0D & 7.
 * delta = Bearing_step_toward_angle(sub.f4, f56, sub.f6). When fA7 is negative and (s16)delta is 0: sets fAC
 * = Stg_near_stand_anim(f02) and then overwrites it with sub.f2, sets mask 0x02 of sub.flags and f09 =
 * f0D & 7. Always adds (s16)delta to f56 (mod 0x1000). */
void Stg_near_mode8_face_end(StgRec *rec) {
    s32 delta = Bearing_step_toward_angle(rec->sub.f4, rec->f56, rec->sub.f6);

    if (rec->fA7 < 0 && (s16)delta == 0) {
        rec->anim_id = Stg_near_stand_anim(rec->f02);
        rec->anim_id = rec->sub.f2;
        rec->sub.flags |= 2;
        rec->f09 = rec->f0D & 7;
    }
    rec->f56 = (rec->f56 + (s16)delta) & 0xFFF;
}

extern u32 D_800B5334;

/* Called by Stg_near_actor_step when the sub-record's flag 2 is set: switches the actor the player has selected to its mode for the kind.
 * When the record at D_800B5334 is this record: sets its f09 = 6 (f02 == 0x34), 7 (f02 == 0x11),
 * 8 (f02 == 0x49) or else 4, sets sub.cnt = 0 and sets mask 0x04 and clears mask 0x02 of
 * sub.flags. */
void Stg_near_selected_mode_set(StgRec *rec) {
    StgRec *obj;
    StgSub *sub; __typeof__(obj->f02) _fl1;

    obj = PS1_P(StgRec, D_800B5334);
    sub = &rec->sub;
    if (obj == rec) {
        _fl1 = obj->f02; if (_fl1 == 0x34) {
            obj->f09 = 6;
        } else if (_fl1 == 0x11) {
            obj->f09 = 7;
        } else if (_fl1 == 0x49) {
            obj->f09 = 8;
        } else {
            obj->f09 = 4;
        }
        sub->cnt = 0;
        sub->flags = (sub->flags | 4) & 0xFFFD;
    }
}

/* The action animation of a near actor of kind f02, which the idle and other mode handlers play after a wait (stored in fAC).
 * Returns by (arg0 & 0xFF): 0 for 0, 0x39 and 0x50; 1 for 0x11; 9 for 0x2A; 8 or 9 (8 | (rand()
 * & 1)) for 0x53; 8 otherwise. */
s32 Stg_near_action_anim(s32 kind) {
    switch (kind & 0xFF) {
    case 0:
    case 0x39:
    case 0x50:
        return 0;
    case 0x11:
        return 1;
    case 0x2A:
        return 9;
    case 0x53:
        return (rand() & 1) | 8;
    default:
        return 8;
    }
}

/* Returns 1 when the low byte of kind is 0x11, else 0. */
s32 Stg_near_stand_anim(s32 kind) {
    return (kind & 0xFF) == 0x11;
}

/* The walk animation of a near actor of kind f02 (callers store it in fAC beside the walk speed of Stg_near_move_speed).
 * Returns 0 when arg0 is 0x39, 0x4C or 0x4D, else 1. */
s32 Stg_near_walk_anim(u8 kind) {
    switch (kind) {
    case 0x39:
    case 0x4C:
    case 0x4D:
        return 0;
    }
    return 1;
}

extern u8 St03_near_walk_speeds[];

/* The move speed of a near actor (stored in f44): sel 1 the kind's walk speed from its byte table, else a run speed by kind (0x40, 0x140 or 0x180).
 * When (u8)sel is not 1: returns 0x40 if f02 == 0x2A, 0x140 if f02 == 5, else 0x180. Otherwise
 * returns St03_near_walk_speeds[f02]. */
s16 Stg_near_move_speed(StgRec *rec, s32 sel) {
    if ((u8)sel != 1) { /* (u8) kept: without it 3 differing lines, 80 -> 76 B */
        if (rec->f02 == 0x2A) { /* f02 reread at each test: a cached local gives 5 differing lines (formlint) */
            return 0x40;
        }
        if (rec->f02 == 5) {
            return 0x140;
        }
        return 0x180;
    }
    return St03_near_walk_speeds[rec->f02];
}


/* Whether the record lies within `range` of the player on both ground axes: the player's position (Player_work_pos, D_800B51C8) against the record's moved
 * by the vector Offset_rotate_y makes from (dist << 4, 0) and the record's angle, each distance plus `range` as an unsigned halfword below twice range's
 * low halfword. Returns 1 or 0. The callers in this file pass (0x40, 0x64) mostly, also (0, the record's f368) and (0xFA, 0xC8).
 * The two tests are nested ifs returning 1, then 0: the `&&` gives the result in a2 and a move into v0 (21 differing lines, docs/hard/hard-m7-swfix13.md). */
u8 Stg_player_in_front_box(StgRec *rec, s32 dist, s32 range) {
    s32 off[4]; /* a VECTOR: Offset_rotate_y writes all four words */
    s32 ox;
    s32 oz;
    s32 dx;
    s32 dz;
    s32 lim;

    Offset_rotate_y(off, rec->f56, (s16)(dist * 0x10), 0, 0);
    ox = ((s16 *)off)[1];
    oz = ((s16 *)off)[5];
    dx = range + ((u16)rec->pos.x + ox - (u16)Player_work_pos[0]);
    dz = range + ((u16)rec->pos.z + oz - (u16)D_800B51C8[0]);
    lim = (range & 0xFFFF) * 2;
    if ((dx & 0xFFFF) < lim) {
        if ((dz & 0xFFFF) < lim) {
            return 1;
        }
    }
    return 0;
}

extern u32 St03_forest_script_actor_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St03_forest_script_actor_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St03_dispatch_forest_script_actor(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St03_forest_script_actor_handlers[obj->f08])(obj);
}

INCLUDE_RODATA("asm/us/ovl/st03/nonmatchings/text_801048E0", St03_roamer_hit_bearing_origin);
