#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "scene.h"
#include "memmap.h"
#include "plwork.h"
#include "objhdr.h"
s32 Chase_step_toward_player(void *, u8 *);
void Stg_actor_reaction_turn_quarter(StgRec *arg0);
void St14_boss_enter_state_1(StgRec *arg0);
void Pool_defer_classC0_free(u8 *arg0);
void Pool_defer_class60_free(u8 *arg0);
void Pool_defer_class20_free(u8 *arg0);
void Pool_release_small_effect(u8 *arg0);
void Pool_defer_classE0_free(u8 *arg0);
extern u8 St14_pool_20_handler_rows[];
extern u8 St14_pool_40_handler_rows[];
extern u8 St14_pool_60_handlers[];
extern u8 St14_stage_effect_kind_handlers[];
extern u8 St14_pool_C0_handlers[];
extern u8 St14_pool_E0_handlers[];
void Stg_install_kind_handlers(void);
extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 St14_area_handler_rows[];
extern u8 D_800989F8[];
void Stg_area_row_handler_run(void);
void Stg_area_start_transition_0_on_flag_7B0_1(StgRec *arg0);
void Stg_area_start_transition_0_on_flag_7B0_2(StgRec *arg0);
extern u32 St14_scene_25_phases[];
void Stg_dispatch_f04(StgRec *arg0);
void St14_idle_scene_25_cue_01(StgHdlRec *h);
extern u32 St14_scene_1B_phases[];
void Stg_dispatch_f04_b(StgRec *arg0);
void Cd_enqueue_4_id(u32 id);
void Sound_request_mix_fade(u8);
s32 Cd_is_reading(void);
void Camera_init_scene_motion(s32, s32, s32);
u8 *Scene_spawn_record(u8 *rec);
void Scene_reset_script_counters(void);
s32 Actor_end_check(u8 *);
extern u8 D_80098788;
extern s16 Fade_timer[];
extern u32 D_800BC7F0;
extern u8 St14_scene_1B_spawn_records[];
extern u8 St14_scene_1B_camera_commands[];
extern u8 St14_scene_1B_second_camera_commands[];
extern u8 St14_scene_1B_scene_cues[];
extern u8 St14_scene_1B_second_scene_cues[];

s32 Scene_check_skip_request(void);
void Camera_step_scene_script(void);
void Scene_step_script_record(void);
void Pool_apply_flags(s32 a, s32 b);

/* Phase 0 (St14_scene_1B_phases) waits for the player and selects the first scene
 * record, then queues CD data 0x2000001B. When the load and its wait finish
 * it selects the second callback record and advances to the next phase.
 * The next phase at 80100EF0 dispatches through the callback at +0xA4. */
void St14_step_scene_data_1B_load(StgRec *controller) {
    switch (controller->f05) {
    case 0:
        if (Actor_end_check(Player_work) != 0) {
            controller->state = 0x80;
            Sound_request_mix_fade(0x10);
            controller->f05 = controller->f05 + 1;
        }
        break;
    case 1:
        if (D_80098788 == 0) {
            ((PL_WORK *)Player_work)->f00 &= 0xFC;
            Pool_apply_flags(0x10, 0x80);
            Pool_apply_flags(0x56, 5);
            Pool_apply_flags(0x28, 0x80);
            Camera_init_scene_motion(0, 0, 0);
            STG_SET_BYTE_QUAD(controller->f0C, controller->f0D, controller->f0E, controller->f0F, 0, 0, 0, 0);
            D_800BC7F0 = PS1_A(St14_scene_1B_camera_commands);
            ((StgHdlRec *)controller)->script_record = PS1_A(St14_scene_1B_scene_cues);
            Scene_spawn_record(St14_scene_1B_spawn_records);
            Camera_step_scene_script();
            Scene_step_script_record();
            controller->f05 = controller->f05 + 1;
        }
        break;
    case 2:
        if (Fade_timer[0] == 0) {
            Cd_enqueue_4_id(0x2000001B);
            controller->f05 = controller->f05 + 1;
        }
        Camera_step_scene_script();
        Scene_step_script_record();
        break;
    case 3:
        if (Cd_is_reading() != 0) {
            controller->f05 = controller->f05 + 1;
        }
        Camera_step_scene_script();
        Scene_step_script_record();
        break;
    case 4:
        if (Fade_timer[0] == 0) {
            Scene_reset_script_counters();
            D_800BC7F0 = PS1_A(St14_scene_1B_second_camera_commands);
            ((StgHdlRec *)controller)->script_record = PS1_A(St14_scene_1B_second_scene_cues);
            controller->f05 = 0;
            controller->state = controller->state & 1;
            controller->f04++;
        }
        Camera_step_scene_script();
        Scene_step_script_record();
        break;
    }
    if (Scene_check_skip_request() != 0) {
        controller->state = controller->state | 1;
    }
}

/* A phase of a title-style controller (f04 the phase, f05 the step, fA4 the callback record): with f08 0xFF it moves to the
 * next phase; otherwise it calls the callback (second word of the fA4 record) and moves on when Scene_check_skip_request reports an input
 * or state is 1. Ends with Camera_step_scene_script and Scene_step_script_record. */
void St14_step_scene_callback_until_input(StgRec *ctl) {
    if (ctl->f08 == 0xFF) {
        ctl->f05 = 0;
        ctl->f04 += 1;
    } else {
        PS1_FN(StgHdlFn, PS1_P(u32, ((StgHdlRec *)ctl)->script_record)[1])((StgHdlRec *)ctl);
        if (Scene_check_skip_request() != 0 || ctl->state == 1) {
            ctl->f05 = 0;
            ctl->f04 += 1;
        }
    }
    Camera_step_scene_script();
    Scene_step_script_record();
}

void Cd_enqueue_2(s32, s32, s32);
void Sound_queue_command(u16, s32, s32);
void Pool_defer_class40_free(u8 *);
void Fog_first_setup(void);
void Camera_reset_to_player(void);
void Actor_work_clear(u8 *);
void St14_spawn_scene_hud_actor(void);
extern u8 D_800A395C;

/* Finishes the Lake Ruins scene, returns the linked actor to its pool,
 * and sets the player flags. Spawns the HUD actor, plays sound 0x28,
 * and clears the scene controller's state. */
void St14_finish_lake_scene_and_restore_player(StgRec *controller) {
    Cd_enqueue_2(0, 1, 0);
    Pool_apply_flags(0x56, 0xA);
    Pool_defer_class40_free(PS1_P(u8, controller->f24));
    St14_spawn_scene_hud_actor();
    Actor_work_clear(Player_work);
    ((PL_WORK *)Player_work)->f00 |= 3;
    Fog_first_setup();
    D_800A395C = 1;
    Camera_reset_to_player();
    Sound_queue_command((s16)0x28, 0, 0);
    controller->f00 = 0;
}

/* Lake Ruins cue 0 sets the linked actor to phases 1 and 2 at ticks
 * 0xEB and 0x163. At tick 0x14F it increments both actor counters. */
void St14_cue_00_step_linked_actor_phases(StgHdlRec *handler) {
    StgRec *scene = (StgRec *)handler;
    StgRec *actor;

    actor = PS1_P(StgRec, scene->f24);
    switch (scene->f10) {
    case 0xEB:
        actor->f09 = 1;
        actor->f0D = 0;
        actor->f0E = 0;
        return;
    case 0x14F:
        actor->f0D++;
        actor->f0E++;
        return;
    case 0x163:
        actor->f09 = 2;
        actor->state = 0;
        return;
    }
}

/* St14_scene_1B_second_scene_cues row 1 (word 3), between the named cue 00 and 02 callbacks. This slot returns without changing the record. */
void St14_idle_scene_1B_cue_01(StgHdlRec *unused) {}

/* Switch on f10, acting on the object at f24. 0: sets its f09 to 3 and f0E to 0. 0x64: sets its
 * f09 to 4 and f0D to 0. Other values do nothing. */
void St14_cue_02_step_linked_actor_phases_3_4(StgHdlRec *h) {
    StgRec *rec = (StgRec *)h;
    StgRec *obj;

    switch (rec->f10) {
    case 0x0:
        obj = PS1_P(StgRec, rec->f24); /* kept as written (formlint: reread `rec->f24` x2 cached in a new local of the field's own type gives 5 differing lines, size 76 -> 72 B) */
        obj->f09 = 3;
        obj->f0E = 0;
        return;
    case 0x64:
        obj = PS1_P(StgRec, rec->f24);
        obj->f09 = 4;
        obj->f0D = 0;
        return;
    }
}

u8 *Pool_take_class40_actor(void);
void Hud_row_take(u8 *, s32, s32, s32, s32);

/* Takes a scene slot for kind 0x17 and sets its fixed placement.
 * Binds HUD row 0x51 after initializing the integer and 16.16 positions. */
void St14_spawn_scene_hud_actor(void) {
    u8 *slot;
    StgMove *actor;

    slot = Pool_take_class40_actor();
    if (slot != NULL) {
        actor = (StgMove *)slot;
        /* PS1-layout: +0x0C/+0x0D stay unsigned byte accesses because
         * the existing StgRec fields at those offsets are signed. */
        ((StgRec *)slot)->f00 = 1;
        ((StgRec *)slot)->f02 = 0x17;
        actor->pos.x = -0x104;
        actor->pos.y = 0;
        actor->pos.z = -0x15E0;
        ((StgRec *)slot)->f04 = 0;
        ((StgRec *)slot)->f03 = 0;
        slot[0xC] = 0;
        slot[0xD] = 0;
        ((StgRec *)slot)->f0E = 0;
        ((StgRec *)slot)->f0F = 0;
        ((StgRec *)slot)->f08 = 0;
        actor->fix.x = (u32)actor->pos.x << 0x10;
        actor->fix.y = (u32)actor->pos.y << 0x10;
        actor->fix.z = (u32)actor->pos.z << 0x10;
        Hud_row_take(slot, 0, 0, 0x51, 0x7080);
    }
}

extern u32 St14_watch_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St14_watch_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St14_dispatch_watch(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St14_watch_handlers[obj->f08])(obj);
}
