#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "plwork.h"
#include "psyq/libc.h"
#include "stgreq_ids.h"
void func_80102C50(StgRec *);
void func_8010299C(StgRec *);
void StgFx_step_growing_fade(StgFx *);
void StgFx_step_radial_fall(StgRec *);
void func_80031824(u8 *arg0);
extern s32 D_800989FC;
void func_80100270(void);
extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 D_801036BC[];
extern u8 D_800989F8[];
void Stg_area_row_handler_run(void);
void Scene_start_transition(s32 arg0);
void Stg_begin_transition_31(StgRec *arg0);
void func_80100320(StgRec *arg0);
void Stg_begin_transition_32(StgRec *arg0);
extern s16 D_800C3560, D_800C3562, D_800C3564, D_800C356A;
extern s8 D_800C356C, D_800C356D;
extern u8 D_800C3570, D_800C3571;
void Stg_request_10(s8 arg0);
void func_80100668(StgStepHdl *arg0);
void Stg_request_0A(s8 arg0);
void func_80100A74(StgStepHdl *arg0);
void func_80100C44(StgStepHdl *arg0);
void Cd_enqueue_2(s32, s32, s32);
void Cd_enqueue_4_id(u32 id);
void func_8001B33C(void);
s32 func_8001D878(void);
s32 Sce_flag_test(u32 n);
s32 Scene_check_skip_request(void);
void Camera_init_scene_motion(s32, s32, s32);
void Camera_run_script(void);
void Scene_step_script_record(void);
s32 func_80042238(u8 *);
void func_80042314(u8 *);
void Stg_load_second_flight_scene_records(StgStepHdl *);
void func_80017C30(u32);
extern s16 D_80098A72[];
extern s8 D_800C1B8B;

/* Switch on f04. 0: when func_80042238(Player_work) != 0: Camera_init_scene_motion(0, 0, 0), f04++. 1: func_8001B33C(); Cd_enqueue_4_id(0x2001001C) when (rand() >> 8) & 1 is 0, 0x2001001D when it is 1; f04++. 2: when func_8001D878() != 0: word 0xC = 2, f04++. 3: word 0xC -= 1; when it reaches 0: f04++. 4: func_80017C30(2); f04++; falls through. 5: Stg_load_second_flight_scene_records(h); f04++; falls through. 6: when D_80098A72[0] is 0 and (the byte that the address in fA4 points to is 0xFF or Scene_check_skip_request() != 0): func_80017C30(0xA), f04 = 0xA; falls through. 10: func_80100C44(h); Camera_run_script(); Scene_step_script_record(); when f04 is 0xA and D_80098A72[0] is 0: when D_800C1B62[0] is 7 and Sce_flag_test(0x21) != 0: D_800C356E = 0x17, D_800C356F = 3, D_800C3560 = D_800C3562 = D_800C3564 = D_800C356A = 0; else D_800C356E = 0x1B, D_800C356F = 6, D_800C3560 = -0x40, D_800C3562 = -1, D_800C3564 = 0xC0, D_800C356A = 0x800. Then D_800C356C = 2, D_800C356D = 0, D_800C3571 = 0xFF, D_800C3570 = 2; f00 = 0; D_800C1B8B = 0; player f00 |= 1; Cd_enqueue_2(0, 1, 0); func_80042314(Player_work). */
/* Queues the second flight scene and steps its script after the CD wait.
 * On completion, chapter 7 with flag 0x21 enters the air-battle area.
 * Otherwise the request returns to the Flutter. */
void Stg_step_second_flight_scene_transition(StgStepHdl *step) {
    PL_WORK *player = (PL_WORK *)D_800B51B0;
    /* the record is seen as StgRec for its bytes 0 and 4 and as a word at 0x0C (PS1-layout); the calls take D_800B51B0 itself, not player: through player the address is kept in a register and the calls reuse it */

    switch (((StgRec *)step)->f04) {
    case 0:
        if (func_80042238((u8 *)D_800B51B0) != 0) {
            Camera_init_scene_motion(0, 0, 0);
            ((StgRec *)step)->f04++;
        }
        return;
    case 1:
        func_8001B33C();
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
        if (func_8001D878() != 0) {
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
        func_80017C30(2);
        ((StgRec *)step)->f04++;
        /* fallthrough */
    case 5:
        Stg_load_second_flight_scene_records(step);
        ((StgRec *)step)->f04++;
        /* fallthrough */
    case 6:
        if (D_80098A72[0] == 0) {
            if (*PS1_P(u8, step->fA4) == 0xFF || Scene_check_skip_request() != 0) {
                func_80017C30(0xA);
                ((StgRec *)step)->f04 = 0xA;
            }
        }
        /* fallthrough */
    case 10:
        func_80100C44(step);
        Camera_run_script();
        Scene_step_script_record();
        if (((StgRec *)step)->f04 == 0xA && D_80098A72[0] == 0) {
            if (D_800C1B62[0] == 7 && Sce_flag_test(0x21) != 0) {
                D_800C356E = 0x17;
                D_800C356F = 3;
                D_800C3560 = 0;
                D_800C3562 = 0;
                D_800C3564 = 0;
                D_800C356A = 0;
            } else {
                D_800C356E = 0x1B;
                D_800C356F = 6;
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
            func_80042314((u8 *)D_800B51B0);
        }
        break;
    }
}

/* Empty: the body does nothing. */
void func_80100F60(StgRec *r) {}
