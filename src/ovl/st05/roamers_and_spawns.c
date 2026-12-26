/* DATA-OK: code, not data. The hex literals are record field offsets, masks, limits and flag values; the unit passed the hygiene check's 1024-literal limit
 * as more of its functions became C (the swarm run and lane 3 together). */
#include "common.h"
#include "actoranim.h"
#include "memmap.h"
#include "mojislot.h"
#include "objhdr.h"
#include "ovl/st05obj.h"
#include "ovl/stgrec.h"
#include "ovl/titlectl.h"
#include "plwork.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "playerpos.h"
#include "bearing.h"
#include "psyq/libc.h"
#include "psyq/libgpu.h"
#include "scene.h"
#include "actorhelpers.h"
#include "nearobj.h"
#include "stage_id.h"
extern u16 Game_stage;
void Contact_clear_carry_links(s32 object_addr);
void Stg_spawn_list_by_index(s32);
s32 Chase_step_toward_player(void *, u8 *);
void Camera_step_scene_script(void);
void Scene_step_script_record(void);
void Stg_leash_obj_hover(StgRec *);
void St05_spawn_timed_offset_effect(StgRec *, s32);
s16 Stg_near_move_speed(StgRec *, s32);
void Moji_work_stop_all(void);
extern s8 Game_work[];
void Pool_defer_classE0_free(u8 *rec);
void Pool_defer_class60_free(u8 *rec);
void Pool_defer_class40_free(u8 *rec);
void Pool_defer_class20_free(u8 *rec);
extern u32 St05_pool_20_handler_rows[], St05_pool_40_handler_rows[], St05_pool_60_handlers[], St05_effect_kind_handlers[], St05_pool_C0_handlers[], St05_pool_E0_handlers[];
void Stg_install_kind_handlers(void);
extern u32 St05_entry_backdrop_lists[], St05_entry_spawn_lists[], St05_entry_scratchpad50_words[], St05_entry_environment_indices[];
extern u32 St05_entry_environment_records[], St05_environment_blocks[]; /* 40-byte and 8-byte records, passed on by address */
extern s16 St05_entry_tile_swap_cells[];
extern s8 D_800C1B61[], D_800C356D[];
extern s8 D_800B5320[], D_800B5321[], D_800B55FE[];
extern u8 D_80164004[], D_80164005[], D_80164006[], D_80164007[];
extern u8 D_80164008[]; /* a word per entry (PS1-layout) */
void Map_overlay_select_stage_row(s32);
void St05_apply_chapter_lock_rows(void);
s32 Map_cell_tile(s16 *);
void Stg_entry_setup(void);
void Title_step_linked_actor_modes(TitleCtl *controller);
s32 Sound_queue_command_at(s32 id, StgPos *at);
extern u32 St05_player_work_addr;
void Title_step_actor_shift_z_and_sound_111(TitleCtl *h);
void Title_open_message_05_and_release_actor(TitleCtl *h);
void St05_idle_title_message_cue_1(TitleCtl *ctl);
void Title_open_message_0E_and_cue_paprika(TitleCtl *h);
void Model_rows_copy_with_delta(u32, u32, s32);
s32 Math_pack_divmod_scaled(u32, s32, s32, u32);
extern s8 St05_title_glyph_pair_first;
extern s8 St05_title_glyph_pair_second;
void Title_open_message_08_and_apply_model_cues(TitleCtl *h);
void Stg_run_row_handler(StgHdlRec *handler);
void St05_idle_shared_title_cue(TitleCtl *ctl);
u8 *Pool_take_class20_actor(void);
u8 *Pool_take_class40_actor(void);
void Math_round_fixed_to_s16(s32 *, s16 *);
void St05_spawn_tron_talk_point_and_paprika(void);
extern u8 D_800A395A;
extern u8 D_800A395B;
extern s32 St05_title_camera_commands[0x1D];
extern s32 St05_title_scene_cues[4];
extern s8 St05_loader_eye_offset_mode;
extern s8 St05_loader_bg_enabled;
extern u32 D_800BC7F0;
void Camera_init_scene_motion(s32, s32, s32);
u8 *Scene_spawn_record(u8 *spawn_record);
void St05_init_title_scene_script(StgRec *rec);
void Stg_run_row_handler_b(StgHdlRec *handler);
void Cd_enqueue_6(s32 file);
void Pool_free_below_entry_area(u8 *);
extern s16 Player_work_kind;
void Title_request_stream_55(TitleCtl *handler);
typedef struct {
    u8 pad0[0xA];
    s16 fA;         /* 0x0A */
} StgHalfA;
STATIC_ASSERT(sizeof(StgHalfA) == 0xC, stghalfa_size);
void St05_set_stage_5_entry_request(s32);
void Title_cue_request_entry_3_actor_mode_0(TitleCtl *h);
extern s8 St05_loader_tile_0_channel_0;
extern s8 St05_loader_tile_0_channel_1;
extern s8 St05_loader_tile_0_channel_2;
extern s8 St05_loader_tile_1_channel_0;
extern s8 St05_loader_tile_1_channel_1;
extern s8 St05_loader_tile_1_channel_2;
void Title_cue_three_actors_state_2(TitleCtl *h);
void Title_cue_request_entry_3_actors_f08_2(TitleCtl *h);
void Title_cue_actor_mode_0_state_2(TitleCtl *h);
void Title_cue_actor_state_3(TitleCtl *h);
void Title_cue_actor_state_4(TitleCtl *h);
void Title_cue_request_entry_1_clear_actor_flag_02(TitleCtl *h);
extern s16 Player_work_saved_rot;
extern s16 D_800B55F4;
extern u8 D_800B55F8;
extern s8 D_800B5318;
extern s8 D_800B5319;
void St05_step_title_scene_channel_ramp(TitleCtl *header);
void Title_step_actor_mode_5_and_fade(TitleCtl *handler);
extern s8 D_800B5224[];
extern s16 St05_loader_player_y_step;
void Title_step_scene_player_arc(TitleCtl *h);
void Title_finish_scene_player_arc(TitleCtl *h);
void Title_cue_bump_actor_then_release_at_122(TitleCtl *h);
void Title_cue_clear_player_f168_f169(TitleCtl *h);
extern s16 D_800C3560;
extern s16 D_800C3562;
extern s16 D_800C3564;
extern s16 D_800C356A;
extern s8 D_800C356C;
extern u8 D_800C3570;
extern u8 D_800C3571;
void Memory_copy_blocks32(void *src, void *dst, s32 blocks);
extern u32 D_80098934[];
extern u8 St05_loader_bg_tiles[];
extern u8 St05_loader_bg_modes[];
void St05_draw_title_loader_background_tile(void);
extern u32 St05_f04_handlers[];
void Stg_dispatch_f04(StgRec *obj);
void St05_idle_intro_cue_0(TitleCtl *ctl);
void St05_select_cursor_cue_scripts(s32);
void St05_step_cursor_cue_scripts(u8 *);
void St05_step_intro_cursor_cues(TitleCtl *h);
void St05_advance_intro_actor_mode(StgRec *rec);
void St05_finish_intro_cursor_cues(TitleCtl *h);
void Pool_release_small_effect(u8 *rec);
extern u8 Pool_class80_records[];
extern u8 St05_intro_pool_release_spawn_record[0x14];
void St05_release_effect_pool_and_spawn_intro_actor(TitleCtl *scene);
extern u8 St05_intro_cue_spawn_record[];
void St05_spawn_intro_actor_on_cue(TitleCtl *h);
void St05_idle_intro_cue_5(TitleCtl *ctl);
void St05_idle_intro_cue_6(TitleCtl *ctl);
typedef struct {
    u16 cur;        /* 0x00 */
    u16 prev;       /* 0x02, also the global St05_cue_cursor_a_previous */
    s16 idx;        /* 0x04, also the global St05_cue_cursor_a_index */
    u16 cur2;        /* 0x06 */
    u16 prev2;        /* 0x08 */
    s16 idx2;       /* 0x0A */
    u32 tab;        /* 0x0C PS1 address of a s16 table, also the global St05_cue_cursor_a_table */
    u32 tab2;       /* 0x10 PS1 address of a u16 table */
} StgCursor;
PS1_LAYOUT(StgCursor, 0x14);
extern StgCursor St05_cue_cursors;
extern u16 St05_cue_cursor_a_previous;
extern s16 St05_cue_cursor_a_index;
extern u32 St05_cue_cursor_a_table;
typedef struct {
    u8 flags;
    u8 pad1[3];
    u32 fn;
    u8 pad8[4];
} ObjSlot;
PS1_LAYOUT(ObjSlot, 12);
typedef void SlotFn(ObjSlot *);
extern ObjSlot St05_scene_slots[8];
extern u32 St05_scene_0C_0E_state_handlers[];
void Sce_flag_clear(u32 n);
/* The title screen's per-frame step: the handler of the controller's state St05_scene_0C_0E_state_handlers[c->state], then the code of every live slot of St05_scene_slots (called with the
 * slot), then Sce_flag_clear on the four flags 0x619..0x61C. */
void St05_run_scene_0E_with_slots(TitleCtl *c);
extern u8 D_800A395C;
extern s8 D_800C1B11;
extern u32 St05_title_continue_callback[], St05_title_continue_camera_script[];
s32 Actor_end_check(u8 *);
void Actor_work_clear(u8 *);
void Scene_reset_script_counters(void);
void Sound_queue_command(u16, s32, s32);
void Scene_advance_script_record(void);
s32 Scene_check_skip_request(void);
void Player_clear_request(void);
void Cd_enqueue_2(s32, s32, s32);
void Sound_key_off_voices_15_to_23(void);
void Stg_run_queued_obj_handlers(void);
void Stg_scene_slot_start(s32, s32);
void Stg_scene_slot_stop(s32);
void Stg_scene_slots_reset(void);
void Stg_step_title_continue(TitleCtl *c);
void St05_run_scene_0C_with_slots(TitleCtl *c);
void Stg_step_camera_and_scene_scripts(TitleCtl *ctl);
s32 Pool_class_of_id(u32 id);
extern u32 St05_pending_slot_mask;
extern u32 St05_spawned_slot_actors[];
extern u32 St05_scene_slot_handlers[];
extern u8 Stage_request_stage;
extern u8 Stage_request_entry;
extern s16 Fade_timer;
extern u32 D_80098A58;
extern u8 Camera_eye_object[]; /* the camera object (PS1-layout) */

/* A view of the camera object Camera_eye_object with its eye words at 0x10..0x18 (16.16 fixed point; m7-subrec38): read as words by main
 * Camera_build_eye (lw Camera_motion_pos_x/Camera_motion_pos_y/Camera_motion_pos_z) and st1b Flutter_step_scene_dialogue (lw/sw +=), as st06's StgCamObj views them. The
 * target words at 0x40..0x48 stay padding: no second word-width reader (Camera_build_eye reads their high halves with lh). */
typedef struct {
    u8 pad00[0x10];
    s32 eye[3];   /* 0x10 */
    u8 pad1C[0x30];
} St05CamObj;
PS1_LAYOUT(St05CamObj, 0x4C);
extern s8 D_80137E78;
void Camera_reset_to_player(void);

/* A cut-scene controller (state byte scene->f04): state 0 sets scene flag 0x7E0; state 1 waits for Actor_end_check on the player, then gives it
 * kind 3, saves the position (0x400, -1, 0x1D1F) with a zero rotation, sets bit 0x10 of fBD and puts the camera object 0x3840 behind the
 * player's heading; state 2 waits for the fade (Fade_timer); states 3 and 4 start messages 0x2F and 0x31 (4 once the pad word's bit
 * 0x08000000 is clear); state 5 releases the player (Actor_work_clear) and picks D_80137E78 at random below 24; state 6 keeps the camera
 * behind the player (it stays there); state 7 starts message 0x35; state 8 fills the camera request (D_800C3560..D_800C3571, mode 1);
 * state 9 waits for request mode 2, moves it to 3, clears flags 0x7E0 and 0x208, releases the player and ends the controller. */
/* Lock the Downtown scene while the camera follows behind the player.
 * Queue the three messages and submit the closing camera request.
 * Clear the scene lock and release the player once the request advances. */
void Stg_step_downtown_camera_scene(StgRec *scene) {
    St05CamObj *camera = (St05CamObj *)Camera_eye_object; /* PS1-layout */
    u16 camera_yaw; /* stays u16: widening it to s32 or u32 changes 61 lines and grows the function from 1088 to 1096 bytes (formlint) */
    s32 cos_yaw;
    s8 *request_mode;

    switch (scene->f04) {
    case 0:
        Sce_flag_set(0x7E0);
        scene->f04++;
        break;
    case 1:
        if (Actor_end_check(Player_work) != 0) {
            ((PL_WORK *)Player_work)->kind = 3;
            ((PL_WORK *)Player_work)->f09 = 1;
            ((PL_WORK *)Player_work)->savedPos.x = 0x400;
            ((PL_WORK *)Player_work)->savedPos.y = -1;
            ((PL_WORK *)Player_work)->savedPos.z = 0x1D1F;
            ((PL_WORK *)Player_work)->savedFix.x = 0x04000000;
            ((PL_WORK *)Player_work)->savedFix.y = -0x10000;
            ((PL_WORK *)Player_work)->savedFix.z = 0x1D1F0000;
            ((PL_WORK *)Player_work)->savedRot.x = 0;
            ((PL_WORK *)Player_work)->savedRot.y = 0;
            ((PL_WORK *)Player_work)->savedRot.z = 0;
            ((PL_WORK *)Player_work)->f448 = 0;
            ((PL_WORK *)Player_work)->fBD |= 0x10;
            Camera_init_scene_motion(0, 0, 0);
            /* the camera yaw is stored before the angle is taken: the other way round one load serves both (7 differing lines) */
            *(s32 *)((u8 *)camera + 0x40) = (u32)(((PL_WORK *)Player_work)->rot.y + 0x800) << 16; /* PS1-layout */
            camera_yaw = (((PL_WORK *)Player_work)->rot.y + 0x800) & 0xFFF;
            camera->eye[0] = ((PL_WORK *)Player_work)->savedFix.x - rsin(camera_yaw) * 0x3840;
            PC_HOOK(interp_event, 29);
            cos_yaw = rcos(camera_yaw);
            *(s32 *)((u8 *)camera + 0x44) = 0x800000; /* PS1-layout */
            *(s32 *)((u8 *)camera + 0x48) = 0x2000000; /* PS1-layout */
            camera->eye[2] = ((PL_WORK *)Player_work)->savedFix.z - cos_yaw * 0x3840;
            camera->eye[1] = ((PL_WORK *)Player_work)->savedFix.y - 0x2BC0000;
            scene->f04++;
        }
        break;
    case 2:
        if (Fade_timer == 0) {
            scene->f04++;
        }
        break;
    case 3:
        Moji_start_stage_message(0, 0x2F);
        scene->f04++;
        break;
    case 4:
        if (!(D_80098A58 & 0x08000000)) {
            Moji_start_stage_message(0, 0x31);
            scene->f04++;
        }
        break;
    case 5:
        if (!(D_80098A58 & 0x08000000)) {
            Actor_work_clear(Player_work);
            D_80137E78 = rand() % 24;
            scene->f04++;
        }
        break;
    case 6:
        /* The heading is read as halfword 0x2B of the record (rot.y, PS1-layout), twice: through ->rot.y cse merges the two reads into one lh (3 differing lines);
         * the yaw is stored before the angle is taken, as in state 1 (the other way round: 6 differing lines) */
        *(s32 *)((u8 *)camera + 0x40) = (u32)(((s16 *)(PL_WORK *)Player_work)[0x2B] + 0x800) << 16; /* PS1-layout */
        PC_HOOK(interp_event, 43);
        camera_yaw = (((s16 *)(PL_WORK *)Player_work)[0x2B] + 0x800) & 0xFFF; /* PS1-layout */
        camera->eye[0] = ((PL_WORK *)Player_work)->fix.x - rsin(camera_yaw) * 0x3840;
        camera->eye[2] = ((PL_WORK *)Player_work)->fix.z - rcos(camera_yaw) * 0x3840;
        camera->eye[1] = ((PL_WORK *)Player_work)->fix.y - 0x2BC0000;
        break;
    case 7:
        if (Actor_end_check(Player_work) != 0) {
            Moji_start_stage_message(0, 0x35);
            scene->f04++;
        }
        break;
    case 8:
        if (!(D_80098A58 & 0x08000000)) {
            D_800C356C = 1;
            Stage_request_stage = 8;
            Stage_request_entry = 2; /* stored after 356E, as the request filler of st1b does; written after 356A (the asm's store order) the constant 2 is loaded later (3 differing lines) */
            D_800C3560 = -0x21;
            D_800C3562 = -0x41;
            D_800C3564 = 0x20F;
            D_800C356A = 0x800;
            D_800C356D[0] = 0;
            D_800C3571 = 0xA;
            D_800C3570 = 2;
            scene->f04++;
        }
        break;
    case 9:
        request_mode = &D_800C356C; /* the request mode through a pointer: read and written as D_800C356C it is addressed absolutely twice (6 differing lines) */
        if (*request_mode == 2) {
            (*request_mode)++;
            Sce_flag_clear(0x7E0);
            Sce_flag_clear(0x208);
            Actor_work_clear(Player_work);
            D_800A395C = 1;
            Camera_reset_to_player();
            scene->f00 = 0;
        }
        break;
    }
}

/* Empty stage handler; returns without reading or changing state. */
void func_80106514(void) {}

/* Empty stage handler; returns without reading or changing state. */
void func_8010651C(void) {}

/* When f08 != 0xFF: calls the code address in word 1 of the table at fA4, with the record. A copy of main Scene_run_takeoff_handler
 * (user 2026-11-24 rule: "takeoff" names main's caller, so a behaviour name); st05's third copy by address (suffix rule). */
void Stg_run_row_handler_c(StgHdlRec *handler) {
    if (handler->first_selector != 0xFF) {
        PS1_FN(TitleFn, PS1_P(u32, handler->script_record)[1])((TitleCtl *)handler);
    }
}

void Fade_start_task(u32);

/* Title state handler: starts stage program 10 (Fade_start_task), waits for the fade (Fade_timer), then fills the
 * intro camera request (position (-64, -1, 208), yaw 1024, mode 2) and clears h->f00 to stop the controller.
 * The fill is independent stores only, so their order is not a device (user ruling Q3, 2026-11-01). */
void Title_intro_camera_request(TitleCtl *h) {
    switch (h->state) {
    case 0:
        Fade_start_task(0xA);
        h->state = h->state + 1;
        break;
    case 1:
        if (Fade_timer == 0) {
            h->state = h->state + 1;
        }
        break;
    case 2:
        D_800C356C = 2; /* the mode first, as the other request fillers write it */
        Stage_request_stage = 0xF;
        Stage_request_entry = 1;
        D_800C3560 = -0x40;
        D_800C3562 = -1;
        D_800C3564 = 0xD0;
        D_800C356A = 0x400;
        D_800C356D[0] = 0;
        D_800C3571 = 0xFF;
        D_800C3570 = 2;
        h->active = 0;
        break;
    }
}

void Scene_advance_script_record(void);

/* The first cue of the scene table St05_message_78_scene_cues: when f10 == 0 it opens message 0x78 (Moji_start_stage_message(0, 0x78)); once the message bit 0x08000000
 * of D_80098A58 is clear: the fade Fade_start_task(9), state = 0, and Scene_advance_script_record() advances the script record. */
void St05_scene_cue_message_78_then_fade(TitleCtl *h) {
    if (((StgRec *)h)->f10 == 0) {
        Moji_start_stage_message(0, 0x78);
    }
    if (!(D_80098A58 & 0x08000000)) {
        Fade_start_task(9);
        ((StgRec *)h)->state = 0;
        Scene_advance_script_record();
    }
}

extern u8 St05_after_fade_spawn_record[0x14];
extern s32 St05_after_fade_camera_commands[0x1D];

/* Wait for the fade to finish, then spawn the scene actor and
 * save the player's scripted pose. Install the camera commands,
 * start stage program 1 and advance the scene cue. */
void St05_start_scene_camera_script_after_fade(TitleCtl *scene) {
    if (Fade_timer == 0) {
        Scene_spawn_record(St05_after_fade_spawn_record);
        ((PL_WORK *)Player_work)->savedPos.x = -0x100;
        ((PL_WORK *)Player_work)->savedPos.y = -1;
        ((PL_WORK *)Player_work)->savedPos.z = 0xB00;
        ((PL_WORK *)Player_work)->savedFix.x = -0x1000000;
        ((PL_WORK *)Player_work)->savedFix.y = -0x10000;
        ((PL_WORK *)Player_work)->savedFix.z = 0x0B000000;
        ((PL_WORK *)Player_work)->savedRot.y = 0x200;
        ((StgRec *)scene)->f07 = 1;
        Camera_init_scene_motion(0, 0, 0);
        D_800BC7F0 = PS1_A(St05_after_fade_camera_commands);
        Fade_start_task(1);
        Scene_advance_script_record();
    }
}


/* When Fade_timer == 0: state = 1, Scene_advance_script_record(). State 1 lets phase 3 of the controller (St05_step_cue_script_scene) end the scene
 * on a skip press (Scene_check_skip_request). */
void Stg_scene_cue_arm_skip_after_fade(TitleCtl *h) {
    if (Fade_timer == 0) {
        ((StgRec *)h)->state = 1;
        Scene_advance_script_record();
    }
}

/* The fourth cue of St05_message_78_scene_cues (after Stg_scene_cue_arm_skip_after_fade): when f10 == 1 it opens message 0x79 (Moji_start_stage_message(0, 0x79)) and asks
 * the record at f24 for animation 8 (f0E = 8, its request flag f0D = 1); when f10 == 0x3D Scene_advance_script_record() advances the script record. */
void St05_scene_cue_message_79_and_actor_anim_8(TitleCtl *h) {
    if (((StgRec *)h)->f10 == 1) {
        Moji_start_stage_message(0, 0x79);
        PS1_P(StgRec, ((StgRec *)h)->f24)->f0E = 8;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f0D = 1;
    }
    if (((StgRec *)h)->f10 == 0x3D) {
        Scene_advance_script_record();
    }
}


void Scene_advance_script_record(void);
extern u32 D_80098A58;

/* When mask 0x08000000 of D_80098A58 is clear and f10 >= 0xB6: Fade_start_task(9), state = 0, Scene_advance_script_record(). */
void St05_advance_scene_cue_after_message_frame_B6(TitleCtl *h) {
    StgRec *obj = (StgRec *)h;
    if (!(D_80098A58 & 0x08000000) && (obj->f10 >= 0xB6)) {
        Fade_start_task(9);
        obj->state = 0;
        Scene_advance_script_record();
    }
}

/* Empty stage handler; returns without reading or changing state. */
void func_8010689C(void) {}

void Pool_apply_flags(s32 a, s32 b);
extern s32 St05_message_78_scene_cues;

/* Sets the table pointer at fA4 to St05_message_78_scene_cues, clears bytes 0x7, 0xA and 0xB and the word at +0xC, then Pool_apply_flags(0x56, 5) and Sce_flag_clear(0x246). */
void St05_init_scene_cue_script(StgRec *obj) {
    ((StgHdlRec *)obj)->script_record = PS1_A(&St05_message_78_scene_cues); /* the word at 0xA4 as StgHdlRec has it (StgRec has a byte there); as st04 does */
    obj->f0B = 0;
    obj->state = 0;
    STG_SET_BYTE_QUAD(obj->f0C, obj->f0D, obj->f0E, obj->f0F, 0, 0, 0, 0);
    obj->f07 = 0;
    obj->state = 0;
    Pool_apply_flags(0x56, 5);
    Sce_flag_clear(0x246U);
}

/* As Stg_run_row_handler_c: when f08 != 0xFF, calls the code address in word 1 of the table at fA4. */
void Stg_run_row_handler_d(StgHdlRec *handler) {
    if (handler->first_selector != 0xFF) {
        PS1_FN(TitleFn, PS1_P(u32, handler->script_record)[1])((TitleCtl *)handler);
    }
}

void Moji_stop_slot(s32);
extern u8 D_800B51B9;
void Scene_add_fade_step(s32);

/* Switch on f04; cases 0 to 4 advance it (3 only in its first two branches), case 5 ends the record with f00 = 0. 0: St05_init_scene_cue_script(rec). 1: when Actor_end_check(player) != 0: the player's kind (0x08) = 3, f09 = 0, f448 = 0x30, Fade_start_task(1). 2: waits for Fade_timer == 0.
 * 3: f08 == 0xFF advances; when Scene_check_skip_request() != 0, state == 1 and Fade_timer == 0: Moji_stop_slot(0), Fade_start_task(9), advance; else Stg_run_row_handler_d(rec), Camera_step_scene_script() when f07 != 0, Scene_step_script_record(). 4: when
 * Fade_timer == 0: Fade_start_task(1), D_800A395C = 1, Camera_reset_to_player(), Pool_defer_class20_free on the record at f24, Pool_apply_flags(0x56, 0xA), Scene_add_fade_step(0xF), Camera_reset_to_player(). 5: when Fade_timer == 0:
 * Actor_work_clear(player) and f00 = 0. */
void St05_step_cue_script_scene(StgRec *h) {
    PL_WORK *pl = (PL_WORK *)Player_work; /* a local only so the address is formed once at entry (s1), as the original; case 5 reads Player_work again */
    switch (h->f04) {
    case 0:
        St05_init_scene_cue_script(h);
        h->f04++;
        break;
    case 1:
        if (Actor_end_check((u8 *)pl) != 0) {
            /* kind (0x08) and f09 are stored through their absolute alias symbols, as the original does; pl->kind / pl->f09 would use s1 (8 differing lines) */
            *(u8 *)&Player_work_kind = 3;
            D_800B51B9 = 0;
            pl->f448 = 0x30;
            h->f04++;
            Fade_start_task(1);
        }
        break;
    case 2:
        if (Fade_timer == 0) {
            h->f04++;
        }
        break;
    case 3:
        if (h->f08 == 0xFF) {
            h->f04++;
            break;
        }
        if (Scene_check_skip_request() != 0 && h->state == 1 && Fade_timer == 0) {
            Moji_stop_slot(0);
            Fade_start_task(9);
            h->f04++;
            break;
        }
        Stg_run_row_handler_d((StgHdlRec *)h);
        if (h->f07 != 0) {
            Camera_step_scene_script();
        }
        Scene_step_script_record();
        break;
    case 4:
        if (Fade_timer == 0) {
            Fade_start_task(1);
            D_800A395C = 1;
            Camera_reset_to_player();
            h->f04++;
            Pool_defer_class20_free((u8 *)PS1_P(u8, h->f24));
            Pool_apply_flags(0x56, 0xA);
            Scene_add_fade_step(0xF);
            Camera_reset_to_player();
        }
        break;
    case 5:
        if (Fade_timer == 0) {
            Actor_work_clear(Player_work);
            h->f00 = 0;
        }
        break;
    }
}

extern s32 St05_area_lock_ids;
extern StgEnt8 St05_area_lock_flag_rows[];
extern s32 D_800989FC;
extern s8 D_800C1B62[];
void Stg_bind_window_node_to_tile(void);

/* Scene_apply_area_lock_rows(St05_area_lock_ids, St05_area_lock_flag_rows[D_800C1B62[0]]); when D_800C1B62[0] == 0, it is called again with entry 13 when Sce_flag_test(1) is set, else with entry 12 when Sce_flag_test(2) is set. When D_800C1B62[0] is 9 or 10 and
 * D_800C1B61[0] == 0: Stg_bind_window_node_to_tile(). Then D_800989FC = 0. */
void St05_apply_chapter_lock_rows(void) {
    Scene_apply_area_lock_rows((u8 *)&PS1_RAM_REF(s32, St05_area_lock_ids), (u8 *)&St05_area_lock_flag_rows[D_800C1B62[0]]);
    if (D_800C1B62[0] == 0) {
        if (Sce_flag_test(1) != 0) {
            Scene_apply_area_lock_rows((u8 *)&PS1_RAM_REF(s32, St05_area_lock_ids), (u8 *)&St05_area_lock_flag_rows[13]);
        } else if (Sce_flag_test(2) != 0) {
            Scene_apply_area_lock_rows((u8 *)&PS1_RAM_REF(s32, St05_area_lock_ids), (u8 *)&St05_area_lock_flag_rows[12]);
        }
    }
    if ((u32)((u8)D_800C1B62[0] - 9) < 2 && D_800C1B61[0] == 0) {
        Stg_bind_window_node_to_tile();
    }
    D_800989FC = 0;
}

extern u32 St05_area_scene_handlers[], St05_area_handler_rows[];
extern TitleCtl D_800989F8;

/* The handlers of St05_area_scene_handlers return a flag (1 = moved on, 0 = reset) that the dispatcher drops, so the table is called through a value-returning type. */
typedef s32 TitleFnR(TitleCtl *);

/* Run the handler the current entry D_800C1B61 selects on the title controller: from the stage's own table while the scene
 * flag 0x1FF is clear (a stage byte of 0xB sets the flag instead), then from the table the stage byte D_800C1B62 selects
 * once the flag is set. */
void Stg_run_area_scene_handler(void) {
    if (Sce_flag_test(0x1FF) == 0) {
        if (D_800C1B62[0] != 0xB) {
            PS1_FN(TitleFnR, St05_area_scene_handlers[D_800C1B61[0]])(&D_800989F8);
        } else {
            Sce_flag_set(0x1FF);
        }
    }
    if (Sce_flag_test(0x1FF) != 0) {
        PS1_FN(TitleFn, PS1_P(u32, St05_area_handler_rows[D_800C1B62[0]])[D_800C1B61[0]])(&D_800989F8);
    }
}

extern u8 St05_tron_paprika_lock_flags[];
s32 St05_test_flag_200_and_arm_object(void);

/* Selects the area entry from the story flags. On the route that spawns
 * Tron and Paprika, waits for either event 0x641 or 0x642 before advancing
 * the area state and registering its next scene entries. */
void St05_step_tron_paprika_area(TitleCtl *ctl) {
    s32 st = ctl->state;
    if (st != 1) {
        /* the original's compare chain (== 1, < 2, == 0) of a two-case dispatch without a jump table; an s32 copy keeps the signed slti */
        if (st >= 2) {
            return;
        }
        if (st != 0) {
            return;
        }
        if (!(St05_test_flag_200_and_arm_object() & 0xFF)) { /* the mask is kept: removing it changes 7 lines and shrinks the function from 364 to 360 bytes */
            if (Sce_flag_test(0x208) != 0) {
                Scene_start_transition(0x50);
            } else if (Sce_flag_test(2) != 0) {
                Stg_spawn_list_by_index(2);
                if (Sce_flag_test(1) != 0) {
                    Stg_run_queued_obj_slot_a(1);
                    Stg_run_queued_obj_slot_a(2);
                } else {
                    St05_spawn_tron_talk_point_and_paprika();
                    ctl->state = 1;
                    return;
                }
            } else if (Sce_flag_test(5) == 0) {
                goto no_button; /* the original lays the no-button arm out after the shared state = 0xFF tail; the if/else form puts it first */
            } else {
                Stg_spawn_list_by_index(1);
            }
        }
        ctl->state = 0xFF;
        return;
    no_button:
        Scene_start_transition(0xC);
        SCENE_STATE_BYTE = 0;
        ctl->state = 0xFF;
        return;
    }
    if ((Sce_flag_test(0x641) != 0) || (Sce_flag_test(0x642) != 0)) {
        Scene_start_transition(5);
        Sce_flag_set(1);
        Scene_apply_area_lock_rows((u8 *)&PS1_RAM_REF(s32, St05_area_lock_ids), St05_tron_paprika_lock_flags);
        ctl->state = 0xFF;
        Stg_run_queued_obj_slot_a(1);
        Stg_run_queued_obj_slot_a(2);
    }
}

extern s32 St05_area_lock_flag_rows_active, St05_area_lock_flag_rows_clear;
extern s16 St05_area_tile_swap_cell[];
void St05_spawn_uptown_kind_32_pair(void);

/* Advances the Uptown attack scene as its event flags arrive, applies the completion flags and
 * marks the controller finished. The explicit comparison tree preserves the linked dispatch. */
void Stg_step_uptown_attack(TitleCtl *ctl) {
    s32 step = ctl->state;
    if (step == 3) {
        goto s3;
    }
    if (step < 4) {
        if (step == 1) {
            goto s1;
        }
        if (step < 2) {
            if (step == 0) {
                goto s0;
            }
            return;
        }
        goto s2;
    }
    if (step == 5) {
        goto s5;
    }
    if (step < 5) {
        goto s4;
    }
    return;
s0:
    Stage_idx_swap_node(Map_cell_tile(St05_area_tile_swap_cell), 0xB0E00);
    if (Sce_flag_test(0x59) != 0) {
        ctl->state = 5;
    } else if (Sce_flag_test(9) != 0) {
        ctl->state = 3;
    } else {
        Scene_start_transition(0xE);
        Scene_apply_area_lock_rows((u8 *)&PS1_RAM_REF(s32, St05_area_lock_ids), (u8 *)&PS1_RAM_REF(s32, St05_area_lock_flag_rows_active));
        SCENE_STATE_BYTE = 1;
        St05_spawn_uptown_kind_32_pair();
        ctl->state++;
    }
    return;
s1:
    if (Sce_flag_test(0x611) != 0) {
        Scene_start_transition(0xE);
        SCENE_STATE_BYTE = 2;
        ctl->state++;
    }
    return;
s2:
    if (Sce_flag_test(0x620) != 0) {
        Sce_flag_set(0x621);
        Scene_start_transition(6);
        ctl->state++;
    }
    return;
s3:
    Scene_apply_area_lock_rows((u8 *)&PS1_RAM_REF(s32, St05_area_lock_ids), (u8 *)&PS1_RAM_REF(s32, St05_area_lock_flag_rows_active));
    ctl->state++;
    return;
s4:
    if (Sce_flag_test(0x660) != 0) {
        Sce_flag_set(0x59);
        Scene_start_transition(7);
        ctl->state++;
    }
    return;
s5:
    Stg_spawn_list_by_index(6);
    Scene_apply_area_lock_rows((u8 *)&PS1_RAM_REF(s32, St05_area_lock_ids), (u8 *)&PS1_RAM_REF(s32, St05_area_lock_flag_rows_clear));
    ctl->state = 0xFF;
}

/* Area 2 handler of the Downtown area table St05_chapter_0_area_handlers (St05_area_handler_rows[0]): on its first step (f04 = 0) spawns list 0x7
 * through Stg_spawn_list_by_index, then marks the step 0xFF (done). */
void St05_spawn_area_list_07(TitleCtl *ctl) {
    StgRec *area = (StgRec *)ctl;
    if (area->f04 == 0) {
        Stg_spawn_list_by_index(7);
        area->f04 = 0xFF;
    }
}

s32 Map_cell_tile_attr(s16 *point);
extern s16 St05_area_list_probe_point[4]; /* a map point: x, y, z and a pad halfword */

/* When f04 == 0: unless St05_test_flag_200_and_arm_object() & 0xFF, Stg_spawn_list_by_index(8) and, when Map_cell_tile_attr(St05_area_list_probe_point) == 0x100, Stg_run_queued_obj_slot_a(3). Then f04 = 0xFF. */
void St05_spawn_area_list_08_once(TitleCtl *h) {
    StgRec *obj = (StgRec *)h;
    if (obj->f04 == 0) {
        /* NEEDED (formlint): mask `& 0xFF` removed: 2 differing lines, size 124 -> 120 B. */
        if (!(St05_test_flag_200_and_arm_object() & 0xFF)) {
            Stg_spawn_list_by_index(8);
            if (Map_cell_tile_attr((s16 *)&St05_area_list_probe_point) == 0x100) {
                Stg_run_queued_obj_slot_a(3);
            }
        }
        obj->f04 = 0xFFU;
    }
}

/* Area 2 handler of the Downtown area table St05_chapter_1_area_handlers (St05_area_handler_rows[1]): on its first step (f04 = 0) spawns lists 0x7 and 0x18
 * through Stg_spawn_list_by_index, then marks the step 0xFF (done). */
void St05_spawn_area_lists_07_18(TitleCtl *ctl) {
    StgRec *area = (StgRec *)ctl;
    if (area->f04 == 0) {
        Stg_spawn_list_by_index(7);
        Stg_spawn_list_by_index(0x18);
        area->f04 = 0xFF;
    }
}

/* Slot 0 of the Downtown area step table St05_chapter_2_area_handlers: once (while f04 is 0), unless St05_test_flag_200_and_arm_object() & 0xFF,
 * spawns area list 9 (Stg_spawn_list_by_index) and, when Map_cell_tile_attr(St05_area_list_probe_point) is 0x100,
 * runs the queued object slot 7 (Stg_run_queued_obj_slot_a); then f04 = 0xFF. Copy: St05_spawn_area_list_09_once_b. */
void St05_spawn_area_list_09_once(TitleCtl *h) {
    StgRec *obj = (StgRec *)h;

    if (obj->f04 == 0) {
        /* NEEDED (formlint): mask `& 0xFF` removed: 2 differing lines, size 124 -> 120 B. */
        if (!(St05_test_flag_200_and_arm_object() & 0xFF)) {
            Stg_spawn_list_by_index(9);
            if (Map_cell_tile_attr((s16 *)&St05_area_list_probe_point) == 0x100) {
                Stg_run_queued_obj_slot_a(7);
            }
        }
        obj->f04 = 0xFF;
    }
}

/* When f04 == 0: Stg_spawn_list_by_index(0xB), f04 = 0xFF. Slot 2 of the area step table St05_chapter_2_area_handlers. */
void St05_spawn_actor_list_0B_0854_2(TitleCtl *h) {
    StgRec *obj = (StgRec *)h;
    if (obj->f04 == 0) {
        Stg_spawn_list_by_index(0xb);
        obj->f04 = 0xFF;
    }
}

/* Slot 0 of the Downtown area step table St05_chapter_3_area_handlers: once (while f04 is 0), unless St05_test_flag_200_and_arm_object() & 0xFF,
 * spawns area list 9 (Stg_spawn_list_by_index) and, when Map_cell_tile_attr(St05_area_list_probe_point) is 0x100,
 * runs the queued object slot 7 (Stg_run_queued_obj_slot_a); then f04 = 0xFF. Copy: St05_spawn_area_list_09_once. */
void St05_spawn_area_list_09_once_b(TitleCtl *h) {
    StgRec *obj = (StgRec *)h;

    if (obj->f04 == 0) {
        /* NEEDED (formlint): mask `& 0xFF` removed: 2 differing lines, size 124 -> 120 B. */
        if (!(St05_test_flag_200_and_arm_object() & 0xFF)) {
            Stg_spawn_list_by_index(9);
            if (Map_cell_tile_attr((s16 *)&St05_area_list_probe_point) == 0x100) {
                Stg_run_queued_obj_slot_a(7);
            }
        }
        obj->f04 = 0xFF;
    }
}

/* When f04 == 0: Stg_spawn_list_by_index(0xB), f04 = 0xFF. Slot 2 of the area step table St05_chapter_3_area_handlers. */
void St05_spawn_actor_list_0B_0868_2(TitleCtl *h) {
    StgRec *obj = (StgRec *)h;
    if (obj->f04 == 0) {
        Stg_spawn_list_by_index(0xb);
        obj->f04 = 0xFF;
    }
}

/* Area step table St05_chapter_3_area_handlers selects this empty list handler in slot 4. */
void St05_idle_area_entry_0868_4(TitleCtl *ctl) {}

/* Slot 0 of the Downtown area step table St05_chapter_4_area_handlers: once (while f04 is 0), unless St05_test_flag_200_and_arm_object() & 0xFF,
 * spawns area list 0xA (Stg_spawn_list_by_index) and, when Map_cell_tile_attr(St05_area_list_probe_point) is 0x100,
 * runs the queued object slot 8 (Stg_run_queued_obj_slot_a); then f04 = 0xFF. Copy: St05_spawn_area_list_0A_once_b. */
void St05_spawn_area_list_0A_once(TitleCtl *h) {
    StgRec *obj = (StgRec *)h;

    if (obj->f04 == 0) {
        /* NEEDED (formlint): mask `& 0xFF` removed: 2 differing lines, size 124 -> 120 B. */
        if (!(St05_test_flag_200_and_arm_object() & 0xFF)) {
            Stg_spawn_list_by_index(0xA);
            if (Map_cell_tile_attr((s16 *)&St05_area_list_probe_point) == 0x100) {
                Stg_run_queued_obj_slot_a(8);
            }
        }
        obj->f04 = 0xFF;
    }
}

/* When f04 == 0: Stg_spawn_list_by_index(0xC), f04 = 0xFF. Slot 2 of the area step table St05_chapter_4_area_handlers. */
void St05_spawn_actor_list_0C_087C_2(TitleCtl *h) {
    StgRec *obj = (StgRec *)h;
    if (obj->f04 == 0) {
        Stg_spawn_list_by_index(0xc);
        obj->f04 = 0xFF;
    }
}

/* Slot 0 of the Downtown area step table St05_chapter_5_area_handlers: once (while f04 is 0), unless St05_test_flag_200_and_arm_object() & 0xFF,
 * spawns area list 0xA (Stg_spawn_list_by_index) and, when Map_cell_tile_attr(St05_area_list_probe_point) is 0x100,
 * runs the queued object slot 8 (Stg_run_queued_obj_slot_a); then f04 = 0xFF. Copy: St05_spawn_area_list_0A_once. */
void St05_spawn_area_list_0A_once_b(TitleCtl *h) {
    StgRec *obj = (StgRec *)h;

    if (obj->f04 == 0) {
        /* NEEDED (formlint): mask `& 0xFF` removed: 2 differing lines, size 124 -> 120 B. */
        if (!(St05_test_flag_200_and_arm_object() & 0xFF)) {
            Stg_spawn_list_by_index(0xA);
            if (Map_cell_tile_attr((s16 *)&St05_area_list_probe_point) == 0x100) {
                Stg_run_queued_obj_slot_a(8);
            }
        }
        obj->f04 = 0xFF;
    }
}

/* Area 2 handler of the Downtown area table St05_chapter_5_area_handlers (St05_area_handler_rows[5]): on its first step (state 0) spawns lists 0xC and
 * 0x19 through Stg_spawn_list_by_index, then marks the step 0xFF (done). */
void St05_spawn_area_lists_0C_19(TitleCtl *area) {
    if (area->state == 0) {
        Stg_spawn_list_by_index(0xC);
        Stg_spawn_list_by_index(0x19);
        area->state = 0xFF;
    }
}
/* Slot 0 of the Downtown area step table St05_chapter_6_area_handlers: once (while f04 is 0), unless St05_test_flag_200_and_arm_object() & 0xFF,
 * spawns area list 0xD (Stg_spawn_list_by_index) and, when Map_cell_tile_attr(St05_area_list_probe_point) is 0x100,
 * runs the queued object slot 0 (Stg_run_queued_obj_slot_a); then f04 = 0xFF. Copy: St05_spawn_area_list_0D_once_b. */
void St05_spawn_area_list_0D_once(TitleCtl *h) {
    StgRec *obj = (StgRec *)h;
    if (obj->f04 == 0) {
        /* NEEDED (formlint): mask `& 0xFF` removed: 2 differing lines, size 124 -> 120 B. */
        if (!(St05_test_flag_200_and_arm_object() & 0xFF)) {
            Stg_spawn_list_by_index(0xD);
            if (Map_cell_tile_attr((s16 *)&St05_area_list_probe_point) == 0x100) {
                Stg_run_queued_obj_slot_a(0);
            }
        }
        obj->f04 = 0xFF;
    }
}

/* Area 2 handler of the Downtown area table St05_chapter_6_area_handlers (St05_area_handler_rows[6]): on its first step (state 0) spawns lists 0xE and
 * 0x19 through Stg_spawn_list_by_index, then marks the step 0xFF (done). */
void St05_spawn_area_lists_0E_19(TitleCtl *area) {
    if (area->state == 0) {
        Stg_spawn_list_by_index(0xE);
        Stg_spawn_list_by_index(0x19);
        area->state = 0xFF;
    }
}

/* Slot 0 of the Downtown area step table St05_chapter_7_area_handlers: once (while f04 is 0), unless St05_test_flag_200_and_arm_object() & 0xFF,
 * spawns area list 0xD (Stg_spawn_list_by_index) and, when Map_cell_tile_attr(St05_area_list_probe_point) is 0x100,
 * runs the queued object slot 0 (Stg_run_queued_obj_slot_a); then f04 = 0xFF. Copy: St05_spawn_area_list_0D_once. */
void St05_spawn_area_list_0D_once_b(TitleCtl *h) {
    StgRec *obj = (StgRec *)h;
    if (obj->f04 == 0) {
        /* NEEDED (formlint): mask `& 0xFF` removed: 2 differing lines, size 124 -> 120 B. */
        if (!(St05_test_flag_200_and_arm_object() & 0xFF)) {
            Stg_spawn_list_by_index(0xD);
            if (Map_cell_tile_attr((s16 *)&St05_area_list_probe_point) == 0x100) {
                Stg_run_queued_obj_slot_a(0);
            }
        }
        obj->f04 = 0xFF;
    }
}

/* When f04 == 0: Stg_spawn_list_by_index(0xE), f04 = 0xFF. Slot 2 of the area step table St05_chapter_7_area_handlers. */
void St05_spawn_actor_list_0E_08B8_2(TitleCtl *h) {
    StgRec *obj = (StgRec *)h;
    if (obj->f04 == 0) {
        Stg_spawn_list_by_index(0xe);
        obj->f04 = 0xFF;
    }
}

/* When f04 == 0: unless St05_test_flag_200_and_arm_object() & 0xFF, Stg_spawn_list_by_index(0xF) and, when Map_cell_tile_attr(St05_area_list_probe_point) == 0x100, Stg_run_queued_obj_slot_a(0); then, whether or not that ran, when Sce_flag_test(0x209) is set and Sce_flag_test(0x211) is not, Stg_run_queued_obj_slot_a(5) and Stg_run_queued_obj_slot_a(6). Then f04 = 0xFF. */
void St05_spawn_actor_list_0F_08CC_0(TitleCtl *h) {
    StgRec *obj = (StgRec *)h;
    if (obj->f04 == 0) {
        /* `& 0xFF` kept: without it 2 differing lines (172 -> 168 B) (formlint) */
        /* NEEDED (formlint): mask `& 0xFF` removed: 2 differing lines, size 172 -> 168 B. */
        if (!(St05_test_flag_200_and_arm_object() & 0xFF)) {
            Stg_spawn_list_by_index(0xF);
            if (Map_cell_tile_attr((s16 *)&St05_area_list_probe_point) == 0x100) {
                Stg_run_queued_obj_slot_a(0);
            }
        }
        if ((Sce_flag_test(0x209U) != 0) && (Sce_flag_test(0x211U) == 0)) {
            Stg_run_queued_obj_slot_a(5);
            Stg_run_queued_obj_slot_a(6);
        }
        obj->f04 = 0xFF;
    }
}

/* When f04 == 0: Stg_spawn_list_by_index(0x10), f04 = 0xFF. Slot 2 of the area step table St05_chapter_8_area_handlers. */
void St05_spawn_actor_list_10_08CC_2(TitleCtl *h) {
    StgRec *obj = (StgRec *)h;
    if (obj->f04 == 0) {
        Stg_spawn_list_by_index(0x10);
        obj->f04 = 0xFF;
    }
}

/* When f04 == 0: Stg_spawn_list_by_index(0x1A), f04 = 0xFF. */
void St05_spawn_actor_list_1A_08CC_4(TitleCtl *h) {
    StgRec *obj = (StgRec *)h;
    if (obj->f04 == 0) {
        Stg_spawn_list_by_index(0x1A);
        obj->f04 = 0xFF;
    }
}

/* When f04 == 0: unless St05_test_flag_200_and_arm_object() & 0xFF, Stg_spawn_list_by_index(0x11) and, when Map_cell_tile_attr(St05_area_list_probe_point) == 0x100, Stg_run_queued_obj_slot_a(0); then, whether or not that ran, when Sce_flag_test(0x209) is set and Sce_flag_test(0x211) is not, Stg_run_queued_obj_slot_a(5) and Stg_run_queued_obj_slot_a(6). Then f04 = 0xFF. */
void St05_spawn_actor_list_11_08E0_0(TitleCtl *h) {
    StgRec *obj = (StgRec *)h;
    if (obj->f04 == 0) {
        /* `& 0xFF` kept: without it 2 differing lines (172 -> 168 B) (formlint) */
        /* NEEDED (formlint): mask `& 0xFF` removed: 2 differing lines, size 172 -> 168 B. */
        if (!(St05_test_flag_200_and_arm_object() & 0xFF)) {
            Stg_spawn_list_by_index(0x11);
            if (Map_cell_tile_attr((s16 *)&St05_area_list_probe_point) == 0x100) {
                Stg_run_queued_obj_slot_a(0);
            }
        }
        if ((Sce_flag_test(0x209U) != 0) && (Sce_flag_test(0x211U) == 0)) {
            Stg_run_queued_obj_slot_a(5);
            Stg_run_queued_obj_slot_a(6);
        }
        obj->f04 = 0xFF;
    }
}

/* When f04 == 0: Stg_spawn_list_by_index(0x12), f04 = 0xFF. */
void St05_spawn_actor_list_12_08E0_2(TitleCtl *h) {
    StgRec *obj = (StgRec *)h;
    if (obj->f04 == 0) {
        Stg_spawn_list_by_index(0x12);
        obj->f04 = 0xFF;
    }
}

/* When f04 == 0: Stg_spawn_list_by_index(0x1A), f04 = 0xFF. */
void St05_spawn_actor_list_1A_08E0_4(TitleCtl *h) {
    StgRec *obj = (StgRec *)h;
    if (obj->f04 == 0) {
        Stg_spawn_list_by_index(0x1A);
        obj->f04 = 0xFF;
    }
}

/* When f04 == 0: unless St05_test_flag_200_and_arm_object() & 0xFF, Stg_spawn_list_by_index(0x13) and, when Map_cell_tile_attr(St05_area_list_probe_point) == 0x100, Stg_run_queued_obj_slot_a(0); then, whether or not that ran, when Sce_flag_test(0x209) is set and Sce_flag_test(0x211) is not, Stg_run_queued_obj_slot_a(5) and Stg_run_queued_obj_slot_a(6). Then f04 = 0xFF. */
void St05_spawn_actor_list_13_08F4_0(TitleCtl *h) {
    StgRec *obj = (StgRec *)h;
    if (obj->f04 == 0) {
        /* `& 0xFF` kept: without it 2 differing lines (172 -> 168 B) (formlint) */
        /* NEEDED (formlint): mask `& 0xFF` removed: 2 differing lines, size 172 -> 168 B. */
        if (!(St05_test_flag_200_and_arm_object() & 0xFF)) {
            Stg_spawn_list_by_index(0x13);
            if (Map_cell_tile_attr((s16 *)&St05_area_list_probe_point) == 0x100) {
                Stg_run_queued_obj_slot_a(0);
            }
        }
        if ((Sce_flag_test(0x209U) != 0) && (Sce_flag_test(0x211U) == 0)) {
            Stg_run_queued_obj_slot_a(5);
            Stg_run_queued_obj_slot_a(6);
        }
        obj->f04 = 0xFF;
    }
}

/* When f04 == 0: Stg_spawn_list_by_index(0x14), f04 = 0xFF. Slot 2 of the area step table St05_chapter_10_area_handlers. */
void St05_spawn_actor_list_14_08F4_2(TitleCtl *h) {
    StgRec *obj = (StgRec *)h;
    if (obj->f04 == 0) {
        Stg_spawn_list_by_index(0x14);
        obj->f04 = 0xFF;
    }
}

/* When f04 == 0: Stg_spawn_list_by_index(0x1B), f04 = 0xFF. */
void St05_spawn_actor_list_1B_08F4_4(TitleCtl *h) {
    StgRec *obj = (StgRec *)h;
    if (obj->f04 == 0) {
        Stg_spawn_list_by_index(0x1b);
        obj->f04 = 0xFF;
    }
}

/* Slot 0 of the area step table St05_chapter_11_area_handlers (the other four slots are Scene_idle_handler). Once (byte 4 0 -> 0xFF) it spawns
 * actor list 0x15 (Stg_spawn_list_by_index), runs the queued object slots 5 and 7 with scene flag 0x234 set, else 4 and 6
 * (Stg_run_queued_obj_slot_a), and calls Sce_flag_set(0x6F). Named in the form of its siblings (list, table, slot). */
void St05_spawn_actor_list_15_0908_0(TitleCtl *h) {
    s32 entry_index;

    if (h->state == 0) {
        Stg_spawn_list_by_index(0x15);
        if (Sce_flag_test(0x234) != 0) {
            Stg_run_queued_obj_slot_a(5);
            entry_index = 7;
        } else {
            Stg_run_queued_obj_slot_a(4);
            entry_index = 6;
        }
        Stg_run_queued_obj_slot_a(entry_index);
        Sce_flag_set(0x6FU);
        h->state = 0xFFU;
    }
}

u8 *Scene_spawn_preserving_slot(u8 *);
void Scene_start_transition(s32);
void Sce_flag_select_in_group(u32);
extern u8 St05_flag_204_spawn_record[], St05_flag_204_random_spawn_records_a[], St05_flag_204_random_spawn_records_b[], St05_flag_212_spawn_records[], St05_flag_209_spawn_records[];
extern s8 D_800C1B88;

/* The St05_area_scene_handlers[0] controller checks story flags to load records and start scenes 0x16 or 0x17.
 * It waits for the cue or exit flag in scene 0x17, then clears the scene locks.
 * Returning 0 resets the controller and sets flag 0x1FF. */
s32 Stg_step_downtown_title_scenarios(TitleCtl *title) {
    u8 *scene_record;

    switch (title->state) {
    case 0:
        if (Sce_flag_test(0x200) != 0) {
            break;
        }
        if (Sce_flag_test(0x204) != 0 && Sce_flag_test(0x206) == 0) {
            Scene_spawn_preserving_slot(St05_flag_204_spawn_record);
            Scene_spawn_preserving_slot(St05_flag_204_random_spawn_records_a + (*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 3) * 0x14);
            Scene_spawn_preserving_slot(St05_flag_204_random_spawn_records_b + ((*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 0x30) >> 4) * 0x14);
            Stg_spawn_list_by_index(0x16);
            Sce_flag_set(0x7E0);
            title->state = 0xFE;
            return 1;
        }
        if (Sce_flag_test(0x212) != 0 && Sce_flag_test(0x213) == 0) {
            scene_record = Scene_spawn_preserving_slot(St05_flag_212_spawn_records);
            *(u32 *)(scene_record + 0xB8) = PS1_A(Scene_spawn_preserving_slot(St05_flag_212_spawn_records + 0x14)); /* PS1-layout: a 4-byte PS1 address */
            Stg_spawn_list_by_index(0x17);
            Sce_flag_set(0x235);
            Sce_flag_set(0x7E0);
            title->state = 0xA;
            return 1;
        }
        if (Sce_flag_test(0x209) != 0 && Sce_flag_test(0x211) == 0) {
            Scene_spawn_preserving_slot(St05_flag_209_spawn_records);
            if (Sce_flag_test(0x20D) != 0) {
                Scene_spawn_preserving_slot(St05_flag_209_spawn_records + 0x14);
            }
            title->state = 0xFF;
            break;
        }
        if (Sce_flag_test(0x246) != 0 && Sce_flag_test(0x200) == 0 && D_800C1B62[0] < 0xB) {
            Scene_start_transition(0x58);
            return 1;
        }
        break;
    case 0xFE:
    done:
        return 1;
    case 0xA:
        if (Sce_flag_test(0x679) != 0) {
            if (D_80098A58 & 0x08000000) {
                return 1;
            }
            if ((D_80098A58 & 0xFF) == 0) {
                Sce_flag_clear(0x7E0);
                Sce_flag_clear(0x235);
                Sce_flag_set(0x24A);
                Sce_flag_set(0x213);
                Sce_flag_set(0x214);
                Sce_flag_select_in_group(0x2E4);
                Scene_add_fade_step(6);
                D_800C1B88 = 1;
                title->state = 0xFE;
                goto done; /* Matching form: the shared return of case 0xFE (a second `return 1` hoists the constant 1 into another register) */
            }
            Sce_flag_clear(0x679);
            return 1;
        }
        if (Sce_flag_test(0x213) != 0) {
            Scene_start_transition(0x52);
            title->state = 0xFE;
        }
        return 1;
    case 0xFF:
        Sce_flag_set(0x1FF);
        break;
    default:
        break;
    }
    title->state = 0;
    Sce_flag_set(0x1FF);
    return 0;
}

/* A title controller handler: back to state 0 and the scene flag 0x1FF set. */
s32 St05_reset_title_scenario_set_flag_1FF(TitleCtl *c) {
    c->state = 0;
    Sce_flag_set(0x1FF);
    return 0;
}

/* Spawns the two kind-0x32 actors when the Uptown attack starts. Each actor
 * receives its own index at +0xC. An exhausted class-0x20 pool skips that actor. */
void St05_spawn_uptown_kind_32_pair(void) {
    /* The linked loop sign-extends each increment. An s32 counter changes five lines and shrinks 124 B to 112 B. */
    s8 index = 0;
    StgRec *actor;

    do {
        actor = (StgRec *)Pool_take_class20_actor();
        if (actor != 0) {
            actor->f00 = 1;
            actor->f02 = 0x32;
            actor->f04 = 0;
            actor->f03 = 0;
            actor->f0C = index;
        }
        index++;
    } while (index < 2);
}

u8 *Pool_take_classE0_object(void);

/* Returns 1 when Sce_flag_test(0x200) is set, else 0; when set, it first sets byte 0 of the record Pool_take_classE0_object() returns to 1 and byte 2 to 0x32 (when it is not NULL). */
s32 St05_test_flag_200_and_arm_object(void) {
    StgRec *spawned_record;

    if (Sce_flag_test(0x200) != 0) {
        spawned_record = (StgRec *)Pool_take_classE0_object();
        if (spawned_record != NULL) {
            spawned_record->f00 = 1;
            spawned_record->f02 = 0x32;
        }
        return 1;
    }
    return 0;
}

extern StgPos St05_window_node_tile_position;
s32 Stage_idx_swap_node(s32 slot, s32 key);
/* Copies the StgPos St05_window_node_tile_position to a local, then Stage_idx_swap_node(Map_cell_tile(&pos), PS1_STAGE_WINDOW). */
void Stg_bind_window_node_to_tile(void) {
    StgPos tmp = St05_window_node_tile_position;

    Stage_idx_swap_node(Map_cell_tile((s16 *)&tmp), (s32)PS1_STAGE_WINDOW);
}

typedef struct { s16 a, b, c, d; } P8; /* two words copied as one unit (lwl/lwr pairs in the asm), halfword aligned */
PS1_LAYOUT(P8, 8);
extern u32 St05_roamer_frame_handlers[];
void Stg_near_actor_run(ObjHdr *hdr);
void Actor_anim_select_yaw_pose(u8 *, s32, s32);
void Shadow_queue_actor(u8 *actor, s32 flags8, s32 div64, s32 top2);

/* Per-frame wrapper of a stage object with the sub-record at +0x348 (the twin of st00's Stg_actor_frame_update): in stage 5 only Stg_near_actor_run runs. Otherwise the previous position, fixed position and
 * heading are saved to the +0x2C/+0x34/+0x5C copies, the colour halfword is set to 0x4210 and a random halfword is stored at +0x34A; the mode handler St05_roamer_frame_handlers[f08] runs, then the animation is
 * advanced (Actor_anim_tick_b), or restarted with Actor_anim_select_yaw_pose if the animation number was changed by the handler. If bit 1 of f00 is set and bit 0x20 of the sub-record flags is clear a sound/effect
 * is started (Shadow_queue_actor), and if bit 0 of f00 and bit 2 of the flags are set a shadow primitive is queued with Nearobj_append_single; the word at +0x14 of the sub-record is cleared in the end. */
void Stg_roamer_frame(ObjHdr *h) {
    StgRec *obj = (StgRec *)h; /* the slot viewed as its own record */
    u8 *sub;

    if (Game_stage == STAGE_AREA(STAGE_DOWNTOWN, 0)) {
        Stg_near_actor_run((ObjHdr *)obj);
        return;
    }
    obj->prev_anim_id = obj->anim_id;
    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    obj->f15E = 0x4210;
    STG_SET_BYTE_PAIR_HALF(obj->sub.f2, obj->sub.cnt, rand());
    PS1_FN(StgFn, St05_roamer_frame_handlers[obj->f08])(obj);
    sub = (u8 *)obj + 0x348; /* PS1-layout */
    if (obj->prev_anim_id != *(u8 *)&obj->anim_id) {
        Actor_anim_select_yaw_pose((u8 *)obj, *(u8 *)&obj->anim_id, 0);
    } else {
        Actor_anim_tick_b(obj);
    }
    if ((obj->f00 & 2) && !(*(u16 *)sub & 0x20)) {
        Shadow_queue_actor((u8 *)obj, 0x30, 0x200, 0);
    }
    if ((obj->f00 & 1) && (*(u16 *)sub & 2)) {
        *(P8 *)(sub + 0xC) = *(P8 *)((u8 *)obj + 0x14); /* PS1-layout */
        *(u16 *)(sub + 0xE) -= 0x28;
        Nearobj_append_single(sub + 0xC /* PS1-layout */, 0x28, 0, 0x8000, ((u8 *)obj)[1] /* PS1-layout */, sub + 0x14 /* PS1-layout */, *(u16 *)(sub + 8) | 0x4000000, 0x800000, 0x80); /* PS1-layout */
    }
    *(u32 *)(sub + 0x14) = 0;
}

extern u32 D_80098844;
void Table_lookup_entry_stage(u8 *, u8 *);
void Chase_init(u8 *, u8, u32);

/* Mode slot 0 (init) of the roaming actor (st05 St05_roamer_frame_handlers): sets f00 mask 0x02, its facing from f0C (not for kind f03 & 0xF0 ==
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

INCLUDE_RODATA("asm/us/ovl/st05/nonmatchings/roamers_and_spawns", St05_window_node_tile_position);

extern u32 St05_roamer_mode_handlers[];
s32 Stg_roamer_check_hit(StgRec *obj);
s32 Stg_drift_pick_weighted(StgRec *obj);

/* Mode slot 1 (per-frame step) of the roaming actor (st05 St05_roamer_frame_handlers): with group flag 0x04 runs Stg_roamer_check_hit (the pick filter),
 * then its f09 behaviour (St05_roamer_mode_handlers[f09]). When group flag 0x01 says the behaviour ended, picks the next f09 from the current one
 * (Stg_drift_pick_weighted on 1, Pool_defer_class20_free frees it on 8) and clears the phase. Keeps a linked child 0x64 above it; counts
 * sub.fA down. */
void Stg_roamer_step(StgRec *obj) {
    StgTail348 *sub = (StgTail348 *)((u8 *)obj + 0x348); /* PS1-layout */
    StgRec *child;

    if (obj->sub.flags & 4) {
        Stg_roamer_check_hit(obj);
    }
    /* NEEDED (formlint): reread `obj->f09` x2 cached in a new local of the field's own type: 34 differing lines, size 620 -> 616 B. */
    PS1_FN(StgFn, St05_roamer_mode_handlers[obj->f09])(obj);
    if (obj->sub.flags & 1) {
        switch (obj->f09) {
        case 8:
            Pool_defer_class20_free((u8 *)obj);
            break;
        case 5:
        case 6:
        case 7:
            /* NEEDED (formlint): reread `obj->f03` x3 cached in a new local of the field's own type: 35 differing lines, size 620 -> 612 B. */
            if (obj->f03 < 2 && obj->f0C == 0) {
                obj->f09 = 3;
            } else {
                obj->f09 = 2;
            }
            break;
        case 9:
        case 10:
        case 11:
            if (obj->f6E > 0) {
                obj->f66 = 0x80;
                obj->f09 = 5;
            } else {
                sub->flags &= 0xFFFB;
                obj->f09 = 8;
            }
            break;
        case 13:
        case 14:
            if (obj->f0D != 0) {
                obj->f0D--;
                break;
            }
        default:
            if (sub->flags & 0x10) {
                if (obj->f03 < 2 && obj->f0C == 0) {
                    obj->f09 = 3;
                } else {
                    obj->f09 = 2;
                }
            } else if (obj->f03 & 1) {
                obj->f09 = 0;
            } else {
                obj->f09 = 1;
                Stg_drift_pick_weighted(obj);
            }
            break;
        }
        ((StgStateHw *)obj)->state_f0B = 0;
        sub->flags &= 0xFFFE;
    }
    if (obj->f0C != 0) {
        /* NEEDED (formlint): reread `sub->u38.link` x6 cached in a new local of the field's own type: 27 differing lines, size 620 -> 576 B. */
        PS1_P(StgRec, sub->u38.link)->pos.x = obj->pos.x;
        PS1_P(StgRec, sub->u38.link)->pos.y = (u16)obj->pos.y - 0x64;
        PS1_P(StgRec, sub->u38.link)->pos.z = obj->pos.z;
        child = PS1_P(StgRec, sub->u38.link);
        child->f1C = child->pos.x << 16;
        child = PS1_P(StgRec, sub->u38.link);
        child->f20 = child->pos.y << 16;
        child = PS1_P(StgRec, sub->u38.link);
        child->f24 = child->pos.z << 16;
    }
    if (sub->fA != 0) {
        sub->fA--;
    }
}

/* Mode slot 2 (release) of the roaming actor (st05 St05_roamer_frame_handlers): with f0C set, clears f08 of the child linked at sub.u38.link, then
 * returns the record to the object pool (Pool_defer_class20_free). */
void Stg_roamer_release(StgRec *obj) {
    if (obj->f0C != 0) {
        PS1_P(u8, *(u32 *)((u8 *)obj + 0x380))[8] = 0; /* PS1-layout */
    }
    Pool_defer_class20_free((u8 *)obj);
}

void Stage_pickup_drop_first(void *, void *);
/* Roaming actor behaviour f09 8 (st05 St05_roamer_mode_handlers entry 8): the defeat. Spawns up to six kind-3 effects at the f180 points, then
 * bounces (moved by f4C/f4E, both halved at each landing, hit mask 0x1000) until the third landing, blinks (f00 mask 0x02 toggled) for
 * sub.f4 frames and sets group flag 0x01; Stg_roamer_step then frees the record. */
void Stg_roamer_defeat(StgRec *obj) {
    StgSub *sub = &obj->sub; /* the StgSub group at 0x348 */
    StgFx *fx;
    /* NEEDED (formlint): local `i`: s16 -> s32: 46 differing lines, size 700 -> 696 B. */
    s16 i; /* asm: `sll v0,v0,16; sra v0,v0,16` narrows the counter (v0/v0) that an addiu steps */
    u32 timer; /* codegen: one temporary per state, as the original has (a shared one takes another register) */
    u32 cycle;
    u32 blink_left;
    /* NEEDED (formlint): local `pos_y`: u16 -> u32: 2 differing lines. */
    /* NEEDED (formlint): local `pos_y`: u16 -> s32: 2 differing lines. */
    u16 pos_y; /* NEEDED: `pos_y` stays u16: as u32 it changes 2 differing lines */

    switch (obj->state) {
    case 0:
        obj->state = 1;
        obj->sub.f4 = 0x40;
        obj->accel_y = 0x40;
        obj->sub.f6 = 0;
        obj->f0C = 0;
        obj->anim_id = 0;
        obj->accel_x = 0x30;
        obj->sub.flags &= 0xFFFD;
        i = 0;
        do {
            fx = (StgFx *)Pool_take_small_effect();
            if (fx == NULL) {
                break;
            }
            fx->flag = 3;
            fx->kind = 0x83;
            fx->f1C = obj->f180[i].vx;
            fx->f1E = obj->f180[i].vy;
            fx->f20 = obj->f180[i].vz;
            i++;
        } while (i < 6);
        *(s8 *)((u8 *)obj + 0xFB) = -1; /* PS1-layout */
        obj->f103 = -1;
        obj->f107 = -1;
        obj->f10B = -1;
        obj->f10F = -1;
        Stage_pickup_drop_first(obj, obj->f180);
        /* fall through */
    case 1:
        timer = *(u16 *)&sub->f4 - 1;
        *(u16 *)&sub->f4 = timer;
        if ((s32)(timer << 16) <= 0) {
            obj->state = 2;
        } else {
            /* NEEDED (formlint): cast `(u16)` removed (expression): 1 differing line. */
            obj->vel_y = ((u16)obj->accel_x - (s32)timer) * 2;
        }
        /* fall through */
    case 2:
        obj->f00 |= 2;
        cycle = (*(u16 *)&sub->f6 + 1) & 3;
        *(u16 *)&sub->f6 = cycle;
        if (obj->f6E <= 0) {
            if (cycle == 0) {
                obj->f00 &= 0xFD;
            }
        }
        Actor_move_by_heading((u8 *)obj, 0, obj->vel_y * 0x10, 0);
        pos_y = obj->pos.y - 0x34;
        *(u16 *)&obj->pos.y = pos_y;
        obj->f20 = (u32)pos_y << 16;
        if (Contact_move_actor((u8 *)obj) & 0x1000) {
            obj->f0B++;
            if (obj->f0B == 3) {
                sub->f4 = 0x16;
                obj->state = 3;
            } else {
                obj->state = 1;
                obj->f00 |= 2;
                obj->accel_x = (s32)((u32)(u16)obj->accel_x << 16) >> 17;
                /* NEEDED (formlint): reread `obj->accel_y` x2 cached in a new local of the field's own type: 7
                 * differing lines. */
                obj->accel_y = (s32)((u32)(u16)obj->accel_y << 16) >> 17; /* NEEDED: `obj->accel_y` is read again at each of its 2 uses, as the original does: a local for it changes 7 differing lines */
                sub->f4 = obj->accel_y;
            }
        }
        pos_y = obj->pos.y + 0x34;
        *(u16 *)&obj->pos.y = pos_y;
        obj->f20 = (u32)pos_y << 16;
        return;
    case 3:
        obj->f00 ^= 2;
        blink_left = *(u16 *)((u8 *)obj + 0x34C) /* PS1-layout: sub.f4 */ - 1;
        *(u16 *)((u8 *)obj + 0x34C) /* PS1-layout: sub.f4 */ = blink_left;
        if ((s32)(blink_left << 16) < 0) {
            obj->sub.flags |= 1;
        }
        return;
    }
}

/* Roaming actor behaviour f09 0 (st05 St05_roamer_mode_handlers entry 0): stands still. Phase 0 sets the timer sub.f4 = 0x78 frames and animation
 * fAC 0; phase 1 counts it down and, once negative, sets group flag 0x01 so Stg_roamer_step picks the next behaviour. */
void Stg_roamer_idle(StgRec *obj) {
    StgSub *sub;
    /* NEEDED (formlint): local `countdown`: s16 -> s32: 11 differing lines, size 108 -> 100 B. */
    s16 countdown;
    u32 state;

    sub = &obj->sub; /* the StgSub group at 0x348 */
    state = obj->state;
    switch (state) {
    case 0:
        sub->f4 = 0x78;
        obj->state = 1;
        obj->anim_id = 0;
        /* fallthrough */
    case 1:
        countdown = sub->f4 - 1;
        sub->f4 = countdown;
        if (countdown < 0) {
            sub->flags |= 1;
        }
        return;
    }
}

/* Mode step of a stage-5 object with the StgSub tail at +0x348 (the twin of Stg_move_straight_timed with a 0x5A-frame timer, fAC = 1 and a turn by f66 each frame): state 0 arms the timer, state 1 counts it down and, when it runs out, sets sub flag 1. While it runs the object turns by f66, moves (Actor_move_by_heading with mode 0x30), is put on the ground (Record_height_probe) and, if it rose more than 16 units above its previous ground, is sent back to its saved position/fix in mode 0xC; a wall hit (Contact_move_actor bits 0xF00) reverses its heading. */
void Stg_move_arc_timed(StgRec *obj) {
    StgSub *sub;
    s32 hit;
    s32 y;
    /* NEEDED (formlint): local `t`: s16 -> s32: 14 differing lines, size 352 -> 348 B. */
    s16 t; /* matching: t stays an s16 (a full-width local changes 14 listing lines and shrinks the function from 352 to 348 bytes) */

    sub = &obj->sub; /* the StgSub group at 0x348 */
    switch (obj->state) {
    case 0:
        obj->state = 1;
        obj->anim_id = 1;
        sub->f4 = 0x5A;
        /* fallthrough */
    case 1:
        t = sub->f4 - 1;
        sub->f4 = t;
        if (t < 0) {
            sub->flags |= 1;
            return;
        }
        obj->f56 = (obj->f56 + obj->f66) & 0xFFF;
        Actor_move_by_heading((u8 *)obj, 0x30, 0, 0);
        hit = Contact_move_actor((u8 *)obj);
        y = Record_height_probe((u8 *)obj);
        obj->pos.y = y;
        obj->f20 = (u32)y << 16;
        if (obj->pos.y - ((StgMove *)obj)->pos2.y >= 0x11) {
            obj->f09 = 0xC;
            STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
            ((StgMove *)obj)->pos = ((StgMove *)obj)->pos2;
            ((StgMove *)obj)->fix = ((StgMove *)obj)->fix2;
            return;
        }
        if (hit & 0xF00) {
            obj->f56 = (obj->f56 + 0x800) & 0xFFF;
        }
        return;
    }
}

/* State 0: state = 1, fAC = 0xA, sub (+0x348) f4 = 0xF. State 1: decrements sub f4; below 0 sets mask 0x01 of the sub flags and returns; otherwise Actor_move_by_heading(rec, 0x80, 0, 0), Contact_move_actor, pos.y = Record_height_probe(rec);
 * when pos.y - pos2.y >= 0x11: f09 = 0xC, state and f0B = 0, pos and fix restored from pos2 and fix2; else, when the Contact_move_actor result has mask 0xF00, f56 += 0x800 (mod 0x1000). */
void Stg_move_straight_timed(StgRec *obj) {
    StgSub *sub;
    s32 hit;
    s32 y;
    /* NEEDED (formlint): local `t`: s16 -> s32: 8 differing lines, size 336 -> 332 B. */
    s16 t; /* matching: t stays an s16 (a full-width local changes eight listing lines and shrinks the function by 4 bytes) */

    sub = &obj->sub; /* the StgSub group at 0x348 */
    switch (obj->state) {
    case 0:
        obj->state = 1;
        obj->anim_id = 0xA;
        sub->f4 = 0xF;
        /* fallthrough */
    case 1:
        t = sub->f4 - 1;
        sub->f4 = t;
        if (t < 0) {
            sub->flags |= 1;
            return;
        }
        Actor_move_by_heading((u8 *)obj, 0x80, 0, 0);
        hit = Contact_move_actor((u8 *)obj);
        y = Record_height_probe((u8 *)obj);
        obj->pos.y = y;
        obj->f20 = (u32)y << 16;
        if (obj->pos.y - ((StgMove *)obj)->pos2.y >= 0x11) {
            obj->f09 = 0xC;
            STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
            ((StgMove *)obj)->pos = ((StgMove *)obj)->pos2;
            ((StgMove *)obj)->fix = ((StgMove *)obj)->fix2;
            return;
        }
        if (hit & 0xF00) {
            obj->f56 = (obj->f56 + 0x800) & 0xFFF;
        }
        return;
    }
}

s32 Bearing_in_windows_vec(VECTOR *, s32, s32, VECTOR *, s32, s32);

/* Chase step of a ground enemy: wind up (state 0), then turn toward the player and walk at it (state 1). It switches to its
 * attack action (f09 = 6 or 7 by f0C) when it faces the player within 0x10 and is close enough, to action 5 when the
 * player is within the 0x800 / 0x400 reach test, and to action 0xC (back to its old position) when the ground rises more than 0x10. */
void Stg_actor_chase_player(StgRec *obj) {
    PL_WORK *player;
    StgTail348 *tail;
    s32 wall_hit;
    /* NEEDED (formlint): local `turn_step`: s16 -> s32: 16 differing lines, size 600 -> 572 B. */
    s16 turn_step; /* NEEDED: the asm shows the halfword width (s32 gives 572 B, not 600 B) */
    s32 ground_y;

    tail = (StgTail348 *)((u8 *)obj + 0x348); /* PS1-layout: the tail of the record */
    player = (PL_WORK *)Player_work;
    switch (obj->state) {
    case 0:
        obj->state = 1;
        obj->vel_x = 8;
        obj->f66 = 0x10;
        if (obj->f0C != 0) { /* a store in each arm */
            STG_SET_HALF_PAIR(obj->f37C, obj->f37E, 0, 0x8);
            obj->anim_id = 9;
        } else {
            STG_SET_HALF_PAIR(obj->f37C, obj->f37E, 0x8000, 0);
            obj->anim_id = 2;
        }
        /* fallthrough */
    case 1:
        if (!(tail->flags & 0x10)) {
            tail->flags |= 1;
            return;
        }
        if (Bearing_in_windows_vec((VECTOR *)&player->fix, player->rot.y, 0x800, (VECTOR *)((u8 *)obj + 0x1C /* PS1-layout */), obj->f56, 0x400) != 0) {
            obj->f66 = 0x80;
            obj->f09 = 5;
            STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
            obj->anim_id = obj->prev_anim_id;
            return;
        }
        turn_step = Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)&player->pos, obj->f56, obj->f66);
        if ((turn_step < 0 ? -turn_step : turn_step) < 0x10 && (u32)obj->f80 < tail->f34) {
            if (obj->f0C == 0) {
                obj->f09 = 7;
            } else {
                obj->f09 = 6;
            }
            STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
            obj->anim_id = obj->prev_anim_id;
            return;
        }
        obj->f56 = (obj->f56 + turn_step) & 0xFFF;
        Actor_move_by_heading((u8 *)obj, obj->vel_x * 0x10, 0, 0);
        wall_hit = Contact_move_actor((u8 *)obj);
        ground_y = Record_height_probe((u8 *)obj);
        obj->pos.y = ground_y;
        obj->f20 = (u32)ground_y << 16;
        if (obj->pos.y - ((StgMove *)obj)->pos2.y >= 0x11) {
            obj->f09 = 0xC;
            STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
            ((StgMove *)obj)->pos = ((StgMove *)obj)->pos2;
            ((StgMove *)obj)->fix = ((StgMove *)obj)->fix2;
            return;
        }
        if (wall_hit & 0xF00) {
            obj->f56 = (obj->f56 + 0x800) & 0xFFF;
        }
        return;
    }
}

/* Roaming actor behaviour f09 3 (st05 St05_roamer_mode_handlers entry 3): walks toward the player (speed f44 0xC, turn f66 0x18). Near and facing
 * them it starts f09 7 (Stg_roamer_leap_attack) or, with a child (f0C), f09 6 (Stg_roamer_launch_child); a drop of 0x11 or more ahead
 * gives f09 0xC (Stg_roamer_jump_off_ledge), a wall (hit mask 0x0F00) turns it round, and 1 frame in 512 at random gives f09 0xA
 * (Stg_roamer_hop_forward). */
void Stg_roamer_approach_player(StgRec *obj) {
    PL_WORK *pl;
    StgTail348 *sub;
    s32 hit;
    s32 turn; /* s32 holding the s16 result: an s16 local costs a move in the abs */
    s32 ground_y;

    sub = (StgTail348 *)((u8 *)obj + 0x348); /* PS1-layout: the tail of the record */
    pl = (PL_WORK *)Player_work;
    switch (obj->state) {
    case 0:
        obj->state = 1;
        obj->vel_x = 0xC;
        obj->f66 = 0x18;
        obj->anim_id = 9;
        if (obj->f0C != 0) { /* a store in each arm: a ?: or a shared temporary hoists the constant into another register */
            STG_SET_HALF_PAIR(obj->f37C, obj->f37E, 0, 0x8);
        } else {
            STG_SET_HALF_PAIR(obj->f37C, obj->f37E, 0x8000, 0);
        }
        /* fallthrough */
    case 1:
        if (!(sub->flags & 0x10)) {
            sub->flags |= 1;
            return;
        }
        /* NEEDED (formlint): cast `(s16)` removed: 7 differing lines, size 556 -> 548 B. */
        turn = (s16)Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, obj->f66);
        if (turn < 0) {
            turn = -turn;
        }
        /* NEEDED (formlint): cast `(s16)` removed (expression): 8 differing lines, size 556 -> 548 B. */
        if ((s16)turn < 0x10 && (u32)obj->f80 < sub->f34) {
            if (obj->f0C == 0) { /* a store in each arm: a shared temporary takes v1 and moves the fAD load above the store */
                obj->f09 = 7;
            } else {
                obj->f09 = 6;
            }
            obj->anim_id = obj->prev_anim_id;
            STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
            return;
        }
        obj->f56 = (obj->f56 + Bearing_step_yaw((SVECTOR *)&pl->pos, (SVECTOR *)&obj->pos, obj->f56, obj->f66)) & 0xFFF;
        Actor_move_by_heading((u8 *)obj, obj->vel_x * 0x10, 0, 0);
        hit = Contact_move_actor((u8 *)obj);
        ground_y = Record_height_probe((u8 *)obj);
        obj->pos.y = ground_y;
        obj->f20 = (u32)ground_y << 16;
        if (obj->pos.y - ((StgMove *)obj)->pos2.y >= 0x11) {
            obj->f09 = 0xC;
            STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
            ((StgMove *)obj)->pos = ((StgMove *)obj)->pos2;
            ((StgMove *)obj)->fix = ((StgMove *)obj)->fix2;
            return;
        }
        if (hit & 0xF00) {
            obj->f56 = (obj->f56 + 0x800) & 0xFFF;
            return;
        }
        if (!(*(u16 *)&sub->f2 & 0x1FF)) {
            obj->f09 = 0xA;
            STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        }
        return;
    }
}

/* Roaming actor behaviour f09 4 (st05 St05_roamer_mode_handlers entry 4): turns on the spot. Phase 0 sets animation fAC 1 and clears f350; phase
 * 1 adds the turn speed f66 to the heading f56 (12 bits) each frame until the timer sub.f4 goes negative, then sets group flag
 * 0x01 (behaviour done). */
void Stg_roamer_spin(StgRec *obj) {
    StgSub *sub;
    /* NEEDED (formlint): local `cnt`: u16 -> u32: 1 differing line. */
    /* NEEDED (formlint): local `cnt`: u16 -> s32: 1 differing line. */
    u16 cnt;

    sub = &obj->sub;
    switch (obj->state) {
    case 0:
        obj->state = 1;
        obj->anim_id = 1;
        obj->f350 = 0;
        /* fallthrough */
    case 1:
        cnt = sub->f4 - 1;
        sub->f4 = cnt;
        /* NEEDED (formlint): cast `(s16)` removed (expression): 15 differing lines, size 132 -> 100 B. */
        if ((s16)cnt < 0) {
            sub->flags |= 1;
            return;
        }
        obj->f56 = ((u16)obj->f56 + (u16)obj->f66) & 0xFFF;
        return;
    }
}

/* Steps f56 from the player/object positions in states 0 and 1; state 0 also
 * sets animation 1 and clears record f350. A zero low-halfword step sets sub
 * flag mask 0x01. */
void Stg_turn_relative_to_player(StgRec *record) {
    StgSub *sub = &record->sub; /* D7 R2 (2026-11-11): a real member of its own type, set here and used once (flags) after Bearing_step_yaw; the asm forms this address at the top (addiu s1, s0, 0x348) */
    s32 turn_step;

    switch (record->state) {
    case 0:
        record->anim_id = 1;
        record->state = 1;
        record->f350 = 0;
        /* fallthrough */
    case 1:
        break;
    default:
        return;
    }
    if (record->f03 < 2 && record->f0C == 0) {
        turn_step = Bearing_step_yaw((SVECTOR *)&((PL_WORK *)Player_work)->pos, (SVECTOR *)&record->pos, record->f56, record->f66);
    } else {
        turn_step = Bearing_step_yaw((SVECTOR *)&record->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, record->f56, record->f66);
    }
    if ((s16)turn_step == 0) { /* the asm tests the low halfword (sll 16; bnez). */
        sub->flags |= 1;
        return;
    }
    record->f56 = (record->f56 + turn_step) & 0xFFF;
}

/* Roaming actor behaviour f09 6 (st05 St05_roamer_mode_handlers entry 6): lets go of the child it carries. Phase 0: animation fAC 0x30 for 0xF
 * frames. Then the child at sub.u38.link gets f08 0, the parent's heading f56 as its f64 and the speeds +0x9C = 0x20, +0xA0 =
 * 0x10; the parent clears f0C (no child any more), waits 8 frames and sets group flag 0x01. */
void Stg_roamer_launch_child(StgRec *record) {
    StgTail348 *sub = (StgTail348 *)((u8 *)record + 0x348); /* PS1-layout */
    StgRec *obj;

    switch (record->state) {
    case 0:
        sub->timer = 0xF;
        record->anim_id = 0x30;
        record->state = 1;
        record->f350 = 0;
    case 1:
        sub->timer = sub->timer - 1;
        if ((s16) sub->timer >= 0) {
            break;
        }
        /* NEEDED (formlint): reread `sub->u38.link` x4 cached in a new local of the field's own type: 32 differing
         * lines, size 240 -> 224 B. */
        PS1_P(StgRec, sub->u38.link)->f08 = 0;
        PS1_P(StgRec, sub->u38.link)->f64 = record->f56;
        obj = PS1_P(StgRec, sub->u38.link);
        obj->f9C = 0x20;
        obj = PS1_P(StgRec, sub->u38.link);
        obj->fA0 = 0x10;
        record->f0C = 0;
        sub->timer = 8;
        record->state = 2;
    case 2:
        sub->timer = sub->timer - 1;
        if ((s16) sub->timer < 0) {
            sub->flags |= 1;
        }
        break;
    }
}

/* Roaming actor behaviour f09 7 (st05 St05_roamer_mode_handlers entry 7): the leap attack. A crouch (animation 0x15, 15 frames), then a leap forward
 * (speed f44 0xF, the vertical speed f46 = 8 - timer) carrying the attack value sub.f8 (byte 0xA of the kind record D_80098844[f02]);
 * the landing (hit mask 0x1000) clears it and, after the recovery (animation 0x23), sets group flag 0x01. */
void Stg_roamer_leap_attack(StgRec *obj) {
    StgTail348 *sub = (StgTail348 *)((u8 *)obj + 0x348); /* PS1-layout */
    s32 rise;
    s32 hit;
    s32 ground;

    if (((StgTail348 *)((u8 *)obj + 0x348))->hit_flags /* PS1-layout: the hit word StgTail348.hit_flags (StgRec 0x35C) */ & 0x02000000) {
        obj->f350 = 0;
    }
    switch (obj->state) {
    case 0:
        sub->timer = 0xF;
        obj->anim_id = 0x15;
        obj->state = 1;
        /* fallthrough */
    case 1:
        sub->timer = sub->timer - 1;
        if (sub->timer >= 0) {
            return;
        }
        obj->state = 2;
        obj->anim_id = 0x18;
        obj->vel_x = 0xF;
        sub->timer = 0xF;
        sub->f8 = PS1_P(u8, PS1_P(u32, D_80098844)[obj->f02])[0xA]; /* byte +0xA of the kind descriptor, as bytes 8 and 9 elsewhere */
        /* fallthrough */
    case 2:
        sub->timer = sub->timer - 1;
        if (sub->hit_flags & 0x02000000) {
            obj->vel_x = 0;
        }
        /* NEEDED (formlint): cast `(u16)` removed (expression): 1 differing line. */
        rise = 8 - (u16)sub->timer;
        obj->vel_y = rise * 4;
        Actor_move_by_heading((u8 *)obj, obj->vel_x * 0x10, (s32)((u32)rise << 18) >> 12, 0);
        hit = Contact_move_actor((u8 *)obj);
        if (hit == 0) {
            return;
        }
        if (hit & 0xF00) {
            obj->vel_x = 0;
        }
        if (hit & 0x1000) {
            sub->timer = 0xF;
            ((StgSubTail *)sub)->countdown = 0;
            obj->anim_id = 0x17;
            obj->state = 3;
        }
        return;
    case 3:
        sub->timer = sub->timer - 1;
        if (sub->timer < 0) {
            obj->state = 4;
            sub->timer = 0x12;
            obj->anim_id = 0x23;
        } else if (obj->vel_x != 0) {
            obj->vel_x = obj->vel_x - 1;
        }
        Actor_move_by_heading((u8 *)obj, obj->vel_x * 0x10, 0, 0);
        Contact_move_actor((u8 *)obj);
        ground = Record_height_probe((u8 *)obj);
        obj->pos.y = ground;
        obj->f20 = (u32)ground << 16;
        if (obj->pos.y - ((StgMove *)obj)->pos2.y < 0x11) {
            return;
        }
        obj->pos = ((StgMove *)obj)->pos2;
        ((StgMove *)obj)->fix = ((StgMove *)obj)->fix2;
        return;
    case 4:
        sub->timer = sub->timer - 1;
        if (sub->timer < 0) {
            sub->flags |= 1;
        }
        return;
    }
}

/* Roaming actor behaviour f09 9 (st05 St05_roamer_mode_handlers entry 9), which Stg_roamer_check_hit picks for a hit below the knock-back threshold:
 * the flinch. Animation 0x20 for 10 frames, then 8 for 10 more (f110 7, then 6), then group flags 0x01 and 0x08. */
void Stg_roamer_flinch(StgRec *obj) {
    StgSub *sub;
    /* NEEDED (formlint): local `initial_countdown`: s16 -> s32: 6 differing lines, size 208 -> 204 B. */
    s16 initial_countdown;
    /* NEEDED (formlint): local `final_countdown`: s16 -> s32: 6 differing lines, size 208 -> 200 B. */
    s16 final_countdown;

    sub = &obj->sub; /* the StgSub group at 0x348 */
    switch (obj->state) {
    case 0:
        sub->f4 = 0xA;
        obj->state = 1;
        obj->anim_id = 0x20;
        obj->f350 = 0;
        obj->f110 = 7;
        sub->flags &= 0xFFF7;
        /* fallthrough */
    case 1:
        initial_countdown = sub->f4 - 1;
        sub->f4 = initial_countdown;
        if (initial_countdown < 0) {
            sub->f4 = 0xA;
            obj->anim_id = 8;
            obj->f110 = 6;
        }
        /* fallthrough */
    case 2:
        final_countdown = sub->f4 - 1;
        sub->f4 = final_countdown;
        if (final_countdown < 0) {
            sub->flags |= 9;
        }
        return;
    }
}

/* Roaming actor behaviour f09 0xA (st05 St05_roamer_mode_handlers entry 10): a hop forward along the heading (speed f44 0xD, vertical speed f46 from
 * -0x18) after a 4-frame hold, ending at the landing (hit mask 0x1000; animation 0x23) with group flags 0x01 and 0x08.
 * Stg_roamer_check_hit picks it, turned away from the hit, as the knock-back from behind; Stg_roamer_approach_player picks it at
 * random. */
void Stg_roamer_hop_forward(StgRec *obj) {
    StgTail348 *sub = (StgTail348 *)((u8 *)obj + 0x348); /* PS1-layout */
    s32 hit;
    s32 velocity_step;
    s32 countdown;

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
            countdown = (u16)sub->timer - 1;
            velocity_step = 4 - countdown;
            sub->timer = countdown;
            obj->vel_y = velocity_step * 8;
            Actor_move_by_heading((u8 *)obj, obj->vel_x * 0x10, (s32)((u32)velocity_step << 0x13) >> 0xC, 0);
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

/* Roaming actor behaviour f09 0xB (st05 St05_roamer_mode_handlers entry 11): a hop backward (speed f44 -0xB, vertical speed f46 from -0x18),
 * releasing a carried child (f0C) first, ending at the landing (hit mask 0x1000; animations 0x25 to 0x28) with group flags 0x01 and
 * 0x08. Stg_roamer_check_hit picks it, facing the hit, as the knock-back from the front. */
void Stg_roamer_hop_back(StgRec *obj) {
    StgTail348 *sub = (StgTail348 *)((u8 *)obj + 0x348); /* PS1-layout */
    /* NEEDED (formlint): local `timer`: u16 -> u32: 1 differing line. */
    /* NEEDED (formlint): local `timer`: u16 -> s32: 1 differing line. */
    u16 timer; /* narrow: case 1 stores the counter and tests the halfword of the register (sll/sra), where an s32 stores from another register */
    s32 air_timer;
    s32 rise;
    s32 hit;

    switch (obj->state) {
    case 0:
        sub->timer = 4;
        sub->f6 = 0;
        ((StgSubTail *)sub)->countdown = 0;
        sub->flags &= 0xFFF7;
        obj->state = 1;
        obj->anim_id = 0x25;
        obj->vel_x = -0xB;
        obj->vel_y = -0x18;
        obj->f110 = 7;
        /* NEEDED (formlint): reread `obj->f56` x2 cached in a new local of the field's own type: 15 differing
         * lines, size 664 -> 660 B. */
        obj->f56 = (u16)obj->f56 & 0xFFF;
        if (obj->f0C != 0) {
            /* the linked object's address is read again at each store, as the original does (a local would be loaded once) */
            /* NEEDED (formlint): reread `s->u38.link` x4 cached in a new local of the field's own type: 19
             * differing lines, size 664 -> 652 B. */
            PS1_P(StgRec, sub->u38.link)->f08 = 0;
            PS1_P(StgRec, sub->u38.link)->f64 = ((u16)obj->f56 + 0x800) & 0xFFF;
            PS1_P(StgRec, sub->u38.link)->f9C = 0x20;
            PS1_P(StgRec, sub->u38.link)->fA0 = 0x10;
            obj->f0C = 0;
        }
        /* fallthrough */
    case 1:
        timer = sub->timer - 1;
        sub->timer = timer;
        /* NEEDED (formlint): cast `(s16)` removed (expression): 12 differing lines, size 664 -> 636 B. */
        if ((s16)timer >= 0) {
            /* NEEDED (formlint): cast `(s16)` removed (expression): 10 differing lines, size 664 -> 668 B. */
            if ((s16)timer < 2) {
                Actor_move_by_heading((u8 *)obj, obj->vel_x, obj->vel_y, 0);
                Contact_move_actor((u8 *)obj);
            }
            break;
        }
        sub->timer = 0xB;
        obj->state = 2;
        obj->anim_id = 0x26;
        /* fallthrough */
    case 2:
        /* NEEDED (formlint): cast `(u16)` removed (expression): 1 differing line. */
        air_timer = (u16)sub->timer - 1;
        rise = 8 - air_timer;
        sub->timer = air_timer;
        obj->vel_y = rise * 8;
        Actor_move_by_heading((u8 *)obj, obj->vel_x * 0x10, (s32)((u32)rise << 19) >> 12, 0);
        hit = Contact_move_actor((u8 *)obj);
        if (hit == 0) {
            break;
        }
        if (hit & 0xF00) {
            obj->vel_x = 0;
        }
        if ((hit & 0x1000) && sub->timer <= 0) {
            sub->timer = 0x26;
            obj->state = 3;
            obj->anim_id = 0x27;
        }
        break;
    case 3:
        sub->timer = sub->timer - 1;
        if (sub->timer >= 0) {
            break;
        }
        sub->timer = 0x11;
        obj->state = 4;
        obj->anim_id = 0x28;
        /* fallthrough */
    case 4:
        sub->timer = sub->timer - 1;
        if (sub->timer >= 0) {
            break;
        }
        sub->flags |= 1;
        obj->f110 = 6;
        sub->flags |= 8;
        break;
    }
    obj->f00 |= 2;
    /* NEEDED (formlint): reread `s->f6` x2 cached in a new local of the field's own type: 4 differing lines. */
    sub->f6 = (sub->f6 + 1) & 3;
    if (obj->f6E <= 0) {
        if (sub->f6 == 0) {
            obj->f00 &= 0xFD;
        }
    }
}

/* Roaming actor behaviour f09 0xC (st05 St05_roamer_mode_handlers entry 12), which Stg_roamer_approach_player picks at a drop ahead: jumps forward
 * off the ledge (offset (8, -14), slid in over 14 frames) and moves until it lands (hit mask 0x1000; 0x0F00 stops the forward part),
 * releasing a carried child, then sets group flag 0x01. */
void Stg_roamer_jump_off_ledge(StgRec *obj) {
    StgTail348 *sub = (StgTail348 *)((u8 *)obj + 0x348); /* PS1-layout */
    s32 hit;

    switch (obj->state) {
    case 0:
        sub->timer = 5;
        ((StgSubTail *)sub)->countdown = 0;
        obj->state = 1;
        obj->anim_id = 0x10;
        obj->vel_x = 8;
        obj->vel_y = -0xE;
        /* fallthrough */
    case 1:
        sub->timer = sub->timer - 1;
        if (sub->timer >= 0) {
            return;
        }
        sub->timer = 0xE;
        obj->state = 2;
        obj->anim_id = 0x11;
        /* fallthrough */
    case 2: {
        /* NEEDED (formlint): cast `(u16)` removed (expression): 1 differing line. */
        s32 timer = (u16)sub->timer - 1;
        sub->timer = timer;
        /* NEEDED (formlint): cast `(s16)` removed (expression): 8 differing lines, size 608 -> 604 B. */
        if ((s16)timer < 0) {
            obj->state = 3;
            obj->vel_x = 0;
        } else {
            obj->vel_y = (7 - timer) * 2;
        }
    }
        /* fallthrough */
    case 3:
        if (obj->state == 3) {
            /* NEEDED (formlint): cast `(u16)` removed (expression): 1 differing line. */
            s32 timer = (u16)sub->timer - 1;
            sub->timer = timer;
            obj->vel_y = (7 - timer) * 2;
        }
        Actor_move_by_heading((u8 *)obj, obj->vel_x * 0x10, obj->vel_y * 0x10, 0);
        hit = Contact_move_actor((u8 *)obj);
        if (hit == 0) {
            return;
        }
        if (hit & 0xF00) {
            obj->vel_x = 0;
        }
        if (!(hit & 0x1000)) {
            return;
        }
        if (!(*(u16 *)&sub->f2 & 0xF)) {
            sub->timer = 0xE;
            obj->state = 4;
            obj->anim_id += 3;
            if (obj->f0C != 0) {
                StgRec *link;
                /* s->u38.link is read again for each store, as the original does: one pointer for all four stores changes 17 listing lines and the size */
                /* NEEDED (formlint): reread `s->u38.link` x4 cached in a new local of the field's own type: 17
                 * differing lines, size 608 -> 596 B. */
                PS1_P(StgRec, sub->u38.link)->f08 = 0;
                link = PS1_P(StgRec, sub->u38.link);
                link->f64 = (obj->f56 + 0x800) & 0xFFF;
                link = PS1_P(StgRec, sub->u38.link);
                link->f9C = 0x20;
                link = PS1_P(StgRec, sub->u38.link);
                link->fA0 = 0x10;
                obj->f0C = 0;
            }
            obj->f110 = 7;
            return;
        }
        sub->timer = 7;
        obj->state = 5;
        obj->anim_id += 2;
        return;
    case 4:
        sub->timer = sub->timer - 1;
        if (sub->timer >= 0) {
            return;
        }
        obj->f110 = 6;
        sub->timer = 0x26;
        obj->state = 5;
        obj->anim_id = 0x28;
        /* fallthrough */
    case 5:
        sub->timer = sub->timer - 1;
        if (sub->timer < 0) {
            sub->flags |= 1;
        }
        break;
    }
}

/* Roaming actor behaviour f09 0xD (st05 St05_roamer_mode_handlers entry 13): rests on the spot through three timed animations (0xC for 14 frames, 0xD
 * for 8 to 39 at random, 0xE for 7), then sets group flag 0x01; group flag 0x10 cuts it short with f0D = 0. Stg_roamer_step repeats it
 * f0D times. */
void Stg_roamer_rest(StgRec *obj) {
    StgTail348 *sub = (StgTail348 *)((u8 *)obj + 0x348); /* PS1-layout */

    switch (obj->state) {
    case 0:
        sub->timer = 0xE;
        obj->state = 1;
        obj->f350 = 0;
        obj->anim_id = 0xC;
        /* fallthrough */
    case 1:
        if (--sub->timer < 0) {
            sub->timer = (STG_GET_BYTE_PAIR_HALF(sub->f2, sub->cnt) & 0x1F) + 8; /* the halfword over sub.f2 and sub.cnt */
            obj->state = 2;
            obj->anim_id = 0xD;
        case 2:
            if (--sub->timer < 0) {
                sub->timer = 7;
                obj->state = 3;
                obj->anim_id = 0xE;
            case 3:
                if (--sub->timer < 0) {
                    sub->flags |= 1;
                }
            }
        }
        break;
    }
    if (sub->flags & 0x10) {
        obj->f0D = 0;
        sub->flags |= 1;
    }
}

/* Roamer state 15 (St05_roamer_mode_handlers slot 15): clears mask 0x02 of f00 and does nothing else; the state byte is left as it is. */
void Stg_roamer_clear_flag_02(StgRec *obj) {
    obj->f00 &= 0xFD;
}

/* Roaming actor behaviour f09 0x10 (st05 St05_roamer_mode_handlers entry 16), driven from outside through its phase: phase 1 shows it (f00 mask 0x02)
 * and rises 4 a frame for 8 frames (animation 0x11), stopping in phase 3; phase 4 drops it 8 a frame for 8 frames and hides it again
 * in phase 6. Phases 0 and 3 wait. */
void Stg_roamer_rise_and_drop(StgRec *obj) {
    StgTail348 *sub = (StgTail348 *)((u8 *)obj + 0x348); /* PS1-layout */

    switch (obj->state) {
    case 0:
    case 3:
        break;
    case 1:
        obj->state = 2;
        obj->anim_id = 0x11;
        obj->f00 |= 2;
        sub->timer = 8;
        sub->f8 = 0;
        obj->f10B = -1;
        obj->f10F = -1;
    case 2:
        sub->timer--;
        if (sub->timer < 0) {
            obj->state = 3;
            obj->anim_id = 0xA;
        } else {
            obj->pos.y -= 4;
        }
        break;
    case 4:
        obj->state = 5;
        obj->anim_id = 0x11;
        sub->timer = 8;
    case 5:
        sub->timer--;
        if (sub->timer < 0) {
            obj->state = 6;
            obj->f00 &= 0xFD;
        } else {
            obj->pos.y += 8;
        }
        break;
    }
}

/* Roaming actor behaviour f09 0x11 (st05 St05_roamer_mode_handlers entry 17): takes a child from the pool (Pool_take_class60_actor; none: f09 0xF) and lifts
 * it, rising 4 a frame for 15 frames while turning toward the player with the child 0x64 above, then throws it along the heading
 * (child f08 0, f9C 0x18, fA0 8) and drops back 8 a frame; ends in f09 0xF with f0D = 1. */
void Stg_roamer_throw_child(StgRec *obj) {
    StgTail348 *sub = (StgTail348 *)((u8 *)obj + 0x348); /* PS1-layout */
    s32 countdown;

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
        countdown = (u16)sub->timer - 1;
        sub->timer = countdown;
        if ((s16)countdown >= 0) {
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
        countdown = (u16)sub->timer - 1;
        sub->timer = countdown;
        if ((s16)countdown < 0) {
            obj->state = 3;
            obj->anim_id = 0x11;
            sub->timer = 8;
            /* fall through */
    case 3:
            countdown = (u16)sub->timer - 1;
            sub->timer = countdown;
            if ((s16)countdown < 0) {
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

void Math_aim_at_target(u8 *, u8 *, s32, s32);
extern u32 St05_paired_throw_object;
extern u32 St05_paired_companions[];

/* Roaming actor behaviour f09 0x12 (st05 St05_roamer_mode_handlers entry 18): as Stg_roamer_throw_child with the companion record St05_paired_throw_object in place
 * of a pool child. It lifts it 0x50 above while turning toward the record St05_paired_companions[f0E], aims it there (Math_aim_at_target, speed 0x18)
 * and drops back; ends in f09 0xF with f0D = 1. */
void Stg_roamer_throw_companion(StgRec *record) {
    StgRec *obj;
    StgSub *sub;
    StgRec *tgt;

    obj = PS1_P(StgRec, St05_paired_throw_object);
    sub = &record->sub;
    switch (record->state) {
    case 0:
        record->state = 1;
        record->anim_id = 0x30;
        record->f10B = -1;
        record->f10F = -1;
        sub->f4 = 0xF;
        record->f0D = 0;
        record->f350 = 0;
        record->f00 |= 2;
        obj->f09 = 5;
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        /* fallthrough */
    case 1:
        sub->f4--;
        if (sub->f4 >= 0) {
            /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
            record->f56 = (record->f56 + Bearing_step_yaw((SVECTOR *)&record->pos, (SVECTOR *)&PS1_P(StgRec, St05_paired_companions[(s8)record->f0E])->pos, record->f56, 0x40)) & 0xFFF;
            record->pos.y -= 4;
            record->f20 = (u32)(s32)record->pos.y << 0x10;
            obj->pos.x = record->pos.x;
            obj->pos.y = record->pos.y - 0x50;
            obj->pos.z = record->pos.z;
            obj->f1C = (u32)(s32)obj->pos.x << 0x10;
            obj->f20 = (u32)(s32)obj->pos.y << 0x10;
            obj->f24 = (u32)(s32)obj->pos.z << 0x10;
            obj->f56 = record->f56;
            return;
        }
        record->state = 2;
        record->f0C = 0;
        sub->f4 = 8;
        obj->f09 = 2;
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        /* the table entry is looked up again for each use (a kept pointer takes another register) */
        /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
        tgt = PS1_P(StgRec, St05_paired_companions[(s8)record->f0E]);
        ((StgProbeRec *)tgt)->probe = tgt->f180[0]; /* the probe copy at 0xC4, as the st0a/st0c shooters make it */
        /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
        *(u16 *)((u8 *)PS1_P(StgRec, St05_paired_companions[(s8)record->f0E]) + 0xC6) -= 0x140; /* PS1-layout */
        /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
        Math_aim_at_target((u8 *)obj, (u8 *)PS1_P(StgRec, St05_paired_companions[(s8)record->f0E]), 0x18, 0);
        /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
        PS1_P(StgRec, St05_paired_companions[PS1_P(StgRec, St05_paired_companions[(s8)record->f0E])->f0D])->f0F &= 0xBF;
        /* fallthrough */
    case 2:
        sub->f4--;
        if (sub->f4 >= 0) {
            return;
        }
        record->state = 3;
        record->anim_id = 0x11;
        sub->f4 = 8;
        /* fallthrough */
    case 3:
        sub->f4--;
        if (sub->f4 < 0) {
            record->f09 = 0xF;
            STG_SET_BYTE_PAIR(record->state, record->f0B, 0, 0);
            record->f0D = 1;
            record->f00 &= 0xFD;
            return;
        }
        record->pos.y += 8;
        record->f20 = (u32)(s32)record->pos.y << 0x10;
        break;
    }
}

extern u8 St05_drift_weights[8];
extern u8 St05_drift_weights_odd[8];

/* Picks the next drift step of the object from the low nibble of its random halfword at +0x34A: the nibble is weighed against
 * the running sum of a 6-entry weight table (St05_drift_weights_odd for an odd f03, St05_drift_weights otherwise), and the band it falls in sets the
 * yaw step f66 (0, +6, -6; +0x10 / -0x10 with mode 4 and a 0x40 countdown); past the table the mode is cleared. Returns 1. */
s32 Stg_drift_pick_weighted(StgRec *obj) {
    StgTail348 *sub = (StgTail348 *)((u8 *)obj + 0x348); /* PS1-layout */
    u8 *tab;
    /* NEEDED (formlint): local `acc`: s16 -> s32: 20 differing lines, size 256 -> 244 B. */
    s16 acc; /* a halfword sum: the original sign-extends it before each compare (widening it changes 20 lines and shrinks the function from 256 to 244 bytes) */
    /* NEEDED (formlint): local `i`: s16 -> s32: 26 differing lines, size 256 -> 240 B. */
    s16 i;   /* a halfword index: the original sign-extends it for the loop test and the switch (widening it changes 26 lines and shrinks the function from 256 to 240 bytes) */
    s32 r;

    tab = St05_drift_weights;
    if (obj->f03 & 1) {
        tab = St05_drift_weights_odd;
    }
    r = STG_GET_BYTE_PAIR_HALF(obj->sub.f2, obj->sub.cnt) & 0xF; /* the halfword over sub.f2 and sub.cnt */
    acc = 0;
    for (i = 0; i < 6; i++) {
        acc += *tab;
        if (r < acc) {
            break;
        }
        tab++;
    }
    switch (i) {
    case 0:
        obj->f66 = 0;
        break;
    case 1:
        obj->f66 = 6;
        break;
    case 2:
        obj->f66 = -6;
        break;
    case 3:
        obj->f09 = 4;
        obj->f66 = 0x10;
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        sub->timer = 0x40;
        break;
    case 4:
        obj->f09 = 4;
        obj->f66 = -0x10;
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        sub->timer = 0x40;
        break;
    default:
        obj->f09 = 0;
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        break;
    }
    return 1;
}

extern SVECTOR St05_roamer_hit_bearing_origin;
/* Hit check of the roaming actor, run by Stg_roamer_step while group flag 0x04 is set; returns 1. On damage this frame (the low 24
 * bits of the +0x35C word, a kind in mask 0x38000000) with group flag 0x08 set it adds it to f352: a strong hit (0x20000000), f352
 * reaching the knock-back threshold (byte 9 of D_80098844[f02]) or being off the ground gives f09 0xA (Stg_roamer_hop_forward) or 0xB
 * (Stg_roamer_hop_back) by the side of the hit, else the flinch f09 9. Hit points at 0 or less clear flag 0x04 and set 0x08. */
s32 Stg_roamer_check_hit(StgRec *obj) {
    SVECTOR reference_pos = St05_roamer_hit_bearing_origin;
    u32 flags = ((StgTail348 *)((u8 *)obj + 0x348))->hit_flags; /* PS1-layout: the hit word StgTail348.hit_flags (StgRec 0x35C) */
    u32 step = flags & 0x00FFFFFF; /* the low 24 bits of the word: a step count, not an OT link */
    u8 *tail = (u8 *)obj + 0x348; /* PS1-layout: the tail group, which the compiler reaches through a register */
    u32 knock;
    s32 bearing;
    /* NEEDED (formlint): local `bearing16`: s16 -> s32: 8 differing lines, size 524 -> 512 B. */
    s16 bearing16; /* narrow copy of the bearing, kept for the match (a separate register) */

    if (step != 0) {
        if (flags & 0x38000000) {
            if (obj->f6E <= 0) {
                /* NEEDED (formlint): reread `obj->sub.flags` x2 cached in a new local of the field's own type: 17
                 * differing lines, size 524 -> 508 B. */
                obj->sub.flags = (obj->sub.flags & 0xFFFB) | 8;
                /* NEEDED (formlint): reread `obj->f02` x2 cached in a new local of the field's own type: 15
                 * differing lines, size 524 -> 512 B. */
                step = PS1_P(u8, PS1_P(u32, D_80098844)[obj->f02])[9];
            }
            if (obj->sub.flags & 8) {
                knock = obj->f352 + step;
                obj->f352 = knock;
                if ((((StgTail348 *)((u8 *)obj + 0x348))->hit_flags & 0x20000000) /* PS1-layout: the hit word StgTail348.hit_flags (StgRec 0x35C) */
                    /* NEEDED (formlint): cast `(s16)` removed (expression): 5 differing lines. */
                    || (s16)knock >= (s32)PS1_P(u8, PS1_P(u32, D_80098844)[obj->f02])[9]
                    || obj->pos.y != Record_height_probe((u8 *)obj)) {
                    if (*(u16 *)(tail + 0x22) & 1) { /* PS1-layout */
                        bearing = Bearing_between_svec((SVECTOR *)&obj->pos, (SVECTOR *)(tail + 0x1C)); /* PS1-layout */
                        bearing16 = bearing;
                        /* NEEDED (formlint): cast `(s16)` removed (expression): 7 differing lines, size 524 -> 520
                         * B. */
                        if ((((obj->f56 - (s16)bearing) + 0x400) & 0xFFF) < 0x800) {
                            obj->f09 = 0xB;
                            obj->f56 = bearing16;
                        } else {
                            obj->f09 = 0xA;
                            obj->f56 = (bearing + 0x800) & 0xFFF;
                        }
                    } else {
                        bearing = Bearing_between_svec(&reference_pos, (SVECTOR *)(tail + 0x1C)); /* PS1-layout */
                        bearing16 = bearing;
                        /* NEEDED (formlint): cast `(s16)` removed (expression): 8 differing lines, size 524 -> 520
                         * B. */
                        if (((((s16)bearing - obj->f56) + 0x400) & 0xFFF) < 0x800) {
                            obj->f09 = 0xA;
                            obj->f56 = bearing16;
                        } else {
                            obj->f09 = 0xB;
                            obj->f56 = (bearing + 0x800) & 0xFFF;
                        }
                    }
                    ((StgSubTail *)tail)->home_heading = 0; /* PS1-layout */
                } else {
                    obj->f09 = 9;
                }
                STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
            }
            obj->f15E = 0x7FFF;
        }
    }
    return 1;
}

extern u32 St05_hopper_handlers[];

/* Calls the code address St05_hopper_handlers[f08] with the record, then clears the word at +0x35C. */
void Stg_run_state_clear_f35C(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    PS1_FN(StgFn, St05_hopper_handlers[obj->f08])(obj);
    STG_SET_HALF_PAIR(obj->f35C, obj->f35E, 0, 0);
}

extern u8 St05_hopper_collision_bounds[]; /* data whose address goes to +0x78 */

/* Init of a stage object: flag bit 1, size words 0x200, colour 0x4210, work pairs cleared, group flags 0x10E, Chase_init on +0x36C, f37E = 0x12C,
 * f6E/fB0/fB2 = descriptor byte 0x18, f78 row St05_hopper_collision_bounds. The kind f03 (0..2) picks f09 and animation 0 (kind 1 also clears group flag 0x100). Then
 * St05_actor_shadow_step.
 * Slot 0 of the hopping actor's three-entry state table St05_hopper_handlers (slot 1 its shadow step, which runs the five-entry mode table). */
void Stg_hopper_init(StgRec *obj) {
    StgTail348 *sub;

    obj->f00 |= 2;
    Table_lookup_entry_stage((u8 *)obj, 0);
    obj->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(obj, 0x200, 0);
    obj->f15E = 0x4210;
    obj->rot_x = 0;
    obj->rot_z = 0;
    STG_SET_HALF_PAIR(obj->f64, obj->f66, 0, 0);
    STG_SET_HALF_PAIR(obj->vel_x, obj->vel_y, 0, 0);
    STG_SET_HALF_PAIR(obj->vel_z, obj->f4A, 0, 0);
    sub = (StgTail348 *)((u8 *)obj + 0x348); /* PS1-layout */
    sub->flags = 0x10E;
    STG_SET_HALF_PAIR(sub->timer, sub->f6, 0, 0);
    STG_SET_HALF_PAIR(obj->f350, obj->f352, 0, 0);
    STG_SET_HALF_PAIR(obj->f35C, obj->f35E, 0, 0);
    STG_SET_HALF_PAIR(obj->f360, obj->f362, 0, 0);
    obj->f37C = 0;
    Chase_init((u8 *)obj + 0x36C /* PS1-layout */, 0, -0x60);
    obj->f37E = 0x12C;
    {
        s32 entry18 = PS1_P(u8, PS1_P(u32, D_80098844)[obj->f02])[0x18];
        obj->f78 = PS1_A(St05_hopper_collision_bounds);
        obj->f6E = entry18;
        obj->fB0 = entry18;
        obj->fB2 = entry18;
    }
    obj->f10 = 0;
    switch (obj->f03) {
    case 0:
        obj->f08 = 1;
        obj->f09 = 0;
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        Actor_anim_select_yaw_pose((u8 *)obj, 0, 0);
        break;
    case 1:
        obj->f08 = 1;
        obj->f09 = 2;
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        Actor_anim_select_yaw_pose((u8 *)obj, 0, 0);
        sub->flags = sub->flags & 0xFEFF;
        break;
    case 2:
        obj->f08 = 1;
        obj->f09 = 3;
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        Actor_anim_select_yaw_pose((u8 *)obj, 0, 0);
        break;
    }
    St05_actor_shadow_step(obj);
}

extern u32 St05_shadow_actor_mode_handlers[];
/* Per-frame step for the actor initialized by Stg_hopper_init. Saves its transform, runs the damage handler
 * and the current St05_shadow_actor_mode_handlers mode, and updates the countdowns and animation. Releases the actor when its
 * timer and flags allow it, and starts the effect or queues the shadow when their flags are set. */
/* FAKEMATCH(D12, edited body): duplicate shadow updates selected by f01 (F2, 2026-11-18 ruling). */
void St05_actor_shadow_step(StgRec *actor) {
    StgEffectStepTail *tail = (StgEffectStepTail *)((u8 *)actor + 0x348); /* PS1-layout */
    actor->prev_anim_id = actor->anim_id;
    ((StgMove *)actor)->pos2 = ((StgMove *)actor)->pos;
    ((StgMove *)actor)->fix2 = ((StgMove *)actor)->fix;
    ((StgMove *)actor)->rot2 = ((StgMove *)actor)->rot;
    actor->f15E = 0x4210;
    tail->control.random = rand();
    if ((tail->control.flags & 0x104) == 0x104)
        Stg_actor_shadow_take_hit(actor);
    PS1_FN(StgFn, St05_shadow_actor_mode_handlers[actor->f09])(actor);
    if (tail->control.flags & 1) {
        /* Read f09 after the state handler, which can change it. Caching here changes 15 lines. */
        switch (actor->f09) {
        case 0: case 1: case 2: case 4:
            actor->f09 = 4;
        }
        STG_SET_BYTE_PAIR(actor->state, actor->f0B, 0, 0);
        tail->control.flags &= 0xfffe;
    }
    if ((u16)tail->timer == 0 && (u32)actor->f80 > 0x800000 && !(actor->f06 & 0x80))
        Pool_defer_class20_free((u8 *)actor);
    if ((s16)tail->countdown != 0)
        tail->countdown--;
    if ((u16)tail->timer != 0)
        tail->timer = (u16)tail->timer - 1;
    if (actor->prev_anim_id != (u8)actor->anim_id)
        Actor_anim_select_yaw_pose((u8 *)actor, (u8)actor->anim_id, 0);
    else
        Actor_anim_tick_b(actor);
    if (actor->f00 & 2)
        Shadow_queue_actor((u8 *)actor, 0x30, 0x200, 0);
    if ((actor->f00 & 1) && (tail->control.flags & 2)) {
        /* Keep the position read in each F2 arm. Hoisting it changes 20 lines and grows 644 B to 676 B. */
        if (actor->f01) {
            tail->shadow = actor->pos;
            tail->shadow.y = (u16)tail->shadow.y - 0x28;
        } else {
            tail->shadow = actor->pos;
            tail->shadow.y = (u16)tail->shadow.y - 0x28;
        }
        Nearobj_append_single((u8 *)&tail->shadow, 0x28, 0, 0x8000, actor->f01, (u8 *)tail->effect_words, 0x04000000, 0x800000, 0x80);
    }
}

/* State 2 of the shadow actor's table (slot 1 Stg_actor_shadow_step): the release.
 * Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of Pool_defer_class20_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void Stg_actor_shadow_release(StgRec *rec) {
    Pool_defer_class20_free((u8 *)rec);
}

/* Mode 0 of St05_shadow_actor_mode_handlers (the mode handler table of St05_actor_shadow_step, entry 0) of the object Stg_hopper_init sets up: it waits for a hit. State 0 becomes state 1 and clears the byte +0xAC; from then on, when bit 4 of the
 * sub-record's flags (+0x348) is set or the low 24 bits of the word at +0x35C (the damage taken this frame, Stg_actor_shadow_take_hit reads the same word) are not zero, it sets bit 0 of the flags, which St05_actor_shadow_step answers by
 * sending the mode (0) to 4 and clearing the state. Reached by a poke (f09 := 0 on the throw's object, T9zk), not by the game's own throw, whose mode is 1 or 2 from the start.
 * Mode 0 of the hopping actor's mode table St05_shadow_actor_mode_handlers: waits for a hit (or damage taken this frame), then sets the flag that sends it to mode 4. */
void Stg_hopper_wait_hit(StgRec *obj) {
    StgTail348 *sub = (StgTail348 *)((u8 *)obj + 0x348); /* PS1-layout */
    u8 state = obj->state;

    switch (state) {
    case 0:
        obj->state = state + 1;
        obj->anim_id = 0;
        /* fallthrough */
    case 1:
        if ((sub->flags & 0x10) || (*(u32 *)((u8 *)sub + 0x14) /* PS1-layout */ & 0xFFFFFF) != 0) {
            sub->flags |= 1;
        }
        break;
    }
}

/* Sub-state 1 of St05_shadow_actor_mode_handlers (the mode handler table of St05_actor_shadow_step) of the object Stg_hopper_init sets up: the twin of Stg_hopper_hop_back's hop with other constants (a shorter, flatter one). State 0 sets the animation 0x21,
 * the offset pair +0x44 / +0x46 (0xD, -0x18), +0x110 = 7, the countdown +4 = 4, clears the sub-record's +8 and flags bit 3. State 1 counts down (at 1 and 0 the record is moved by the pair), below 0 the countdown
 * is 7 and the animation 0x22. State 2 moves it by f44 * 0x10 and a rise of (4 - countdown) * 8, stopping the forward step on a wall hit; on the floor hit (bit 12) with the countdown spent the countdown is 0x12 and
 * the animation 0x23. State 3 counts the countdown down and below 0 sets +0x110 = 6 and the flags bits 0, 3 and 8.
 * Mode 1 of the hopping actor's five-entry mode table St05_shadow_actor_mode_handlers: a short, flat hop forward, landing on a hit (mask 0x1000). */
void Stg_hopper_hop_short(StgRec *obj) {
    StgTail348 *sub = (StgTail348 *)((u8 *)obj + 0x348); /* PS1-layout */
    u16 countdown;
    s32 next_countdown;
    s32 rise;
    s32 hit;

    switch (obj->state) {
    case 0:
        obj->state = obj->state + 1;
        obj->anim_id = 0x21;
        obj->vel_x = 0xD;
        obj->vel_y = -0x18;
        obj->f110 = 7;
        sub->timer = 4;
        sub->f8 = 0;
        sub->flags = sub->flags & 0xFFF7;
    case 1:
        countdown = sub->timer - 1;
        sub->timer = countdown;
        if ((s16)countdown >= 0) {
            if ((s16)countdown < 2) {
                Actor_move_by_heading((u8 *)obj, obj->vel_x, obj->vel_y, 0);
                Contact_move_actor((u8 *)obj);
            }
            return;
        }
        sub->timer = 7;
        obj->anim_id = 0x22;
        obj->state = obj->state + 1;
    case 2:
        next_countdown = *(u16 *)&sub->timer - 1;
        rise = 4 - next_countdown;
        sub->timer = next_countdown;
        obj->vel_y = rise * 8;
        Actor_move_by_heading((u8 *)obj, obj->vel_x * 0x10, (s32)((u32)rise << 19) >> 12, 0);
        hit = Contact_move_actor((u8 *)obj);
        if (hit != 0) {
            if (hit & 0xF00) {
                obj->vel_x = 0;
            }
            if ((hit & 0x1000) && sub->timer <= 0) {
                sub->timer = 0x12;
                obj->anim_id = 0x23;
                obj->state = obj->state + 1;
            }
        }
        break;
    case 3:
        countdown = sub->timer - 1;
        sub->timer = countdown;
        if ((s16)countdown < 0) {
            obj->f110 = 6;
            sub->flags = sub->flags | 0x109;
        }
        break;
    }
}

INCLUDE_RODATA("asm/us/ovl/st05/nonmatchings/roamers_and_spawns", St05_roamer_hit_bearing_origin);
