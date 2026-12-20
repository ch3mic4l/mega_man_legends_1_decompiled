#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "plwork.h"
#include "psyq/libc.h"
#include "stgreq_ids.h"
void StgFx_idle_growing_fade_source(StgRec *);
void StgFx_child_step_growing_fade(StgRec *);
void StgFx_step_growing_fade(StgFx *);
void StgFx_step_radial_fall(StgRec *);
void Pool_defer_class20_free(u8 *arg0);
extern s32 D_800989FC;
void Stg_clear_entry_word(void);
extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 St16_area_handler_rows[];
extern u8 D_800989F8[];
void Stg_area_row_handler_run(void);
void Scene_start_transition(s32 arg0);
void Stg_begin_transition_31(StgRec *arg0);
void St16_step_area_01_idle(StgRec *arg0);
void Stg_begin_transition_32(StgRec *arg0);
extern s16 D_800C3560, D_800C3562, D_800C3564, D_800C356A;
extern s8 D_800C356C, D_800C356D;
extern u8 D_800C3570, D_800C3571;
void Stg_request_10(s8 arg0);
void Stg_run_row_handler(StgStepHdl *arg0);
void Stg_request_0A(s8 arg0);
void St16_step_flight_link_cue_01_group_01_idle(StgStepHdl *arg0);
void Stg_run_row_handler_b(StgStepHdl *arg0);
void Cd_enqueue_2(s32, s32, s32);
void Cd_enqueue_4_id(u32 id);
void Sound_stop_used_slots(void);
s32 Cd_is_reading(void);
s32 Sce_flag_test(u32 n);
s32 Scene_check_skip_request(void);
void Camera_init_scene_motion(s32, s32, s32);
void Camera_step_scene_script(void);
void Scene_step_script_record(void);
s32 Actor_end_check(u8 *);
void Actor_work_clear(u8 *);
void Stg_load_second_flight_scene_records(StgStepHdl *);
void Fade_start_task(u32);
extern s16 Fade_timer[];
extern s8 D_800C1B8B;

/* Switch on f04. 0: when Actor_end_check(Player_work) != 0: Camera_init_scene_motion(0, 0, 0), f04++. 1: Sound_stop_used_slots(); Cd_enqueue_4_id(0x2001001C) when (rand() >> 8) & 1 is 0, 0x2001001D when it is 1; f04++. 2: when Cd_is_reading() != 0: word 0xC = 2, f04++. 3: word 0xC -= 1; when it reaches 0: f04++. 4: Fade_start_task(2); f04++; falls through. 5: Stg_load_second_flight_scene_records(h); f04++; falls through. 6: when Fade_timer[0] is 0 and (the byte that the address in fA4 points to is 0xFF or Scene_check_skip_request() != 0): Fade_start_task(0xA), f04 = 0xA; falls through. 10: Stg_run_row_handler_b(h); Camera_step_scene_script(); Scene_step_script_record(); when f04 is 0xA and Fade_timer[0] is 0: when D_800C1B62[0] is 7 and Sce_flag_test(0x21) != 0: Stage_request_stage = 0x17, Stage_request_entry = 3, D_800C3560 = D_800C3562 = D_800C3564 = D_800C356A = 0; else Stage_request_stage = 0x1B, Stage_request_entry = 6, D_800C3560 = -0x40, D_800C3562 = -1, D_800C3564 = 0xC0, D_800C356A = 0x800. Then D_800C356C = 2, D_800C356D = 0, D_800C3571 = 0xFF, D_800C3570 = 2; f00 = 0; D_800C1B8B = 0; player f00 |= 1; Cd_enqueue_2(0, 1, 0); Actor_work_clear(Player_work). */
/* Queues the second flight scene and steps its script after the CD wait.
 * On completion, chapter 7 with flag 0x21 enters the air-battle area.
 * Otherwise the request returns to the Flutter. */
void Stg_step_second_flight_scene_transition(StgStepHdl *step) {
    PL_WORK *player = (PL_WORK *)Player_work;
    /* the record is seen as StgRec for its bytes 0 and 4 and as a word at 0x0C (PS1-layout); the calls take Player_work itself, not player: through player the address is kept in a register and the calls reuse it */

    switch (((StgRec *)step)->f04) {
    case 0:
        if (Actor_end_check((u8 *)Player_work) != 0) {
            Camera_init_scene_motion(0, 0, 0);
            ((StgRec *)step)->f04++;
        }
        return;
    case 1:
        Sound_stop_used_slots();
        switch ((rand() >> 8) & 1) {
        case 0:
            Cd_enqueue_4_id(0x2001001C);
            break;
        case 1:
            Cd_enqueue_4_id(0x2001001D);
            break;
        }
        ((StgRec *)step)->f04++;
        return;
    case 2:
        if (Cd_is_reading() != 0) {
            *(s32 *)((u8 *)step + 0xC) = 2; /* PS1-layout */
            ((StgRec *)step)->f04++;
        }
        return;
    case 3:
        *(s32 *)((u8 *)step + 0xC) = *(s32 *)((u8 *)step + 0xC) - 1; /* PS1-layout */
        if (*(s32 *)((u8 *)step + 0xC) == 0) { /* PS1-layout */
            ((StgRec *)step)->f04++;
        }
        return;
    case 4:
        Fade_start_task(2);
        ((StgRec *)step)->f04++;
        /* fallthrough */
    case 5:
        Stg_load_second_flight_scene_records(step);
        ((StgRec *)step)->f04++;
        /* fallthrough */
    case 6:
        if (Fade_timer[0] == 0) {
            if (*PS1_P(u8, step->script_record) == 0xFF || Scene_check_skip_request() != 0) {
                Fade_start_task(0xA);
                ((StgRec *)step)->f04 = 0xA;
            }
        }
        /* fallthrough */
    case 10:
        Stg_run_row_handler_b(step);
        Camera_step_scene_script();
        Scene_step_script_record();
        if (((StgRec *)step)->f04 == 0xA && Fade_timer[0] == 0) {
            if (D_800C1B62[0] == 7 && Sce_flag_test(0x21) != 0) {
                Stage_request_stage = 0x17;
                Stage_request_entry = 3;
                D_800C3560 = 0;
                D_800C3562 = 0;
                D_800C3564 = 0;
                D_800C356A = 0;
            } else {
                Stage_request_stage = 0x1B;
                Stage_request_entry = 6;
                D_800C3560 = -0x40;
                D_800C3562 = -1;
                D_800C3564 = 0xC0;
                D_800C356A = 0x800;
            }
            D_800C356C = 2;
            D_800C356D = 0;
            D_800C3571 = 0xFF;
            D_800C3570 = 2;
            ((StgRec *)step)->f00 = 0;
            D_800C1B8B = 0;
            player->f00 |= 1;
            Cd_enqueue_2(0, 1, 0);
            Actor_work_clear((u8 *)Player_work);
        }
        break;
    }
}

/* The flight height phase table selects this empty callback.
 * St16_flight_height_phases word 0. */
void St16_step_flight_height_phase_00_idle(StgRec *unused) {}
