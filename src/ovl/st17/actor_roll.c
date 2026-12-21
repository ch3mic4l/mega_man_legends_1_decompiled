#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "stgqueue.h"
#include "stgspawn.h"
#include "actoranim.h"
#include "plwork.h"
extern u8 St17_scene_06_cue_3_spawn_record[];
extern u8 St17_scene_06_cue_2_spawn_record[];
extern u8 St17_scene_03_cue_3_spawn_record[];
void Actor_pose_build_yxz(u8 *rec);
void St17_step_cursor_effect_group(u8 *record_bytes);
void St17_dispatch_particle(StgRec *);
void Stg_particle_emitter_step(StgRec *);
void Stg_particle_fade_step(StgRec *);
void Stg_fx_spawn_kind5_at_pos(void *motion_bytes);
void Pool_defer_classC0_free(u8 *rec);
void Pool_release_small_effect(u8 *rec);
void St17_finish_entry_setup_idle(void);
extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 St17_area_handler_rows[];
extern u8 D_800989F8[];
void Stg_area_row_handler_run(void);
void St17_step_air_battle_area_00_idle(StgRec *unused_0);
void St17_step_air_battle_area_01_idle(StgRec *unused_0);
void St17_step_air_battle_area_02_idle(StgRec *unused_0);
extern u32 St17_axis_motion_phases[];
void St17_dispatch_axis_motion_phase(ObjHdr *hdr);
void Table_lookup_entry_alt(u8 *, u8 *);
void Actor_move_by_heading(u8 *, s32, s32, s32);
void Actor_anim_select_yaw_pose(u8 *, s32, s32);
void Hit_queue_test(u8 *rec, s32 kind, s32 arg, u32 val);

/* Starts clip 1 at frame 0x2E and later moves along positive X.
 * The final motion subtracts from roll and both horizontal velocities. */
void St17_step_actor_positive_x_and_roll(ObjHdr *header) {
    StgRec *actor = (StgRec *)header;
    StgMove *motion = (StgMove *)actor;

    motion->pos2 = motion->pos;
    motion->fix2 = motion->fix;
    motion->rot2 = motion->rot;
    switch (actor->f08) {
    case 1:
    case 3:
        break;
    case 0:
        actor->f00 |= 2;
        Table_lookup_entry_alt((u8 *)actor, NULL);
        actor->scale_xy = 0x02000200;
        STG_SET_SCALEZ_COLOUR(actor, 0x200, 0); /* the word store, then f15E on top: both stay for the match */
        actor->f15E = 0x4210;
        actor->vel_x = -0x10E;
        actor->vel_z = -0x10E;
        actor->anim_id = 1;
        actor->f78 = 0;
        actor->f0C = 0;
        actor->f0D = 0;
        actor->prev_anim_id = 0xFF;
        actor->f08++;
        break;
    case 2:
        actor->pos.x += 0xC;
        actor->f1C = (u32)actor->pos.x << 0x10;
        break;
    case 4:
        if (actor->f0C < 0x40) {
            actor->rot_z -= 3;
            actor->f0C++;
        }
        if (actor->f0D < 0x3C) {
            actor->vel_x -= 9;
            actor->vel_z -= 9;
            actor->f0D++;
        }
        Actor_move_by_heading((u8 *)actor, actor->vel_x, 0, actor->vel_z);
        break;
    }
    if ((u8)actor->anim_id != actor->prev_anim_id) { /* the asm reads fAC as a byte (lbu), the field is s8 */
        Actor_anim_select_yaw_pose((u8 *)actor, 1, 0x2E);
        actor->prev_anim_id = actor->anim_id;
    } else if (actor->f08 == 4) {
        Actor_anim_step_pose(actor);
        Actor_pose_build_yxz((u8 *)actor);
    } else {
        Actor_anim_tick_b(actor);
    }
    Hit_queue_test((u8 *)actor, 1, -1, 0);
}
