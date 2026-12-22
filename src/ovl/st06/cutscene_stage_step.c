#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "psyq/libc.h"
#include "actoranim.h"
#include "scene.h"
#include "memmap.h"
#include "objhdr.h"
#include "ovl/titlectl.h"
#include "playerpos.h"
#include "plwork.h"
#include "ovl/st06_decls.h"
/* The request record at Stage_request (PS1-layout, the same fields as main's Stg_req in collide_moji_hud.c). */
typedef struct {
    s16 pos[4];  /* 0x00, Stage_request */
    s16 dst[4];  /* 0x08, D_800C3560 */
    u16 h10;     /* 0x10, D_800C3568 */
    u16 ang;     /* 0x12, D_800C356A */
    s8 mode;     /* 0x14, D_800C356C */
    s8 b15;      /* 0x15, D_800C356D */
    u8 b16;      /* 0x16, Stage_request_stage */
    u8 b17;      /* 0x17, Stage_request_entry */
    u8 b18;      /* 0x18, D_800C3570 */
    u8 b19;      /* 0x19, D_800C3571 */
} St06Req;
PS1_LAYOUT(St06Req, 0x1A);

extern St06Req Stage_request[]; /* unsized: out of the gp window, as in main */

/* The record of St06_cutscene_stage_step's kind (PS1-layout): the generic head with the six scene objects' addresses at f24, f28,
 * f2C, f30, f34 and f38, where StgRec has the halfwords of a position at 0x38. A kind type (docs/record-kinds.md, form 2). */
typedef struct {
    STG_REC_HEAD_PREFIX
    u8 f0F;
    STG_REC_010_B
    STG_REC_02C_GENERIC
    u32 f38;     /* 0x38, address of an object (a StgRec) */
} St06CutsceneRec;
PS1_LAYOUT(St06CutsceneRec, 0x3C);
STATIC_ASSERT(STG_OFF(St06CutsceneRec, f34) == 0x34, st06_cutscene_off_34);
STATIC_ASSERT(STG_OFF(St06CutsceneRec, f38) == 0x38, st06_cutscene_off_38);

/* A stage handler (state byte f04, 17 states). It places the player and the stage objects f24..f34 for a cut scene: states 0 to 3 set the player up (flags,
 * saved position), 4 to 9 wait for the pad words and call the record's own handler through Stg_run_row_handler_b (the common tail of those states runs
 * Camera_step_scene_script and Scene_step_script_record), 11 to 16 move the player and the objects to the scene positions and release them, and state 12 fills the request record. */
/* FAKEMATCH(frame-pad, addr-across-call, edited body): pad[4] is an unused frame local for the original's 0x10 extra bytes (D5, refused 2026-11-01 / 11-07: no same-file frame sibling); in states 5 and 13 mode holds D_800C356C's address across the calls for its one read-modify-write (refused 2026-11-02 / 11-03). The word at +0x38 is read through the St06CutsceneRec kind type (form 2), records 4 and 5 through the one St06_cutscene_spawn_records table. Functest st06_St06_cutscene_stage_step stays registered. */
void St06_cutscene_stage_step(StgRec *rec) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    St06Req *req;
    s8 *mode;
    s32 pad[4]; /* Matching form: unused, the original frame is 0x10 bytes larger than the C needs */

    switch (rec->f04) {
    case 0:
        Fade_start_task(2);
        St06_select_scene_script_by_flag_629(rec);
        rec->f04 += 1;
        pl->f00 |= 3;
        /* Matching form: the tail (Camera_step_scene_script, Scene_step_script_record, return) is written in each arm; cc1 cross-jumps it, which keeps every arm's own
         * `f04 += 1` unmerged as in the original */
        Camera_step_scene_script();
        Scene_step_script_record();
        return;
    case 1:
        if (Actor_end_check((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 1;
            pl->f448 = 0x30;
            pl->savedPos.x = 0x200;
            pl->savedPos.y = -0x301;
            pl->savedPos.z = 0x2E8;
            pl->savedFix.x = 0x02000000;
            pl->savedFix.y = 0xFCFF0000;
            pl->savedFix.z = 0x02E80000;
            pl->savedRot.x = 0;
            pl->savedRot.y = 0x800;
            pl->savedRot.z = 0;
            pl->fBD |= 0x10;
            rec->f04 += 1;
        }
        Camera_step_scene_script();
        Scene_step_script_record();
        return;
    case 2:
        if (Fade_timer == 0) {
            rec->f04 += 1;
        }
        Camera_step_scene_script();
        Scene_step_script_record();
        return;
    case 3:
        D_800C0F96[0] = 0;
        pl->fBD |= 0x20;
        rec->state = 1;
        Scene_advance_script_record();
        rec->f04 += 1;
        Camera_step_scene_script();
        Scene_step_script_record();
        return;
    case 4:
        if (rec->f0B == 0) {
            if (Scene_check_skip_request() != 0 && rec->state == 1) {
                Moji_stop_slot(0);
                Cd_enqueue_2(0, 1, 0);
                rec->f04 = 0xC;
            }
            Stg_run_row_handler_b((StgHdlRec *)rec);
        Camera_step_scene_script();
        Scene_step_script_record();
        return;
        }
        rec->f04 += 1;
        return;
    case 5:
        mode = &D_800C356C; /* Matching form: the address is kept in a register across the call, as the original does */
        if (*mode == 2) {
            Pool_defer_class20_free(PS1_P(u8, rec->f24));
            rec->f04 += 1;
            (*mode)++;
        }
        Stg_run_row_handler_b((StgHdlRec *)rec);
        Camera_step_scene_script();
        Scene_step_script_record();
        return;
    case 6:
        if (D_800C356C == 0) {
            Fade_start_task(2);
            Camera_init_scene_motion(0, 0, 0);
            rec->f04 += 1;
            Scene_advance_script_record();
        }
        Stg_run_row_handler_b((StgHdlRec *)rec);
        Camera_step_scene_script();
        Scene_step_script_record();
        return;
    case 7:
        rec->f04 += 1;
        Scene_advance_script_record();
        return;
    case 8:
        if (Fade_timer == 0) {
            rec->state = 1;
            rec->f04 += 1;
            Scene_advance_script_record();
        }
        Stg_run_row_handler_b((StgHdlRec *)rec);
        Camera_step_scene_script();
        Scene_step_script_record();
        return;
    case 9:
        if (rec->f08 != 0xFF) {
            if (Scene_check_skip_request() != 0 && rec->state == 1) {
                Moji_stop_slot(0);
                Cd_enqueue_2(0, 1, 0);
                rec->f04 = 0x10;
            }
            Stg_run_row_handler_b((StgHdlRec *)rec);
            Camera_step_scene_script();
            Scene_step_script_record();
            return;
        }
        rec->f04 += 1;
        return;
    case 10:
        if (Fade_timer == 0) {
            rec->f04 += 1;
        }
        return;
    case 11:
        if (D_80098A58 & 0x08000000) {
            return;
        }
        ((PL_WORK *)Player_work)->f00 |= 2; /* Matching form: the player record is addressed afresh here, not through the cached pl */
        Actor_work_clear(Player_work);
        Fog_first_setup();
        D_800A395C = 1;
        Camera_reset_to_player();
        /* Matching form: the f03 and f08 pairs are chained assignments (both object pointers are loaded before the stores) */
        PS1_P(StgRec, rec->f24)->f03 = PS1_P(StgRec, rec->f30)->f03 = 1;
        PS1_P(StgRec, rec->f24)->f08 = PS1_P(StgRec, rec->f30)->f08 = 0;
        PS1_P(StgRec, rec->f24)->f0C = 0x46;
        PS1_P(StgRec, rec->f30)->f0C = 0x47;
        PS1_P(StgRec, rec->f24)->pos.x = 0x6F;
        PS1_P(StgRec, rec->f24)->pos.z -= 0x14;
        PS1_P(StgRec, rec->f30)->pos.x += 0xA;
        PS1_P(StgRec, rec->f30)->pos.z = -0x13D;
        Pool_defer_class20_free(PS1_P(u8, rec->f28));
        Pool_defer_class20_free(PS1_P(u8, rec->f2C));
        Pool_defer_class20_free(PS1_P(u8, rec->f30));
        Scene_spawn_record(St06_cutscene_spawn_records + 0x50); /* PS1-layout: spawn record 4 of 0x14 bytes */
        Scene_spawn_record(St06_cutscene_spawn_records + 0x64); /* PS1-layout: spawn record 5 of 0x14 bytes */
        Sce_flag_set(0x2C);
        Sce_flag_clear(0x7E0);
        Game_advance_pending_chapter();
        rec->f00 = 0;
        return;
    case 12:
        req = Stage_request; /* Matching form: one base register for the three request bytes */
        D_800C356C = 1;
        Stage_request_stage = 6;
        if (Sce_flag_test(0x629) != 0) {
            Stage_request_entry = 4;
        } else {
            Stage_request_entry = 1;
        }
        req->b19 = 9;
        req->b15 = 0;
        req->b18 = 0xFF;
        rec->f04 += 1;
        return;
    case 13:
        mode = &D_800C356C;
        if (*mode == 2) {
            /* START in phase 4 can precede the first spawn. The PS1 clears RAM at zero then. */
            Pool_defer_class20_free(PS1_P_LOW(u8, rec->f24));
            Fog_first_setup();
            D_800A395C = 1;
            Camera_reset_to_player();
            rec->f04 += 1;
            (*mode)++;
        }
        return;
    case 14:
        if (D_800C356C == 0) {
            pl->savedPos.x = -0x4E;
            pl->pos.x = -0x4E;
            pl->savedPos.y = -1;
            pl->pos.y = -1;
            pl->savedPos.z = -0x51;
            pl->pos.z = -0x51;
            pl->savedFix.x = 0xFFB20000;
            pl->fix.x = 0xFFB20000;
            pl->savedFix.y = 0xFFFF0000;
            pl->fix.y = 0xFFFF0000;
            pl->savedFix.z = 0xFFAF0000;
            pl->fix.z = 0xFFAF0000;
            pl->savedRot.y = 0x800;
            pl->rot.y = 0x800;
            pl->f448 = 0x30;
            ((PL_WORK *)Player_work)->f00 |= 2;
            Scene_spawn_record(St06_cutscene_spawn_records);
            PS1_P(StgRec, rec->f24)->pos.x = 0x6F;
            PS1_P(StgRec, rec->f24)->pos.y = -1;
            PS1_P(StgRec, rec->f24)->pos.z = -0x65;
            PS1_P(StgRec, rec->f24)->f1C = 0x6F0000;
            PS1_P(StgRec, rec->f24)->f20 = 0xFFFF0000;
            PS1_P(StgRec, rec->f24)->f24 = 0xFF9B0000;
            PS1_P(StgRec, rec->f24)->f56 = 0;
            PS1_P(StgRec, rec->f24)->f0E = 0;
            PS1_P(StgRec, rec->f24)->f0D = 1;
            PS1_P(StgRec, rec->f24)->vel_x = 0;
            Scene_spawn_record(St06_cutscene_spawn_records + 0x50);
            Scene_spawn_record(St06_cutscene_spawn_records + 0x64);
            Scene_spawn_record(St06_cutscene_spawn_records + 0x3C);
            PS1_P(StgRec, rec->f24)->f03 = PS1_P(StgRec, rec->f30)->f03 = 1;
            PS1_P(StgRec, rec->f30)->pos.x += 0xA;
            PS1_P(StgRec, rec->f30)->pos.z = -0x13D;
            PS1_P(StgRec, rec->f24)->f08 = PS1_P(StgRec, rec->f30)->f08 = 0;
            PS1_P(StgRec, rec->f24)->f0C = 0x46;
            PS1_P(StgRec, rec->f30)->f0C = 0x47;
            /* This phase spawns slots 0, 4, 5 and 3. An early skip can leave 1 and 2 empty. */
            PS1_P_LOW(StgRec, rec->f28)->f56 = 0;
            PS1_P_LOW(StgRec, rec->f28)->vel_x = 0;
            PS1_P_LOW(StgRec, rec->f2C)->f56 = 0;
            PS1_P_LOW(StgRec, rec->f2C)->vel_x = 0;
            PS1_P(StgRec, rec->f30)->f56 = 0x800;
            PS1_P(StgRec, rec->f30)->vel_x = 0;
            Fade_start_task(1);
            rec->f04 += 1;
        }
        return;
    case 15:
        if (Fade_timer == 0) {
            Sce_flag_set(0x2C);
            Actor_work_clear(Player_work);
            Pool_defer_class20_free(PS1_P(u8, rec->f34));
            Pool_defer_class20_free(PS1_P(u8, ((St06CutsceneRec *)rec)->f38));
            Pool_defer_class20_free(PS1_P(u8, rec->f30));
            Scene_spawn_record(St06_cutscene_spawn_records + 0x50); /* PS1-layout: spawn record 4 of 0x14 bytes */
            Scene_spawn_record(St06_cutscene_spawn_records + 0x64); /* PS1-layout: spawn record 5 of 0x14 bytes */
            Sce_flag_clear(0x7E0);
        Game_advance_pending_chapter();
        rec->f00 = 0;
        return;
        }
        return;
    case 16:
        ((PL_WORK *)Player_work)->f00 |= 2;
        Fog_first_setup();
        D_800A395C = 1;
        Camera_reset_to_player();
        PS1_P(StgRec, rec->f24)->pos.x = 0x6F;
        PS1_P(StgRec, rec->f24)->pos.y = -1;
        PS1_P(StgRec, rec->f24)->pos.z = -0x65;
        PS1_P(StgRec, rec->f24)->f1C = 0x6F0000;
        PS1_P(StgRec, rec->f24)->f20 = 0xFFFF0000;
        PS1_P(StgRec, rec->f24)->f24 = 0xFF9B0000;
        PS1_P(StgRec, rec->f24)->f56 = 0;
        PS1_P(StgRec, rec->f24)->f0E = 0;
        PS1_P(StgRec, rec->f24)->f0D = 1;
        PS1_P(StgRec, rec->f24)->vel_x = 0;
        PS1_P(StgRec, rec->f24)->f03 = PS1_P(StgRec, rec->f30)->f03 = 1;
        PS1_P(StgRec, rec->f30)->pos.x += 0xA;
        PS1_P(StgRec, rec->f30)->pos.z = -0x13D;
        Pool_defer_class20_free(PS1_P(u8, rec->f28));
        Pool_defer_class20_free(PS1_P(u8, rec->f2C));
        Pool_defer_class20_free(PS1_P(u8, rec->f30));
        Scene_spawn_record(St06_cutscene_spawn_records + 0x50); /* PS1-layout: spawn record 4 of 0x14 bytes */
        Scene_spawn_record(St06_cutscene_spawn_records + 0x64); /* PS1-layout: spawn record 5 of 0x14 bytes */
        PS1_P(StgRec, rec->f24)->f08 = PS1_P(StgRec, rec->f30)->f08 = 0;
        PS1_P(StgRec, rec->f24)->f0C = 0x46;
        PS1_P(StgRec, rec->f30)->f0C = 0x47;
        PS1_P(StgRec, rec->f30)->f56 = 0x800;
        PS1_P(StgRec, rec->f30)->vel_x = 0;
        Sce_flag_set(0x2C);
        Actor_work_clear(Player_work);
        Pool_defer_class20_free(PS1_P(u8, rec->f28));
        Pool_defer_class20_free(PS1_P(u8, rec->f2C));
        Pool_defer_class20_free(PS1_P(u8, rec->f30));
        Sce_flag_clear(0x7E0);
        Game_advance_pending_chapter();
        rec->f00 = 0;
        return;
    default:
        return;
    }
}
