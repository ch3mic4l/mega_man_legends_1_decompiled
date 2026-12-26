#include "common.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgqueue.h"
#include "bearing.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "psyq/libc.h"
#include "scene.h"
#include "memmap.h"
#include "objhdr.h"
#include "playerpos.h"
#include "plwork.h"
#include "actoranim.h"
#include "actorhelpers.h"
#include "ovl/st08_subhit.h"
extern s16 Player_work_pos[4]; /* Player_work + 0x14: the position halfwords and the pad halfword; the callers copy all eight bytes (PS1-layout) */
s32 Record_height_probe(u8 *rec);
void Shadow_queue_actor(u8 *actor, s32 flags8, s32 div64, s32 top2);
extern u16 Game_stage;
void Stg_leash_obj_hover(StgRec *);
s16 Stg_near_move_speed(StgRec *, s32);
void Moji_work_stop_all(void);
s32 Moji_start_stage_message(s32, s32);
extern s8 Game_work[];
void Stg_update_score_scene(void *record);
void Pool_defer_class60_free(u8 *rec);
void Pool_defer_class20_free(u8 *rec);
extern u8 St08_pool_20_handler_rows[];
extern u8 St08_pool_40_handler_rows[];
extern u8 St08_pool_60_handlers[];
extern u8 St08_effect_kind_handlers[];
extern u8 St08_pool_C0_handlers[];
extern u8 St08_pool_E0_handlers[];
void Stg_install_kind_handlers(void);
void Sce_flag_clear(u32);
void Scene_clear_spawned_actor_tracking(void);
void Scene_update_paired_slot_flags(s32, s32, s32);
void Scene_apply_area_lock_rows(u8 *, u8 *);
s32 Sce_flag_test(u32 flag);
extern s32 D_800989FC;
extern s8 D_800C1B62[];
extern s32 St08_scene_lock_slot_ids;
extern StgEnt8 St08_scene_lock_rows[];
void St08_setup_area_locks(void);
extern u8 D_800989F8[];
extern u32 St08_area_handler_rows[];
extern u32 St08_area_handlers_flag_1FF_clear[];
typedef s32 StgFnR(StgRec *);
void Stg_area_handler_run(void);
void St08_unlock_museum_door_on_flag_225_or_37(StgRec *r);
void Stg_area_step_mark_done(StgRec *r);
extern s16 D_800C3560;
extern s16 D_800C3562;
extern s16 D_800C3564;
extern s16 D_800C356A;
extern s8 D_800C356C;
extern s8 D_800C356D;
extern s8 D_800C3570;
extern s8 D_800C3571;
void St08_set_stage_entry_request(s8 stage, s8 entry, s16 x, s16 y, u16 z);
void Scene_spawn_list(void *);
extern u8 St08_area_5_spawn_list[];
void St08_spawn_list_set_FF_2FC8_5(StgRec *obj);
extern u8 St08_area_1_spawn_list[];
void St08_spawn_list_set_FF_2FE0_1(StgRec *obj);
void St08_spawn_list_set_FF_2FF8_1(StgRec *r);
void St08_spawn_list_set_FF_3010_1(StgRec *r);
void St08_spawn_list_set_FF_3028_1(StgRec *r);
s32 St08_flag_1FF_set_with_flag_22F(StgRec *r);
extern u8 St08_area_1_spawn_flags_22E_22F;
extern u8 St08_area_1_spawn_flag_55;
u8 *Scene_spawn_preserving_slot(u8 *);
s32 St08_flag_1FF_set_with_flag_7E6(StgRec *r);
void Scene_add_fade_step(s32);
extern u8 St08_area_5_spawn_flag_234_clear[];
extern u8 St08_area_5_spawn_flag_234_set[];
extern u8 St08_area_5_spawn_pair[];
s32 St08_flag_1FF_set_with_flag_233_spawns(StgRec *r);
s32 Stg_flag_1FF_set(StgRec *r);
void St08_set_uptown_entry_request(s16 x, s16 y, s16 z, s16 heading);
typedef struct {
    u8 flag; /* 0x00 */
    u8 pad1;
    u8 kind; /* 0x02 */
    u8 f3;   /* 0x03 */
} St08Obj;
u8 *Pool_take_class20_actor(void);
u8 *Pool_take_class60_actor(void);
u8 *Pool_take_classE0_object(void);
void St08_place_player_at_saved_pose(s32, s32, s32, s32);
void Stg_spawn_score_scene_objects(void);
void St08_update_score_scene_1F84(void *record);
extern u32 St08_f04_handlers[];
void Stg_dispatch_f04(StgRec *obj);
s32 Scene_check_skip_request(void);
void Camera_step_scene_script(void);
void Scene_step_script_record(void);
void Fade_start_task(u32);
void St08_step_scene_script_skippable(StgRec *r);
void St08_idle_fade_cue(StgRec *r);
void Scene_advance_script_record();
extern s16 Fade_timer;
void St08_fade_and_advance_scene_script(StgRec *r);
extern u8 D_800B51B9;
extern u8 D_800B51BA;
extern s16 D_800B5206[];
extern u8 D_800B526D;
extern s32 Player_work_saved_fix;
extern s32 D_800B55DC;
extern s32 D_800B55E0;
extern u16 Player_work_saved_pos;
extern u16 D_800B55EA;
extern u16 D_800B55EC;
extern s16 Player_work_saved_rot;
extern u16 D_800B55F2;
extern s16 D_800B55F4;
extern s8 D_80118514;
s32 Actor_end_check(u8 *);
void Stg_setup_painter_scene(StgRec *scene);
void Camera_init_scene_motion(s32, s32, s32);
void Camera_start_player(void);
void Camera_move_start(s32 *, s32, s32, s32);
void Moji_stop_slot(s32);
extern u8 Camera_eye_object[]; /* an object record (PS1-layout) */
extern u32 D_80098A58;
u32 Camera_is_blending(void);

/* Per frame: a scripted sequence, a switch on f05 (cases 0 to 13) over the records at f24 and
 * f28 and PL_WORK. Case 0 starts Camera_move_start and clears mask 0x02 of the player's f00;
 * cases 1 and 9 turn the f24 record's f56 toward the player's saved position; the other steps
 * count f10 down or wait for D_80098A58 mask 0x08000000 to clear, set the f24 record's f0D and
 * f0E and call Moji_start_stage_message; cases 4 and 10 reposition the f24 record and store constants into
 * the object at Camera_eye_object; cases 11 to 13 advance on position tests of the f24 record. After
 * the switch, when Scene_check_skip_request() is nonzero and f04 == 1: calls Camera_start_player() if f05 < 5,
 * calls Moji_stop_slot(0), sets D_80118514 = 1, f05 = 0 and f04++. */
/* Move the camera and stage the two actors for the painter dialogue.
 * Advance on the scene's timers and position checks, or take the skip path. */
void Stg_step_painter_scene(StgRec *scene) {
    PL_WORK *player = (PL_WORK *)Player_work;
    u8 *scene_object = Camera_eye_object; /* PS1-layout */
    StgRec *lead_actor = PS1_P(StgRec, scene->f24);
    StgRec *other_actor = PS1_P(StgRec, scene->f28);
    s32 camera_target[4]; /* declared before actor_pos: the stack slots follow the declaration order; Camera_move_start reads four words */
    StgPos actor_pos;

    switch (scene->f05) {
    case 0:
        actor_pos = lead_actor->pos;
        camera_target[0] = lead_actor->pos.x;
        camera_target[1] = lead_actor->pos.y - 0x92;
        camera_target[2] = lead_actor->pos.z;
        PS1_RESIDUE(camera_target[3]);
        Camera_move_start(camera_target, 0xD4, Bearing_between_svec((SVECTOR *)&actor_pos, (SVECTOR *)&player->pos), 0);
        player->f00 &= 0xFD;
        scene->f05++;
        break;
    case 1: {
        s32 t = Bearing_step_yaw((SVECTOR *)&lead_actor->pos, (SVECTOR *)&player->savedPos, lead_actor->f56, 0x80);
        lead_actor->f56 = (u16)lead_actor->f56 + t;
        if (Camera_is_blending() == 0 && (s16)t == 0) {
            lead_actor->f0D = 9;
            lead_actor->f0E = 1;
            scene->f10 = 0x10;
            scene->f05++;
        }
        break;
    }
    case 2:
        if (--scene->f10 == 0) {
            Moji_start_stage_message(0, 0x1B);
            scene->f05++;
        }
        break;
    case 3:
        if (!(D_80098A58 & 0x08000000)) {
            lead_actor->f0D = 5;
            lead_actor->f0E = 1;
            scene->f10 = 0x22;
            scene->f05++;
        }
        break;
    case 4:
        if (--scene->f10 == 0) {
            Camera_start_player();
            lead_actor->f56 = 0xA78;
            lead_actor->f0D = 6;
            lead_actor->f0E = 1;
            lead_actor->pos.x = -0x4CE;
            lead_actor->pos.z = 0x71C;
            /* one shifted value stored to both words (separate expressions reload the position after the first store) */
            ((StgMove *)lead_actor)->fix.x = ((StgMove *)lead_actor)->fix2.x = (u32)(s32)lead_actor->pos.x << 0x10;
            ((StgMove *)lead_actor)->fix.z = ((StgMove *)lead_actor)->fix2.z = (u32)(s32)lead_actor->pos.z << 0x10;
            player->savedPos.x = -0x514;
            player->savedPos.z = 0x692;
            player->f00 |= 2;
            player->fBD |= 0x10;
            player->savedFix.x = (u32)(s32)player->savedPos.x << 0x10;
            player->savedFix.z = (u32)(s32)player->savedPos.z << 0x10;
            player->savedRot.y = Bearing_between_svec((SVECTOR *)&player->savedPos, (SVECTOR *)&lead_actor->pos);
            Camera_init_scene_motion(0, 0, 0);
            *(s32 *)(scene_object + 0x10) = 0xFC9B0000; /* PS1-layout */
            PC_HOOK(interp_event, 30);
            *(s32 *)(scene_object + 0x14) = 0xFD2F0000; /* PS1-layout */
            *(s32 *)(scene_object + 0x18) = 0x073C0000; /* PS1-layout */
            *(s32 *)(scene_object + 0x40) = 0x0BA90000; /* PS1-layout */
            *(s32 *)(scene_object + 0x44) = 0x00F00000; /* PS1-layout */
            *(s32 *)(scene_object + 0x48) = 0; /* PS1-layout */
            scene->f10 = 0x3C;
            scene->f05++;
        }
        break;
    case 5:
        if (--scene->f10 == 0) {
            lead_actor->f0D = 7;
            lead_actor->f0E = 1;
            scene->f10 = 0x2D;
            scene->f05++;
        }
        break;
    case 6:
        if (--scene->f10 == 0) {
            lead_actor->f0D = 9;
            lead_actor->f0E = 1;
            scene->f10 = 0x14;
            scene->f05++;
        }
        break;
    case 7:
        if (--scene->f10 == 0) {
            Moji_start_stage_message(0, 0x1C);
            lead_actor->f0D = 0xA;
            lead_actor->f0E = 1;
            scene->f05++;
        }
        break;
    case 8:
        if (!(D_80098A58 & 0x08000000)) {
            lead_actor->f0D = 0xD;
            lead_actor->f0E = 1;
            scene->f10 = 0xA;
            scene->f05++;
        }
        break;
    case 9: {
        s32 t = Bearing_step_yaw((SVECTOR *)&lead_actor->pos, (SVECTOR *)&player->savedPos, lead_actor->f56, 0x80);
        lead_actor->f56 = (u16)lead_actor->f56 + t;
        if ((s16)t == 0) {
            Moji_start_stage_message(0, 0x24);
            lead_actor->f0D = 8;
            lead_actor->f0E = 1;
            scene->f05++;
        }
        break;
    }
    case 10:
        if (!(D_80098A58 & 0x08000000)) {
            Pool_defer_class20_free((u8 *)other_actor);
            *(s32 *)(scene_object + 0x10) = 0xFAD20000; /* PS1-layout */
            PC_HOOK(interp_event, 31);
            *(s32 *)(scene_object + 0x14) = 0xFD8F0000; /* PS1-layout */
            *(s32 *)(scene_object + 0x18) = 0x06A10000; /* PS1-layout */
            *(s32 *)(scene_object + 0x40) = 0x09F90000; /* PS1-layout */
            *(s32 *)(scene_object + 0x44) = 0x00400000; /* PS1-layout */
            *(s32 *)(scene_object + 0x48) = 0x01500000; /* PS1-layout */
            lead_actor->pos.x = -0x4B0;
            lead_actor->pos.z = 0x5DC;
            ((StgMove *)lead_actor)->fix.x = (u32)(s32)lead_actor->pos.x << 0x10;
            ((StgMove *)lead_actor)->fix.z = (u32)(s32)lead_actor->pos.z << 0x10;
            actor_pos.x = -0xF9E;
            actor_pos.y = -0x2F0;
            actor_pos.z = -0x1E0;
            lead_actor->f56 = Bearing_between_svec((SVECTOR *)&lead_actor->pos, (SVECTOR *)&actor_pos);
            lead_actor->vel_x = 0x320;
            lead_actor->f0D = 2;
            lead_actor->f0E = 1;
            player->fBD |= 0x10;
            player->savedRot.y = Bearing_between_svec((SVECTOR *)&player->savedPos, (SVECTOR *)&lead_actor->pos);
            scene->f05++;
        }
        break;
    case 11:
        if (lead_actor->pos.x < -0xC1C) {
            lead_actor->f56 = 0;
            scene->f05++;
        } else {
            player->fBD |= 0x10;
            player->savedRot.y = Bearing_between_svec((SVECTOR *)&player->savedPos, (SVECTOR *)&lead_actor->pos);
        }
        break;
    case 12:
        if (lead_actor->pos.z < -0x190) {
            lead_actor->f56 = 0xC00;
            scene->f05++;
        }
        break;
    case 13:
        if (lead_actor->pos.x >= -0x7CF) {
            Pool_defer_class20_free((u8 *)lead_actor);
            scene->f05 = 0;
            scene->f04++;
        }
        break;
    }
    if (Scene_check_skip_request() != 0 && scene->f04 == 1) {
        if (scene->f05 < 5) {
            Camera_start_player();
        }
        Moji_stop_slot(0);
        D_80118514 = 1;
        scene->f05 = 0;
        scene->f04++;
    }
}

void Cd_enqueue_2(s32, s32, s32);
void Sce_flag_select_in_group(u32);
void Camera_reset_to_player(void);
void Actor_work_clear(u8 *);
extern u8 D_800A395C;

/* Per frame: a switch on f05. Case 0 sets mask 0x10 of the player's fBD; when the byte at
 * D_80118514 is nonzero it sets the player's saved position and fix to fixed values and calls
 * Pool_defer_class20_free on the records at f24 and f28; then sets the saved rotation y to 0x400 and
 * f05++. Case 1 calls Cd_enqueue_2, Sce_flag_clear, Sce_flag_set, Scene_add_fade_step, Sce_flag_select_in_group
 * and Actor_work_clear(player), sets D_800A395C = 1, increments the player's byte at +0xA, calls
 * Camera_reset_to_player() and sets f00 = 0. */
void St08_finish_painter_lipstick_scene(StgRec *r) {
    switch (r->f05) {
    case 0:
        ((PL_WORK *)Player_work)->fBD |= 0x10;
        if (*(u8 *)&D_80118514 != 0) { /* unsigned byte view: the plain s8 read compiles to lb, the original is lbu */
            PL_WORK *pl = (PL_WORK *)Player_work;
            pl->savedPos.x = -0x514;
            pl->savedPos.z = 0x692;
            pl->savedFix.x = -0x05140000;
            pl->savedFix.z = 0x06920000;
            Pool_defer_class20_free((u8 *)PS1_P(StgRec, r->f24));
            Pool_defer_class20_free((u8 *)PS1_P(StgRec, r->f28));
        }
        ((PL_WORK *)Player_work)->savedRot.y = 0x400;
        r->f05++;
        return;
    case 1:
        Cd_enqueue_2(0, 1, 0);
        Sce_flag_clear(0x549);
        Sce_flag_set(0x37);
        Scene_add_fade_step(0x18);
        Sce_flag_select_in_group(0x2E8);
        Actor_work_clear(Player_work);
        D_800A395C = 1;
        ((PL_WORK *)Player_work)->f0A += 1;
        Camera_reset_to_player();
        r->f00 = 0;
        return;
    }
}

extern u32 St08_painter_scene_phases[];

/* Runs the handler of a stage record: calls the function that the table St08_painter_scene_phases holds at the record's byte f04 (offset 0x04), with the record as its argument. */
/* Calls this record's f04-indexed table entry with the record. */
void Stg_dispatch_f04_b(StgRec *obj) {
    PS1_FN(StgFn, St08_painter_scene_phases[obj->f04])(obj);
}

extern u32 St08_near_actor_handlers[];

/* The per-frame step of the record whose state table starts Stg_near_actor_init: runs the handler by f08.
 * Runs the state handler of a stage record: calls the function that the table St08_near_actor_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void Stg_near_actor_run(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St08_near_actor_handlers[obj->f08])(obj);
}

/* The block at 0x348 of the record as this initialiser keeps its address in a register (PS1-layout: offsets from 0x348 in the comments; StgRec's sub, f350, f352,
 * f354 and f368). */
typedef struct {
    u16 flags;      /* 0x00 */
    u8 f2;          /* 0x02 (StgRec sub.f2) */
    u8 cnt;         /* 0x03 (StgRec sub.cnt) */
    s16 f4;         /* 0x04 (StgRec sub.f4) */
    u8 pad6[0x2];
    s16 f8;         /* 0x08 (StgRec f350) */
    u16 home_heading;         /* 0x0A (StgRec f352) */
    StgPos pos;     /* 0x0C (StgRec f354) */
    u8 pad14[0xC];
    u16 near_range;        /* 0x20 (StgRec f368) */
} StgSub348;
STATIC_ASSERT(sizeof(StgSub348) == 0x22, stgsub348_size);
void Table_lookup_entry_stage(u8 *, u8 *);
extern u8 D_80113868[];
void Actor_anim_select_yaw_pose(u8 *, s32, s32);
void Stg_near_actor_step(StgRec *);
/* Set-up of a "near actor" (stepped, drawn and hit-tested only while the player is near; same asm in every stage overlay that has
 * them). Flag bit 1, Table_lookup_entry_stage with &f03 when f03 is set; the kind f02 picks the scale words (f158, f15C), colour 0x4210; the
 * +0x348 block gets flags 2, the near-box half-width (0x2710 with f0D mask 0x10, else 0x1388), the position and heading. Clears the
 * motion words, f10 = D_80113868, f08 = 1, f09 = f0D & 7, animation 0, then one Stg_near_actor_step. */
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
    actor->f10 = PS1_A(D_80113868);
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

extern u32 St08_near_actor_draw_parameters[];
extern u32 St08_near_actor_mode_handlers[];
u8 Stg_player_in_front_box(StgRec *, s32, s32);
void Stg_near_selected_mode_set(StgRec *r);
void Hit_queue_test(u8 *, s32, s32, u32);

/* An actor's per-frame step while the player is near (state 1 of the state table; Stg_near_actor_init runs it once at the end of its set-up): only when the player
 * is inside the box of half-width f368 around the actor (Stg_player_in_front_box with no look-ahead) it keeps last frame's animation number (fAD = fAC), copies the position,
 * the fixed-point position and the rotation to their second copies, resets the tint f15E to 0x4210, calls Stg_near_selected_mode_set when the sub-record's flag 2 is set, runs the
 * mode handler St08_near_actor_mode_handlers[f09], puts the height f16/f20 on the ground (Record_height_probe) unless bit 0x20 of f0D is set, starts the new animation (Actor_anim_select_yaw_pose) when fAC
 * changed or else steps the current one (Actor_anim_tick_b), draws with the three words of the row St08_near_actor_draw_parameters[f02] (Shadow_queue_actor) when flag 2 of byte f00 is set, and
 * queues the collision test (Hit_queue_test) with kind 1, or 3 when the sub-record's flag 2 is clear. Argument: the actor record. The same function in every stage
 * overlay that has near actors (identical asm: tools/families.py); the two calls with the two kinds stay two calls, a single call with a ternary or a variable
 * for the kind changes 5 lines and the size (440 B vs 444 B). */
void Stg_near_actor_step(StgRec *actor) {
    u32 *shape = St08_near_actor_draw_parameters + actor->f02 * 3;
    StgSub *sub;
    s32 hit = Stg_player_in_front_box(actor, 0, actor->f368);

    sub = &actor->sub; /* set between the call and the test: with the pointer taken inside the block the compiler sinks it below the flag load (the plain form differs by 11 lines, 452 vs 444 bytes) */
    if (hit) {
        actor->prev_anim_id = *(u8 *)&actor->anim_id; /* fAC is a signed byte in StgRec; the original reads it with lbu (the plain read loads it with lb) */
        ((StgMove *)actor)->pos2 = ((StgMove *)actor)->pos;
        ((StgMove *)actor)->fix2 = ((StgMove *)actor)->fix;
        ((StgMove *)actor)->rot2 = ((StgMove *)actor)->rot;
        actor->f15E = 0x4210;
        if (sub->flags & 2) {
            Stg_near_selected_mode_set(actor);
        }
        PS1_FN(StgFn, St08_near_actor_mode_handlers[actor->f09])(actor);
        if (!(actor->f0D & 0x20)) {
            s32 ground_y = Record_height_probe((u8 *)actor);

            actor->pos.y = ground_y;
            ((StgMove *)actor)->fix.y = (u32)(s32)ground_y << 0x10;
        }
        if (actor->prev_anim_id != *(u8 *)&actor->anim_id) {
            Actor_anim_select_yaw_pose((u8 *)actor, *(u8 *)&actor->anim_id, 0);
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

extern u32 St08_idle_state_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St08_idle_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
/* Calls this record's state-indexed table entry with the record. */
void Stg_dispatch_state(StgRec *obj) {
    PS1_FN(StgFn, St08_idle_state_handlers[obj->state])(obj);
}

extern u8 St08_idle_wait_delays[][16];
s32 Stg_near_stand_anim(s32);
/* The Stg_idle_wait_start family (same asm, tools/families.py --extent; m7-extfam1 r1): also st03, st04, st05, st06, st0a, st0b, st0c, st0d, st0f, st10, st11, st12, st13, st19, st1a, st1b, st1c. */
/* Sets fAC from Stg_near_stand_anim(f02), f350 to a random entry (rand() & 0xF) of the St08_idle_wait_delays row
 * picked by f0E & 3, and state++. */
void Stg_idle_wait_start(StgRec *r) {
    u8 *row = St08_idle_wait_delays[r->f0E & 3];

    r->anim_id = Stg_near_stand_anim(r->f02);
    r->f350 = row[rand() & 0xF];
    r->state++;
}

s32 Stg_near_action_anim(s32);

/* State 1 of the idle mode: counts the wait f350 down, then starts the kind's idle action animation (state 2; f350 = 0x78 for kind 0x49, else 1).
 * Per frame: f350--; when it reaches 0, sets f350 to 0x78 if f02 == 0x49 else 1, sets fAC from
 * Stg_near_action_anim(f02) and state++. */
void Stg_idle_wait(StgRec *r) {
    r->f350--;
    if (r->f350 == 0) {
        if (r->f02 == 0x49) {
            r->f350 = 0x78;
        } else {
            r->f350 = 1;
        }
        r->anim_id = Stg_near_action_anim(r->f02);
        r->state++;
    }
}

/* State 2 of the idle mode: after the countdown f350, waits for the animation's end mark (fA7 < 0): kind 0x49 then plays animation 9 (state 3), the others start over (state 0).
 * When f350 is 0, or decrementing it gives 0 (it is only decremented while nonzero), and fA7 <
 * 0: if f02 == 0x49 sets fAC = 9 and state++, else sets state = 0. */
void Stg_idle_action_end(StgRec *r) {
    if (r->f350 == 0 || --r->f350 == 0) {
        if (r->fA7 < 0) {
            if (r->f02 == 0x49) {
                r->anim_id = 9;
                r->state++;
            } else {
                r->state = 0;
            }
        }
    }
}

/* When fA7 is negative, sets state = 0.
 * State 3 of the idle mode (st08's table St08_idle_state_handlers): the copy of Stg_idle_anim_wait. */
void Stg_idle_anim_wait(StgRec *r) {
    if (r->fA7 < 0) {
        r->state = 0;
    }
}

extern u32 St08_near_mode1_state_handlers[];

/* Mode 1 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): one of the modes f0D & 7 can start an actor in (a walk along its path with turns and waits).
 * Runs the state handler of a stage record: calls the function that the table St08_near_mode1_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void Stg_near_mode1_run(StgRec *obj) {
    PS1_FN(StgFn, St08_near_mode1_state_handlers[obj->state])(obj);
}


/* State 0 of near-actor mode 1 (the table of Stg_near_mode1_run): sets up the walk leg.
 * Sets f35C = 0, f35E and f366 to f0E * 8, f44 = Stg_near_move_speed(rec, 1), f46 and f48 = 0, then
 * state++. */
void Stg_near_mode1_begin(StgRec *r) {
    r->f35C = 0;
    r->f35E = r->f366 = r->f0E * 8;
    r->vel_x = Stg_near_move_speed(r, 1);
    r->vel_y = 0;
    r->vel_z = 0;
    r->state++;
}

extern u8 St08_near_mode1_delays[][16];
extern u8 St08_near_mode1_action_choices[];
s32 Stg_near_walk_anim(u8);
extern u8 St08_near_mode1_turn_delays[];
/* State 1 of near-actor mode 1 (the table of Stg_near_mode1_run): picks the next step of the walk.
 * Picks s from St08_near_mode1_action_choices (offset f0D & 0x30, random index rand() & 0xF). Case 0: fAC =
 * Stg_near_walk_anim(f02), f44 = Stg_near_move_speed(rec, 1). Case 1: fAC = Stg_near_stand_anim(f02), row =
 * St08_near_mode1_delays[1]. Otherwise: if tail f16 equals f1E, s = 0xFF; else fAC = Stg_near_walk_anim(f02), f64
 * = (f14 != 0) ? fA : (fA + 0x800) & 0xFFF, row = St08_near_mode1_turn_delays. Then tail f8 = a random entry of
 * row (St08_near_mode1_delays[0] by default) and, unless s is 0xFF, state += s + 1. */
void Stg_near_mode1_pick(StgRec *r) {
    StgSubTail *t;
    u8 *row = St08_near_mode1_delays[0];
    u8 *idx = St08_near_mode1_action_choices + ((u8)r->f0D & 0x30);
    /* NEEDED (formlint): local `s`: u8 -> u32: 14 differing lines, size 356 -> 352 B; local `s`: u8 -> s32: 14 differing lines, size 356 -> 352 B. */
    u8 s;

    s = idx[rand() & 0xF];
    t = (StgSubTail *)&r->sub;
    switch (s) {
    case 0:
        r->anim_id = Stg_near_walk_anim(r->f02);
        r->vel_x = Stg_near_move_speed(r, 1);
        break;
    case 1:
        r->anim_id = Stg_near_stand_anim(r->f02);
        row = St08_near_mode1_delays[1];
        break;
    default:
        if (t->f16 == (s16)t->f1E) {
            s = 0xFF;
            break;
        }
        r->anim_id = Stg_near_walk_anim(r->f02);
        /* NEEDED (formlint): reread `t->fA` x2 cached in a new local of the field's own type: 19 differing lines, size 356 -> 340 B. */
        r->f64 = (t->f14 != 0) ? t->home_heading : (t->home_heading + 0x800) & 0xFFF;
        row = St08_near_mode1_turn_delays;
        break;
    }
    t->countdown = row[rand() & 0xF];
    if (s != 0xFF) {
        s32 st = r->state + 1;

        r->state = s + st;
    }
}

/* State 2 of near-actor mode 1 (the table of Stg_near_mode1_run): walks one frame of the leg.
 * Per frame: Actor_move_by_heading(rec, f44, 0, 0); then when --f35E is 0: f64 = (f35C != 0 ? f0F & 0xF
 * : f0F >> 4) << 8 and state = 5; else when --f350 is 0: state = 1; else when Stg_player_in_front_box(rec,
 * 0x40, 0x64) is nonzero: fAC = Stg_near_stand_anim(f02), f350 = 0x3C, state = 9. */
void Stg_near_mode1_walk(StgRec *r) {
    Actor_move_by_heading((u8 *)r, r->vel_x, 0, 0);
    if (--r->f35E == 0) {
        /* NEEDED (formlint): reread `r->f0F` x2 cached in a new local of the field's own type: 12 differing lines, size 228 -> 216 B. */
        r->f64 = ((r->f35C != 0) ? ((u8)r->f0F & 0xF) : ((u8)r->f0F >> 4)) << 8;
        r->state = 5;
    } else if (--r->f350 == 0) {
        r->state = 1;
    } else if (Stg_player_in_front_box(r, 0x40, 0x64) != 0) {
        r->anim_id = Stg_near_stand_anim(r->f02);
        r->f350 = 0x3C;
        r->state = 9;
    }
}

/* State 3 of near-actor mode 1 (the table of Stg_near_mode1_run); the same code is Stg_near_mode2_wait and Stg_wander_wait.
 * Countdown step: decrements the halfword at offset 0x350 of a stage record and, when it reaches zero, sets the record's state byte (offset 0x0A) to 1. */
void Stg_near_mode1_wait(StgRec *hdr) {
    u8 *obj = (u8 *)hdr;
    /* PS1-layout: keep the countdown raw: lhu +0x350, while StgRec.f350 is s16. */
    if (--*(s16 *)(obj + 0x350) == 0) {
        hdr->state = 1;
    }
}

s32 Bearing_step_toward_angle(s32, s32, s32);

/* State 4 of near-actor mode 1 (the table of Stg_near_mode1_run): turns to walk the leg back.
 * Turn step: delta = Bearing_step_toward_angle(f64, f56, 0x40); when it is 0: state = 1, f35C = 1 - f35C,
 * f35E = f366 - f35E. Always f56 = (f56 + delta) & 0xFFF. */
void Stg_near_mode1_turn_around(StgRec *r) {
    s16 delta;

    delta = Bearing_step_toward_angle(r->f64, r->f56, 0x40);
    if (delta == 0) {
        r->state = 1;
        r->f35C = 1 - r->f35C;
        r->f35E = r->f366 - r->f35E;
    }
    r->f56 = (r->f56 + delta) & 0xFFF;
}

/* State 5 of near-actor mode 1 (the table of Stg_near_mode1_run): turns to the heading at the end of the leg.
 * Turn step: delta = Bearing_step_toward_angle(f64, f56, 0x40); when it is 0: f350 = 0x14, fAC =
 * Stg_near_stand_anim(f02), state++. Always f56 = (f56 + delta) & 0xFFF. */
void Stg_near_mode1_leg_end_turn(StgRec *r) {
    s16 delta = Bearing_step_toward_angle(r->f64, r->f56, 0x40);

    if (delta == 0) {
        r->f350 = 0x14;
        r->anim_id = Stg_near_stand_anim(r->f02);
        r->state++;
    }
    r->f56 = (r->f56 + delta) & 0xFFF;
}


/* State 6 of near-actor mode 1 (the table of Stg_near_mode1_run): starts the action at the end of the leg.
 * Per frame: f350--; when it reaches 0, fAC = Stg_near_action_anim(f02), f350 = 0x46 and state++. */
void Stg_near_mode1_action_start(StgRec *r) {
    r->f350--;
    if (r->f350 == 0) {
        r->anim_id = Stg_near_action_anim(r->f02);
        r->f350 = 0x46;
        r->state++;
    }
}

/* State 7 of near-actor mode 1 (the table of Stg_near_mode1_run): waits out the action, then heads back along the leg.
 * When fA7 < 0 and f02 != 0x49, fAC = Stg_near_stand_anim(f02). Then when --tail f8 is 0: if f02 ==
 * 0x49, fAC = 9 and state = 10; else fAC = Stg_near_walk_anim(f02) and state++; then f64 = (f14 != 0)
 * ? fA : (fA + 0x800) & 0xFFF and f16 = f1E. */
void Stg_near_mode1_action_wait(StgRec *r) {
    StgSubTail *t = (StgSubTail *)&r->sub;

    if (r->fA7 < 0 && r->f02 != 0x49) {
        r->anim_id = Stg_near_stand_anim(r->f02);
    }
    if (--t->countdown == 0) {
        if (r->f02 == 0x49) {
            r->anim_id = 9;
            r->state = 10;
        } else {
            r->anim_id = Stg_near_walk_anim(r->f02);
            r->state++;
        }
        /* NEEDED (formlint): reread `t->fA` x2 cached in a new local of the field's own type: 12 differing lines, size 232 -> 216 B. */
        r->f64 = (t->f14 != 0) ? t->home_heading : (t->home_heading + 0x800) & 0xFFF;
        t->f16 = t->f1E;
    }
}

/* State 8 of near-actor mode 1 (the table of Stg_near_mode1_run): turns to the leg heading, back at the start when the leg is done.
 * Turn step: f56 = (f56 + Bearing_step_toward_angle(f64, f56, 0x40)) & 0xFFF. When that delta was 0: state =
 * 1; when f35C is nonzero, copies f354 to pos, syncs the fix words to pos << 16 and sets f56 =
 * f352; then f35C = 1 - f35C. */
void Stg_near_mode1_turn_home(StgRec *r) {
    StgMove *m = (StgMove *)r;
    /* NEEDED (formlint): local `delta`: s16 -> s32: 1 differing line, size 188 -> 184 B. */
    s16 delta = Bearing_step_toward_angle(r->f64, r->f56, 0x40);

    r->f56 = (r->f56 + delta) & 0xFFF;
    if (delta == 0) {
        r->state = 1;
        if (r->f35C != 0) {
            r->pos = r->f354;
            m->fix.x = (s32)((u32)m->pos.x << 16);
            m->fix.y = (s32)((u32)m->pos.y << 16);
            m->fix.z = (s32)((u32)m->pos.z << 16);
            r->f56 = r->f352;
        }
        r->f35C = 1 - r->f35C;
    }
}

/* State 9 of near-actor mode 1 (the table of Stg_near_mode1_run): waits while the player blocks the way.
 * Per frame: when --f350 is 0: if Stg_player_in_front_box(rec, 0x40, 0x64) is nonzero, then either f350 =
 * 0x3C (f35E >= f366 - 5) or fAC = Stg_near_walk_anim(f02), state = 4 and f64 = (f56 + 0x800) &
 * 0xFFF; if it is zero, state = 1. */
void Stg_near_mode1_blocked_wait(StgRec *r) {
    if (--r->f350 == 0) {
        if (Stg_player_in_front_box(r, 0x40, 0x64)) {
            if (r->f35E >= r->f366 - 5) {
                r->f350 = 0x3C;
            } else {
                r->anim_id = Stg_near_walk_anim(r->f02);
                r->state = 4;
                r->f64 = (r->f56 + 0x800) & 0xFFF;
            }
        } else {
            r->state = 1;
        }
    }
}


/* State 10 of near-actor mode 1 (the table of Stg_near_mode1_run): waits for the animation to end.
 * When fA7 < 0: state = 8 and fAC = Stg_near_walk_anim(f02). */
void Stg_near_mode1_anim_wait(StgRec *r) {
    if (r->fA7 < 0) {
        r->state = 8;
        r->anim_id = Stg_near_walk_anim(r->f02);
    }
}

extern u32 St08_near_mode2_state_handlers[];

/* Mode 2 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): one of the modes f0D & 7 can start an actor in (a walk to and fro; the meaning of its tail flags is not read).
 * Runs the state handler of a stage record: calls the function that the table St08_near_mode2_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void Stg_near_mode2_run(StgRec *obj) {
    PS1_FN(StgFn, St08_near_mode2_state_handlers[obj->state])(obj);
}

/* State 0 of near-actor mode 2 (the table of Stg_near_mode2_run): sets up the to-and-fro walk.
 * Sets f35C, f35E, f362, f46 and f48 to 0, f366 and f360 to f0E << 3, and state++. */
void Stg_near_mode2_begin(StgRec *r) {
    u32 state = r->state;
    u32 e = r->f0E;
    s32 v;
    r->f35C = 0;
    r->f35E = 0;
    r->f362 = 0;
    r->vel_y = 0;
    r->vel_z = 0;
    state++;
    v = e << 3;
    r->f366 = v;
    r->f360 = v;
    r->state = state;
}

extern u8 St08_near_mode2_delays[][16];
extern u8 St08_near_mode2_action_choices[];
/* State 1 of near-actor mode 2 (the table of Stg_near_mode2_run): picks the next step of the walk.
 * Chooses a random row, advances the actor state and selects its animation/speed.
 * The row supplies a second random value for the tail countdown; mask 0x08
 * selects the fixed animation. Actor identity and row meanings remain unknown. */
/* FAKEMATCH(countdown-row): the countdowns row pointer is formed before rand() and read once after it (refused 2026-11-07) */
void Stg_near_mode2_pick(StgRec *rec) {
    /* Two distinct tail fields: f16 selects the state step; f8 receives the delay.
     * The typed pointer therefore has two honest uses across calls (D7 ruling). */
    StgSubTail *tail;
    u8 *delay_row = St08_near_mode2_delays[0];
    s32 choice = St08_near_mode2_action_choices[rand() & 0xF];

    tail = (StgSubTail *)((u8 *)rec + 0x348); /* PS1-layout */
    switch (choice) {
    case 0:
        if (tail->f16 == 0) {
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
        delay_row = St08_near_mode2_delays[0];
        break;
    case 1:
        rec->anim_id = Stg_near_stand_anim(rec->f02);
        delay_row = St08_near_mode2_delays[1];
        rec->state += 3;
        break;
    case 2:
        rec->anim_id = Stg_near_walk_anim(rec->f02);
        delay_row = St08_near_mode2_delays[2];
        rec->f364 = (rec->f56 + 0x800) & 0xFFF;
        rec->state += 4;
        break;
    }
    tail->countdown = delay_row[rand() & 0xF];
}

/* State 2 of near-actor mode 2 (the table of Stg_near_mode2_run): walks one frame of the to-and-fro leg.
 * When f362 is 0 and f35C is 0 with f360 == f366, restores f56 from f352 and pos from f354 and
 * syncs f1C, f20 and f24 to pos << 16; when f362 is 0 otherwise, skips to the step. When f362 is
 * nonzero, f14 == 0 and f18 == 1: f56 = (fA + 0x800) & 0xFFF, pos from the tail at +0xC, same
 * sync. Then Actor_move_by_heading(rec, f44, 0, 0) and --f18: at 0, f64 = (f56 + 0x800) & 0xFFF, f16 = 1
 * - f16, state = 1; else --f8: at 0 state = 1, else when Stg_player_in_front_box(rec, 0x40, 0x64) is
 * nonzero it sets fAC = Stg_near_stand_anim(f02), f8 = 0x3C, state = 6. */
void Stg_near_mode2_walk(StgRec *r) {
    StgSubTail *tail;

    tail = (StgSubTail *)((u8 *)r + 0x348); /* PS1-layout: the tail of the record from +0x348 */
    if (r->f362 == 0) {
        if ((r->f35C == 0) && (r->f360 == r->f366)) {
            r->f56 = r->f352;
            r->pos = r->f354;
            goto snap;
        }
        /* codegen: the original reloads f362 through the tail pointer (+0x1A, same halfword as arg0->f362, so this is always true here); arg0->f362 compiles
         * differently (StgSubTail now declares f1A at +0x1A; raw tail + 0x1A form kept as-is) */
        if (*(s16 *)((u8 *)tail + 0x1A) == 0) { /* PS1-layout */
            goto step;
        }
    }
    if (tail->f14 == 0) {
        if (tail->f18 == 1) {
            r->f56 = (tail->home_heading + 0x800) & 0xFFF;
            r->pos = *(StgPos *)((u8 *)tail + 0xC); /* PS1-layout */
snap:
            r->f1C = (s32)((u32)(s32)r->pos.x << 16);
            r->f20 = (u32)(s32)r->pos.y << 16; /* the position's y, between x and z */
            r->f24 = (u32)(s32)r->pos.z << 16;
        }
    }
step:
    Actor_move_by_heading((u8 *)r, r->vel_x, 0, 0);
    tail->f18--;
    if (tail->f18 == 0) {
        r->f64 = (r->f56 + 0x800) & 0xFFF;
        tail->f16 = 1 - tail->f16;
        r->state = 1;
    } else {
        tail->countdown--;
        if (tail->countdown == 0) {
            r->state = 1;
        } else if (Stg_player_in_front_box(r, 0x40, 0x64)) {
            r->anim_id = Stg_near_stand_anim(r->f02);
            tail->countdown = 0x3C;
            r->state = 6;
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
    u8 *obj = (u8 *)hdr;
    /* PS1-layout: keep the countdown raw: lhu +0x350, while StgRec.f350 is s16. */
    if (--*(s16 *)(obj + 0x350) == 0) {
        hdr->state = 1;
    }
}

/* State 5 of near-actor mode 2 (the table of Stg_near_mode2_run): turns to walk the leg back.
 * Turn step: delta = Bearing_step_toward_angle(f364, f56, f350). When (s16)delta is 0: f35C = 1 - f35C if
 * f35E is nonzero, state = 1, f362 = 1 - f362, f360 = f366 - f360 + 1. Always f56 = (f56 +
 * (s16)delta) & 0xFFF. */
void Stg_near_mode2_turn_around(StgRec *r) {
    s32 delta = Bearing_step_toward_angle(r->f364, r->f56, r->f350);

    if ((s16)delta == 0) {
        if (r->f35E != 0) {
            r->f35C = 1 - r->f35C;
        }
        r->state = 1;
        r->f362 = 1 - r->f362;
        r->f360 = r->f366 - r->f360 + 1;
    }
    r->f56 = (r->f56 + (s16)delta) & 0xFFF;
}

/* State 6 of near-actor mode 2 (the table of Stg_near_mode2_run): waits while the player blocks the way.
 * Per frame: when --f350 is 0: if Stg_player_in_front_box(rec, 0x40, 0x64) is nonzero, fAC =
 * Stg_near_walk_anim(f02), f350 = 0x64, state = 5 and f364 = (f56 + 0x800) & 0xFFF; otherwise state =
 * 1. */
void Stg_near_mode2_blocked_wait(StgRec *r) {
    if (--r->f350 == 0) {
        if (Stg_player_in_front_box(r, 0x40, 0x64)) {
            r->anim_id = Stg_near_walk_anim(r->f02);
            r->f350 = 0x64;
            r->state = 5;
            r->f364 = (r->f56 + 0x800) & 0xFFF;
        } else {
            r->state = 1;
        }
    }
}

extern u32 St08_wander_state_handlers[];

/* Mode 3 of a near actor (the mode table of Stg_near_actor_step): wanders around its home position inside a box.
 * Runs the state handler of a stage record: calls the function that the table St08_wander_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void Stg_wander_run(StgRec *obj) {
    PS1_FN(StgFn, St08_wander_state_handlers[obj->state])(obj);
}

/* State 0 of the wander mode: the walk speed and the home box size (f35C = f0E * 16, f35E = f0F * 16), then state 1 (Stg_wander_pick).
 * Sets f44 = Stg_near_move_speed(rec, 1), f46 and f48 = 0, f35C = f0E * 0x10, f35E = f0F * 0x10, and
 * state++. */
void Stg_wander_init(StgRec *r) {
    r->vel_x = Stg_near_move_speed(r, 1);
    r->vel_y = 0;
    r->vel_z = 0;
    r->f35C = r->f0E * 0x10;
    r->f35E = r->f0F * 0x10;
    r->state++;
}

/* The tail at 0x348 of the record as func_8010E73C sees it (PS1-layout: offsets from 0x348 in the comments): the home position at +0xC (StgRec f354) and the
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
extern u8 St08_wander_kind_2A_action_choices[];
extern u8 St08_wander_kind_2A_fast_walk_choices[];
extern u8 St08_wander_action_choices[];
extern u8 St08_wander_fast_walk_choices[];
extern u8 St08_wander_delays[];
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
        row = St08_wander_kind_2A_action_choices;
        away = St08_wander_kind_2A_fast_walk_choices;
        pause_row = St08_wander_delays; /* set in each arm: cc1 cross-jumps the two loads to the join, before rand() (one assignment after the if is scheduled after the call) */
    } else {
        row = St08_wander_action_choices;
        away = St08_wander_fast_walk_choices;
        pause_row = St08_wander_delays;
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
 * When Stg_player_in_front_box(rec, 0x40, 0x64) is nonzero (low byte): if f02 == 0x2A saves state in f360
 * and fAC in f362 and sets state = 6, else sets state = 1; then returns. Otherwise calls
 * Actor_move_by_heading(rec, f44, 0, 0), then limits pos.x to f354.x +/- f35C and pos.z to the halfword
 * at +0x358 +/- f35E; an x overshoot sets state = 5, f366 = 2, f64 = 0x1000 - f56 and f350 +=
 * 0xA, a z overshoot sets state = 5, f64 = (0x800 - f56) & 0xFFF, f1E = 2 and f350 += 0xA. Then
 * syncs f1C, f20 and f24 to pos << 16 and sets state = 1 when --f350 is 0. */
void Stg_wander_walk(StgRec *r) {
    StgSubTail *t = (StgSubTail *)((u8 *)r + 0x348); /* PS1-layout */
    /* matching form: separate locals per axis, and the clamp arm written twice (cc1 would otherwise share it and change the registers) */
    s16 lo;
    s16 half;
    s32 cur;
    /* NEEDED (formlint): local `lo2`: s16 -> s32: 18 differing lines, size 416 -> 412 B. */
    s16 lo2;
    /* NEEDED (formlint): local `half2`: s16 -> s32: 17 differing lines, size 416 -> 412 B. */
    s16 half2;
    s32 cur2;

    if (Stg_player_in_front_box(r, 0x40, 0x64)) {
        if (r->f02 == 0x2A) {
            u32 old = r->state;

            r->state = 6;
            r->f360 = old;
            /* NEEDED (formlint): cast `(u8)` removed: 10 differing lines, size 416 -> 424 B. */
            r->f362 = (u8)r->anim_id;
            return;
        }
        r->state = 1;
        return;
    }
    Actor_move_by_heading((u8 *)r, r->vel_x, 0, 0);
    lo = r->f354.x;
    half = r->f35C;
    cur = r->pos.x;
    if ((lo + half) < cur) {
        r->pos.x = lo + half;
        r->state = 5;
        r->f366 = 2;
        /* NEEDED (formlint): reread `r->f56` x4 cached in a new local of the field's own type: 11 differing lines, size 416 -> 412 B. */
        r->f64 = 0x1000 - r->f56;
        r->f350 = r->f350 + 0xA;
    } else if (cur < (lo - half)) {
        r->pos.x = lo - half;
        r->state = 5;
        r->f366 = 2;
        r->f64 = 0x1000 - r->f56;
        r->f350 = r->f350 + 0xA;
    }
    lo2 = t->centre_z;
    half2 = t->f16;
    cur2 = r->pos.z;
    if ((lo2 + half2) < cur2) {
        r->pos.z = lo2 + half2;
        r->state = 5;
        r->f64 = (0x800 - r->f56) & 0xFFF;
        t->f1E = 2;
        t->countdown = t->countdown + 0xA;
    } else if (cur2 < (lo2 - half2)) {
        r->pos.z = lo2 - half2;
        r->state = 5;
        r->f64 = (0x800 - r->f56) & 0xFFF;
        t->f1E = 2;
        t->countdown = t->countdown + 0xA;
    }
    r->f1C = (s32)((u32)(s32)r->pos.x << 16);
    r->f20 = (u32)(s32)r->pos.y << 16;
    r->f24 = (u32)(s32)r->pos.z << 16;
    if (--t->countdown == 0) {
        r->state = 1;
    }
}

/* State 3 of the wander mode (the table of Stg_wander_run); the same code as Stg_near_mode1_wait.
 * Countdown step: decrements the halfword at offset 0x350 of a stage record and, when it reaches zero, sets the record's state byte (offset 0x0A) to 1. */
void Stg_wander_wait(StgRec *hdr) {
    u8 *obj = (u8 *)hdr;
    /* PS1-layout: keep the countdown raw: lhu +0x350, while StgRec.f350 is s16. */
    if (--*(s16 *)(obj + 0x350) == 0) {
        hdr->state = 1;
    }
}

/* State 4 of the wander mode: walks in a circle (heading + 0x80 a frame) until the countdown f350 ends; a player in front starts the turn away (state 6).
 * When Stg_player_in_front_box(rec, 0x40, 0x64) is nonzero: f360 = state, f362 = fAC (low byte), state =
 * 6, fAC = Stg_near_stand_anim(f02). Otherwise: state = 1 when --f350 is 0, then Actor_move_by_heading(rec,
 * f44, 0, 0) and f56 = (f56 + 0x80) & 0xFFF. */
void Stg_wander_circle(StgRec *r) {
    if (Stg_player_in_front_box(r, 0x40, 0x64)) {
        r->f360 = r->state;
        /* NEEDED (formlint): cast `(u8)` removed: 9 differing lines, size 168 -> 176 B. */
        r->f362 = (u8)r->anim_id;
        r->state = 6;
        r->anim_id = Stg_near_stand_anim(r->f02);
    } else {
        if (--r->f350 == 0) {
            r->state = 1;
        }
        Actor_move_by_heading((u8 *)r, r->vel_x, 0, 0);
        r->f56 = (r->f56 + 0x80) & 0xFFF;
    }
}

s32 Bearing_step_toward_angle(s32, s32, s32);

/* State 5 of the wander mode: turns the heading toward f64 by the step Bearing_step_toward_angle(f64, f56, 0x40) returns; once there, the state f366 (1, or 2 back to the walk).
 * Turn step: delta = Bearing_step_toward_angle(f64, f56, 0x40); when it is 0, state = f366. Always f56 =
 * (f56 + delta) & 0xFFF. */
void Stg_wander_turn(StgRec *r) {
    s16 delta;

    delta = Bearing_step_toward_angle(r->f64, r->f56, 0x40);
    if (delta == 0) {
        r->state = r->f366;
    }
    r->f56 = (r->f56 + delta) & 0xFFF;
}

/* State 6 of the wander mode (the player stood in front): f64 = the heading + 0x800, the walk animation, then the turn (state 5) and back to state 1.
 * Sets f64 = (f56 + 0x800) & 0xFFF, fAC = Stg_near_walk_anim(f02), f366 = 1 and state = 5. */
void Stg_wander_turn_away(StgRec *r) {
    r->f64 = (r->f56 + 0x800) & 0xFFF;
    r->anim_id = Stg_near_walk_anim(r->f02);
    r->f366 = 1;
    r->state = 5;
}

extern u32 St08_near_mode4_step_handlers[];

/* Mode 4 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): its state table starts with a turn to face the player.
 * Runs the state handler of a stage record: calls the function that the table St08_near_mode4_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode4_run(StgRec *obj) {
    PS1_FN(StgFn, St08_near_mode4_step_handlers[obj->sub.cnt])(obj);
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
 * Per frame: f56 = (f56 + (s16)Bearing_step_yaw(pos, Player_work_pos, f56, sub.f6)) & 0xFFF. When fA7 <
 * 0: fAC = Stg_near_stand_anim(f02) and sub.cnt--. When D_800987B0[0] is 0: sub.cnt = 3, clears mask
 * 0x0004 of sub.flags and fAC = Stg_near_stand_anim(f02). */
void Stg_near_mode4_face_anim_wait(StgRec *r) {
    r->f56 = (r->f56 + Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)Player_work_pos, r->f56, r->sub.f6)) & 0xFFF;
    if (r->fA7 < 0) {
        r->anim_id = Stg_near_stand_anim(r->f02);
        r->sub.cnt--;
    }
    if (D_800987B0[0] == 0) {
        r->sub.cnt = 3;
        r->sub.flags &= 0xFFFB;
        r->anim_id = Stg_near_stand_anim(r->f02);
    }
}

/* The early-end test of the face-the-player routine's last state (Stg_near_mode4_face_end and its mode 5 twin).
 * Returns 1 when sub.f2 is 1 and state is 4, 5 or 8, or when sub.f2 is 3 and state is 4 or 5;
 * otherwise returns 0. */
u8 Stg_near_face_skip_turn_back(StgRec *r) {
    s32 s;

    switch (r->sub.f2) {
    case 1:
        s = r->state;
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
        s = r->state;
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

u8 Stg_near_face_skip_turn_back(StgRec *r);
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

extern u32 St08_near_mode5_step_handlers[];

/* Mode 5 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): its state table starts with a turn to face the player.
 * Runs the state handler of a stage record: calls the function that the table St08_near_mode5_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode5_run(StgRec *obj) {
    PS1_FN(StgFn, St08_near_mode5_step_handlers[obj->sub.cnt])(obj);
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

extern u32 St08_near_mode6_step_handlers[];

/* Mode 6 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): the mode Stg_near_selected_mode_set picks for kind 0x34 when the player selects the actor.
 * Runs the state handler of a stage record: calls the function that the table St08_near_mode6_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode6_run(StgRec *obj) {
    PS1_FN(StgFn, St08_near_mode6_step_handlers[obj->sub.cnt])(obj);
}

/* State 0 of near-actor mode 6 (kind 0x34 when selected): a player in front gets the face-the-player states 1..3 (message f0C), else states 4..5 (f0C + 1).
 * Sets sub.f4 = f56 and sub.f2 = fAC. When Stg_player_in_front_box(rec, 0xFA, 0xC8) is nonzero: fAC =
 * Stg_near_stand_anim(f02), sub.f6 = abs of the s16 Bearing_step_yaw(pos, player + 0x14, f56, 0x800) >>
 * 3, sub.cnt++, count = f0C. Otherwise: g = (s16)Bearing_step_yaw(..., 0x20) > 0, sub.f6 = g, fAC =
 * 3 if g else 4, sub.cnt = 4, count = f0C + 1. Then calls Player_post_request(pos, 0, 0, count). */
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
 * When D_800987B0[0] is 0: clears mask 0x0004 of sub.flags, sets fAC = 5 if sub.f6 is nonzero
 * else 6, and sub.cnt++. */
void Stg_near_mode6_behind_wait(StgRec *r) {
    StgSub *s = &r->sub;

    if (D_800987B0[0] == 0) {
        s->flags &= 0xFFFB;
        if (s->f6 != 0) {
            r->anim_id = 5;
        } else {
            r->anim_id = 6;
        }
        s->cnt++;
    }
}


/* State 5 of near-actor mode 6: when the animation ends, restores the saved animation and hands the actor back to its mode f0D & 7.
 * When fA7 < 0: sets fAC = Stg_near_stand_anim(f02) and then overwrites it with sub.f2, sets mask
 * 0x0002 of sub.flags and f09 = f0D & 7. */
void Stg_near_mode6_behind_end(StgRec *r) {
    if (r->fA7 < 0) {
        r->anim_id = Stg_near_stand_anim(r->f02);
        r->anim_id = r->sub.f2;
        r->sub.flags |= 2;
        r->f09 = r->f0D & 7;
    }
}

extern u32 St08_near_mode7_step_handlers[];

/* Mode 7 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): the mode Stg_near_selected_mode_set picks for kind 0x11 when the player selects the actor.
 * Runs the state handler of a stage record: calls the function that the table St08_near_mode7_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode7_run(StgRec *obj) {
    PS1_FN(StgFn, St08_near_mode7_step_handlers[obj->sub.cnt])(obj);
}

void Camera_move_start_scene_hold(s32 *, s32, s32, s32);
s32 Bearing_between_svec(SVECTOR *a, SVECTOR *b);
extern s32 D_800A396C;
/* State 0 of near-actor mode 7 (kind 0x11 when selected): player byte +9 = 0x10 and flag 2 off, the scene camera on the actor, the turn to face the player.
 * Sets sub.f4 = f56 and sub.f2 = fAC, D_800B51B9 = 0x10, D_800B51BA = 0 and clears mask 0x02 of
 * the player's f00. Calls Camera_move_start_scene_hold with the point (pos.x, pos.y - 0x30,
 * pos.z), then sets fAC = Stg_near_stand_anim(f02), sub.f6 = the s16 bearing Bearing_step_yaw(pos, player
 * pos, f56, 0x800) shifted right by 3 (negated first when negative), and sub.cnt++. */
void Stg_near_mode7_camera_begin(StgRec *r) {
    s32 v[4]; /* Camera_move_start_scene_hold passes it on to a copy of four words */
    SVECTOR from;
    PL_WORK *pl = (PL_WORK *)Player_work;
    StgSub *sub;

    r->sub.f4 = r->f56;
    r->sub.f2 = r->anim_id;
    D_800B51B9 = 0x10;
    D_800B51BA = 0;
    pl->f00 &= 0xFD;
    from = *(SVECTOR *)&r->pos;
    v[0] = r->pos.x;
    v[1] = r->pos.y - 0x30;
    v[2] = r->pos.z;
    PS1_RESIDUE(v[3]); /* the fourth word is stack residue on the PS1; the copy reads it, so it is zero on the host */
    Camera_move_start_scene_hold(v, 0x100, Bearing_between_svec(&from, (SVECTOR *)&pl->pos), D_800A396C + 0x6C);
    r->anim_id = Stg_near_stand_anim(r->f02);
    sub = &r->sub;
    /* Matching form: repeat the bearing call in each arm, as in the original; do not cache the sign-test result. */
    sub->f6 = ((s16)Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)&pl->pos, r->f56, 0x800) < 0)
                  ? ((u32)-(s16)Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)&pl->pos, r->f56, 0x800) >> 3)
                  : ((s16)Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)&pl->pos, r->f56, 0x800) >> 3); /* matching: the (s16) cast of the turn (without it 6 differing lines, 352 -> 344 B) */
    sub->cnt++;
}

void Player_post_request(s32, s32, s32, s32);
/* State 1 of near-actor mode 7: once Camera_is_blending is 0, posts request 0xD (f0C) and goes on; faces the player meanwhile.
 * When Camera_is_blending() is 0: Player_post_request(pos, 0xD, 0, f0C) and sub.cnt++. Always f56 = (f56 +
 * (s16)Bearing_step_yaw(pos, player pos, f56, sub.f6)) & 0xFFF. */
void Stg_near_mode7_request_post(StgRec *r) {
    PL_WORK *pl = (PL_WORK *)Player_work;

    if (Camera_is_blending() == 0) {
        Player_post_request((s32)PS1_A(&r->pos), 0xD, 0, (u8)r->f0C);
        r->sub.cnt++;
    }
    r->f56 = (r->f56 +  Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)&pl->pos, r->f56, r->sub.f6)) & 0xFFF;
}

s32 Camera_move_end_scene_restore(void);
/* State 2 of near-actor mode 7: faces the player; request done: camera back and state 4; main state 6 entered: state 3.
 * Always f56 = (f56 + Bearing_step_yaw(pos, Player_work_pos, f56, sub.f6)) & 0xFFF. Then when
 * D_800987B0[0] is 0: clears mask 0x0004 of sub.flags, sub.cnt += 2, fAC = Stg_near_stand_anim(f02)
 * and Camera_move_end_scene_restore(); else when Game_work is 6, sub.cnt++. */
void Stg_near_mode7_face_track(StgRec *r) {
    r->f56 = (r->f56 + Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)Player_work_pos, r->f56, r->sub.f6)) & 0xFFF;
    if (D_800987B0[0] == 0) {
        r->sub.flags &= 0xFFFB;
        r->sub.cnt += 2;
        r->anim_id = Stg_near_stand_anim(r->f02);
        Camera_move_end_scene_restore();
    } else if (Game_work[0] == 6) {
        r->sub.cnt++;
    }
}

/* State 3 of near-actor mode 7: waits for main state 3 (Game_play_state) to come back, stops the texts and goes back to state 2.
 * When Game_work is 3: Moji_work_stop_all(), Moji_start_stage_message(0, 0xDC) and sub.cnt--. */
void Stg_near_mode7_play_wait(StgRec *r) {
    if (Game_work[0] == 3) {
        Moji_work_stop_all();
        Moji_start_stage_message(0, 0xDC);
        r->sub.cnt--;
    }
}

extern u8 D_800B51B9;
extern u8 D_800B51BA;
/* State 4 of near-actor mode 7: turns back to the saved heading; then clears player byte +9, sets its flag 2 and hands the actor back to its mode f0D & 7.
 * Turn step: delta = Bearing_step_toward_angle(sub.f4, f56, sub.f6). When (s16)delta is 0 or mask 0x80 of
 * f0D is set, and Camera_is_blending() is 0: D_800B51B9 = 0, D_800B51BA = 0, sets mask 0x02 of the
 * player's f00, fAC = sub.f2, sets mask 0x02 of sub.flags and f09 = f0D & 7. Always f56 = (f56 +
 * (s16)delta) & 0xFFF. */
void Stg_near_mode7_face_end(StgRec *r) {
    StgSub *sub = &r->sub;
    PL_WORK *pl = (PL_WORK *)Player_work;
    s32 delta = Bearing_step_toward_angle(sub->f4, r->f56, sub->f6);

    if ((s16)delta == 0 || ((u8)r->f0D & 0x80)) {
        if (Camera_is_blending() == 0) {
            D_800B51B9 = 0;
            D_800B51BA = 0;
            pl->f00 |= 2;
            r->anim_id = sub->f2;
            sub->flags |= 2;
            r->f09 = (u8)r->f0D & 7;
        }
    }
    r->f56 = (r->f56 + (s16)delta) & 0xFFF;
}

extern u32 St08_near_mode8_step_handlers[];

/* Mode 8 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): the mode Stg_near_selected_mode_set picks for kind 0x49 when the player selects the actor.
 * Runs the state handler of a stage record: calls the function that the table St08_near_mode8_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode8_run(StgRec *obj) {
    PS1_FN(StgFn, St08_near_mode8_step_handlers[obj->sub.cnt])(obj);
}

/* State 0 of near-actor mode 8 (kind 0x49 when selected): animation 8, saves heading and animation, starts the turn to face the player (request f0C).
 * Sets fAC = 8, sub.cnt++, sub.f4 = f56 and sub.f2 = the old fAC. Sets sub.f6 to the s16 bearing
 * Bearing_step_yaw(pos, Player_work_pos, f56, 0x800) shifted right by 3 (negated first when negative),
 * then calls Player_post_request(pos, 0, 0, f0C). */
void Stg_near_mode8_face_begin(StgRec *r) {
    StgSub *sub;
    u8 old = r->anim_id;

    r->anim_id = 8;
    r->sub.cnt++;
    r->sub.f4 = r->f56;
    r->sub.f2 = old;
    sub = &r->sub;
    sub->f6 = ((s16)Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)Player_work_pos, r->f56, 0x800) < 0) ? ((u32)-(s16)Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)Player_work_pos, r->f56, 0x800) >> 3)
                                                              : ((s16)Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)Player_work_pos, r->f56, 0x800) >> 3);
    Player_post_request((s32)PS1_A(&r->pos), 0, 0, (u8)r->f0C);
}

/* State 1 of near-actor mode 8: faces the player until the posted request (D_800987B0) ends, then animation 9.
 * Always f56 = (f56 + Bearing_step_yaw(pos, Player_work_pos, f56, sub.f6)) & 0xFFF. When D_800987B0[0]
 * is 0: fAC = 9, clears mask 0x0004 of sub.flags and sub.cnt++. */
void Stg_near_mode8_face_track(StgRec *r) {
    r->f56 = (r->f56 + Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)Player_work_pos, r->f56, r->sub.f6)) & 0xFFF;
    if (D_800987B0[0] == 0) {
        r->anim_id = 9;
        r->sub.flags &= 0xFFFB;
        r->sub.cnt++;
    }
}

/* State 2 of near-actor mode 8: turns back to the saved heading; with the animation ended, restores it and hands the actor back to its mode f0D & 7.
 * Turn step: delta = Bearing_step_toward_angle(sub.f4, f56, sub.f6). When fA7 is negative and (s16)delta is
 * 0: fAC = sub.f2 (Stg_near_stand_anim(f02) is stored first and overwritten), sets mask 0x02 of
 * sub.flags and f09 = f0D & 7. Always f56 = (f56 + (s16)delta) & 0xFFF. */
void Stg_near_mode8_face_end(StgRec *r) {
    s32 delta = Bearing_step_toward_angle(r->sub.f4, r->f56, r->sub.f6);

    if (r->fA7 < 0 && (s16)delta == 0) {
        r->anim_id = Stg_near_stand_anim(r->f02);
        r->anim_id = r->sub.f2;
        r->sub.flags |= 2;
        r->f09 = r->f0D & 7;
    }
    r->f56 = (r->f56 + (s16)delta) & 0xFFF;
}

extern u32 D_800B5334;

/* Called by Stg_near_actor_step when the sub-record's flag 2 is set: switches the actor the player has selected to its mode for the kind.
 * When the record at D_800B5334 is this record: sets its f09 to 6 if f02 is 0x34, 7 if 0x11, 8
 * if 0x49, else 4; then sub.cnt = 0 and sub.flags = (sub.flags | 4) & 0xFFFD. */
void Stg_near_selected_mode_set(StgRec *r) {
    StgRec *obj;
    StgSub *sub; __typeof__(obj->f02) _fl1;

    obj = PS1_P(StgRec, D_800B5334);
    sub = &r->sub;
    if (obj == r) {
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
 * Switch on the low byte of v: returns 0 for 0, 0x39 and 0x50; 1 for 0x11; 9 for 0x2A;
 * (rand() & 1) | 8 for 0x53; otherwise 8. */
s32 Stg_near_action_anim(s32 v) {
    switch (v & 0xFF) {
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
 * Returns 0 when v is 0x39, 0x4C or 0x4D, otherwise 1. */
s32 Stg_near_walk_anim(u8 v) {
    switch (v) {
    case 0x39:
    case 0x4C:
    case 0x4D:
        return 0;
    }
    return 1;
}

extern u8 St08_near_walk_speeds[];

/* The move speed of a near actor (stored in f44): sel 1 the kind's walk speed from its byte table, else a run speed by kind (0x40, 0x140 or 0x180).
 * When the low byte of mode is 1, returns St08_near_walk_speeds[f02]. Otherwise returns 0x40 when f02 is
 * 0x2A, 0x140 when f02 is 5, else 0x180. */
s16 Stg_near_move_speed(StgRec *r, s32 mode) {
    if ((u8)mode != 1) {
        /* NEEDED (formlint): reread `r->f02` x3 cached in a new local of the field's own type: 5 differing lines. */
        if (r->f02 == 0x2A) {
            return 0x40;
        }
        if (r->f02 == 5) {
            return 0x140;
        }
        return 0x180;
    }
    return St08_near_walk_speeds[r->f02];
}

/* Whether the player is within a box in front of the object: the centre is the object's x and z (+0x14, +0x18) displaced by about `ahead` position units along its heading f56
 * (the `<< 4` only adapts the scale of Offset_rotate_y, which takes the offset as a fixed-point value and turns it by the heading; the two offset halfwords used here are the upper halves of
 * its x and z words), and the box reaches `margin` either side: the 16-bit distances to the player (Player_work_pos, D_800B51C8), plus `margin`, are both below twice `margin` (unsigned
 * halfwords). The two offset halfwords are read into s32 temporaries first (matching: reading them inside the sums changes the load order and the signedness).
 * The same function as st05's Stg_player_in_front_box (identical asm: tools/families.py). */
u8 Stg_player_in_front_box(StgRec *obj, s32 ahead, s32 margin) {
    s32 offset[4]; /* a VECTOR: Offset_rotate_y writes all four words; the halfwords at +2 and +10 are read (PS1-layout) */
    s32 lim;
    u16 dx; /* matching: u16 (a wider local gives 164 B) */
    s32 dz;
    s32 offset_x;
    s32 offset_z;

    Offset_rotate_y(offset, obj->f56, (s16)((u32)ahead << 4), 0, 0);
    offset_x = ((s16 *)offset)[1];
    offset_z = ((s16 *)offset)[5];
    dx = margin + (obj->pos.x + offset_x - Player_work_pos[0]);
    dz = margin + ((u16)obj->pos.z + offset_z - (u16)D_800B51C8[0]);
    lim = (u16)margin << 1;
    if (dx < lim) {
        if ((u16)dz < lim) {
            return 1;
        }
    }
    return 0;
}

/* The two words at +0x70 and +0x74 as these actors clear them (PS1-layout; StgRec f70..f73 and f74..f77 bytes). */
typedef struct {
    s32 w0;         /* 0x00 (StgRec f70) */
    u32 w4;         /* 0x04 (StgRec 0x74) */
} St08Words70;
PS1_LAYOUT(St08Words70, 8);

/* A helper record from Pool_take_classE0_object (kind 0x1F) that points back at the actor that spawned it (PS1-layout). */
typedef struct {
    u8 flag;        /* 0x00 */
    u8 pad01;
    u8 kind;        /* 0x02, the kind */
    u8 f03;         /* 0x03 */
    u8 pad04[0x40];
    u32 parent;     /* 0x44, address of the spawning actor (PS1_P) */
} St08Helper;
PS1_LAYOUT(St08Helper, 0x48);

/* Init state of one of a pair of moving stage objects (f03 picks which, 0 or 1): places it at
 * x = (f03 ^ 1) << 8, z = 0x328 and a height by f03, sets its motion words and spawns a linked
 * helper record (Pool_take_classE0_object) that points back at it. */
void Stg_init_paired_mover(StgRec *object) {
    StgSub348 *motion_state;
    St08Helper *helper;

    object->f00 |= 2;
    Table_lookup_entry_stage((u8 *)object, &object->f03);
    object->pos.z = 0x328;
    object->pos.x = (u32)(object->f03 ^ 1) << 8; /* f03 is read at each use (a local for it: 14 lines differ, 372 -> 368 B) */
    motion_state = (StgSub348 *)((u8 *)object + 0x348); /* PS1-layout */
    /* NEEDED: the original stores this word twice; a cached local of f64 gives 26 differing lines, 372 -> 380 B (f66 is an lvalue macro argument, not a read) */
    STG_SET_HALF_PAIR(object->f64, object->f66, 0, 0);
    STG_SET_HALF_PAIR(object->rot_x, object->f56, 0, 0);
    STG_SET_HALF_PAIR(object->rot_z, object->f5A, 0, 0);
    STG_SET_HALF_PAIR(object->vel_x, object->vel_y, 0, 0);
    STG_SET_HALF_PAIR(object->vel_z, object->f4A, 0, 0);
    STG_SET_HALF_PAIR(object->f64, object->f66, 0, 0);
    STG_SET_BYTE_QUAD(object->f70, object->f71, object->f72, object->f73, 0, 0, 0, 0);
    STG_SET_BYTE_QUAD(object->f74, object->f75, object->f76, object->f77, 0, 0, 0, 0);
    object->f0F = 0;
    motion_state->flags = 0;
    object->f56 = 0x400;
    STG_SET_BYTE_PAIR_HALF(object->sub.f2, object->sub.cnt, 0x400);
    motion_state->f4 = 0;
    if (object->f03 == 0) {
        object->scale_xy = 0x5000500;
        STG_SET_SCALEZ_COLOUR(object, 0x500, 0);
        object->pos.y = -0x64;
    } else {
        object->scale_xy = 0x3000300;
        STG_SET_SCALEZ_COLOUR(object, 0x300, 0);
        object->pos.y = -0x96;
    }
    ((StgMove *)object)->pos2 = ((StgMove *)object)->pos;
    object->f15E = 0x4210;
    ((StgMove *)object)->fix.x = ((StgMove *)object)->fix2.x = (u32)(s32)object->pos.x << 0x10;
    /* the axes in the order x, z, y, as in st08's other motion inits (Stg_init_animated_object) */
    ((StgMove *)object)->fix.z = ((StgMove *)object)->fix2.z = (u32)(s32)object->pos.z << 0x10;
    ((StgMove *)object)->fix.y = ((StgMove *)object)->fix2.y = (u32)(s32)object->pos.y << 0x10;
    Actor_anim_select_yaw_pose((u8 *)object, 0, 0);
    helper = (St08Helper *)Pool_take_classE0_object();
    if (helper != NULL) {
        helper->flag = 1;
        helper->kind = 0x1F;
        helper->parent = PS1_A(object);
    }
    STG_SET_HALF_PAIR(motion_state->f8, motion_state->home_heading, 0, 0);
    object->f09++;
}

extern u8 D_800C4C48[]; /* the scene record: +0x0A and +0x0B are the two bytes the message-window code steps */

/* Update of the same pair: in scene state 5 it runs a loop of two straight legs and two half
 * turns (states f0F 0..3). When Nearobj_append_single has set bit 0x08000000 of its flag word, object 0
 * adds the scene byte +0x0B plus one to the byte +0x0A, object 1 subtracts it (floor 0), and the
 * object wobbles for 16 frames. */
/* Follow the two straight legs and half turns in scene state 5.
 * On contact, adjust the shared scene counter by actor index and start a wobble. */
void Stg_step_looping_scene_actor(StgRec *actor) {
    StgPos contact_pos;
    u8 *tail = (u8 *)actor + 0x348; /* PS1-layout: the flag/counter sub-record at 0x348, its flag word at +8 */

    ((StgMove *)actor)->pos2 = ((StgMove *)actor)->pos;
    ((StgMove *)actor)->fix2 = ((StgMove *)actor)->fix;
    ((StgMove *)actor)->rot2 = ((StgMove *)actor)->rot;
    if (SCENE_STATE_BYTE == 5) {
        switch ((s8)actor->f0F) {
        case 0:
            ((StgMove *)actor)->pos.x -= 0xA;
            if (((StgMove *)actor)->pos.x < -0x100) {
                actor->f0E = 0;
                actor->f0F++;
            }
            break;
        case 1:
            actor->f0E++;
            ((StgMove *)actor)->pos.x = ((rcos(((s8)actor->f0E * 128) + 0x400) * 0x28) >> 0xC) - 0x100;
            ((StgMove *)actor)->pos.z = ((rsin((s32)((u32)((s8)actor->f0E + 8) << 7)) * 0x28) >> 0xC) + 0x300;
            STG_SET_BYTE_PAIR_HALF(actor->sub.f2, actor->sub.cnt,
                STG_GET_BYTE_PAIR_HALF(actor->sub.f2, actor->sub.cnt) - 0x80);
            if ((s8)actor->f0E >= 0x10) {
                STG_SET_BYTE_PAIR(actor->sub.f2, actor->sub.cnt, 0, 0xc);
                ((StgMove *)actor)->pos.z = 0x2D8;
                actor->f0F++;
            }
            break;
        case 2:
            ((StgMove *)actor)->pos.x += 0xA;
            if (((StgMove *)actor)->pos.x > 0x100) {
                actor->f0E = 0;
                actor->f0F++;
            }
            break;
        case 3:
            actor->f0E++;
            ((StgMove *)actor)->pos.x = ((rcos(((s8)actor->f0E * 128) + 0xC00) * 0x28) >> 0xC) + 0x100;
            ((StgMove *)actor)->pos.z = ((rsin((s32)((u32)((s8)actor->f0E + 0x18) << 7)) * 0x28) >> 0xC) + 0x300;
            STG_SET_BYTE_PAIR_HALF(actor->sub.f2, actor->sub.cnt,
                STG_GET_BYTE_PAIR_HALF(actor->sub.f2, actor->sub.cnt) - 0x80);
            if ((s8)actor->f0E >= 0x10) {
                STG_SET_BYTE_PAIR(actor->sub.f2, actor->sub.cnt, 0, 0x4);
                ((StgMove *)actor)->pos.z = 0x328;
                actor->f0F = 0;
            }
            break;
        }
        /* the axes in the order x, z, y, as in st08's other motion inits (Stg_init_animated_object) */
        ((StgMove *)actor)->fix.x = (u32)(s32)((StgMove *)actor)->pos.x << 0x10;
        ((StgMove *)actor)->fix.z = (u32)(s32)((StgMove *)actor)->pos.z << 0x10;
        ((StgMove *)actor)->fix.y = (u32)(s32)((StgMove *)actor)->pos.y << 0x10;
        ((StgMove *)actor)->rot = *(StgPos *)tail;
        if (actor->f0D != 0) {
            actor->f0D--;
            if (actor->f0D & 1) {
                ((StgMove *)actor)->rot.y += 0x100 + ((actor->f03 ^ 1) * 0x30); /* f03 is read at each use (a local for it: 31 lines differ, 1096 -> 1072 B) */
            } else {
                ((StgMove *)actor)->rot.y -= 0x100 + ((actor->f03 ^ 1) * 0x30);
            }
        }
        if (*(u32 *)(tail + 8) & 0x08000000) /* PS1-layout: the flag word at 0x350 */ {
            if (actor->f03 == 0) {
                u8 *scene_counter = D_800C4C48 + 0xA; /* PS1-layout */
                *scene_counter += D_800C4C48[0xB] + 1; /* PS1-layout */
            } else {
                u8 *scene_counter = D_800C4C48 + 0xA; /* PS1-layout */
                if (*scene_counter < 2) {
                    *scene_counter = 0;
                } else {
                    *scene_counter -= D_800C4C48[0xB] + 1; /* PS1-layout */
                }
            }
            actor->f0D = 0x10;
        }
    } else {
        actor->f0D = 0;
        ((StgMove *)actor)->rot = *(StgPos *)tail;
    }
    contact_pos = ((StgMove *)actor)->pos;
    contact_pos.y -= 0x28;
    Nearobj_append_single((u8 *)&contact_pos, 0x4B, 0, 0x8000, actor->f01, tail + 8, 0x04800000, 0, 0x80); /* PS1-layout: tail + 8 is the flag word at 0x350 */
    *(u32 *)(tail + 8) = 0; /* PS1-layout */
    Actor_anim_tick_b(actor);
    Shadow_queue_actor((u8 *)actor, 0x50, 0x200, 0);
}

extern u32 St08_paired_mover_states[];

/* Slot 0 of the mover table St08_scene_mover_run_handlers (run by f08): runs the state by f09 (Stg_init_paired_mover, Stg_step_looping_scene_actor).
 * Runs the state handler of a stage record: calls the function that the table St08_paired_mover_states holds at the record's byte f09 (offset 0x09), with the record as its argument. */
void Stg_paired_mover_run(StgRec *obj) {
    PS1_FN(StgFn, St08_paired_mover_states[obj->f09])(obj);
}

typedef struct {
    u8 b[8];
} StgBytes8; /* unaligned-capable 8-byte copy unit */

/* Copies the 8 bytes at +0x14, takes 0x1E from the halfword at offset 2 of the copy and calls Nearobj_append_single on it with f01 and &hit->hits,
 * then clears hit->hits. */
void St08_add_actor_near_entry_raised(StgRec *r, StgSubHit *hit) {
    u8 pos8[8];

    /* PS1-layout: +0x14 */
    *(StgBytes8 *)pos8 = *(StgBytes8 *)((u8 *)r + 0x14);
    *(u16 *)&pos8[2] -= 0x1E;
    Nearobj_append_single(pos8, 0x1E, 0, 0x8000, r->f01, (u8 *)&hit->hits, 0x0C800000, 0x800000, 0x80);
    hit->hits = 0;
}

typedef struct {
    u8 b[8];
} Bytes8; /* unaligned-capable 8-byte copy unit */

void Table_lookup_entry_stage(u8 *, u8 *);
void Actor_anim_select_yaw_pose(u8 *, s32, s32);

/* Sets the starting pose and clears movement for the reaction and
 * slide actor. Starts animation 0 and advances to its reaction step. */
void St08_init_react_or_slide_actor(StgRec *actor) {
    St08Words70 *motion_words = (St08Words70 *)((u8 *)actor + 0x70); /* PS1-layout */
    s32 fx;
    s32 fz;
    s32 fy;

    actor->pos.x = 0x1F4;
    actor->pos.y = -1;
    actor->pos.z = -0xA0;
    STG_SET_HALF_PAIR(actor->rot_x, actor->f56, 0, 0);
    actor->f56 = 0x400;
    actor->f03 = 0;
    /* NEEDED: the original stores this word twice; a cached local of f64 gives 36 differing lines, 296 -> 304 B (f66 is an lvalue macro argument, not a read) */
    STG_SET_HALF_PAIR(actor->f64, actor->f66, 0, 0);
    STG_SET_HALF_PAIR(actor->rot_z, actor->f5A, 0, 0);
    STG_SET_HALF_PAIR(actor->vel_x, actor->vel_y, 0, 0);
    STG_SET_HALF_PAIR(actor->vel_z, actor->f4A, 0, 0);
    STG_SET_HALF_PAIR(actor->f64, actor->f66, 0, 0);
    motion_words->w0 = 0;
    motion_words->w4 = 0;
    actor->f00 |= 2;
    fx = (s32)((u32)actor->pos.x << 16);
    ((StgMove *)actor)->fix2.x = fx;
    ((StgMove *)actor)->fix.x = fx;
    fz = (s32)((u32)actor->pos.z << 16);
    fy = (s32)((u32)actor->pos.y << 16);
    ((StgMove *)actor)->fix2.z = fz;
    ((StgMove *)actor)->fix.z = fz;
    ((StgMove *)actor)->fix2.y = fy;
    ((StgMove *)actor)->fix.y = fy;
    ((StgMove *)actor)->pos2 = ((StgMove *)actor)->pos;
    ((StgMove *)actor)->rot2 = ((StgMove *)actor)->rot;
    STG_SET_SCALEZ_COLOUR(actor, 0x200, 0);
    actor->scale_xy = 0x02000200;
    actor->f15E = 0x4210;
    Table_lookup_entry_stage((u8 *)actor, &actor->f03);
    Actor_anim_select_yaw_pose((u8 *)actor, 0, 0);
    STG_SET_HALF_PAIR(actor->f350, actor->f352, 0, 0);
    actor->f09 += 1;
}

extern u8 D_800C4C53;
extern s32 D_800C4C58;
s32 Sound_queue_command_at(s32 id, StgPos *pos);

/* One frame of a waiting object: copy the motion history; on bit 0x20000000 of the
 * word at +0x350, play sound 0x160, count the event in D_800C4C58, spawn a pool
 * record (kind 0x21), set a velocity along the bearing to the player and advance
 * f09; otherwise slide pos.x down by 0x14 to 0. Then collision, animation, draw. */
void Stg_react_or_slide_actor(StgRec *rec) {
    s32 heading;
    u8 *child;
    s32 *count;
    StgSubHit *hit = (StgSubHit *)((u8 *)rec + 0x348); /* PS1-layout */

    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    if (hit->hits & 0x20000000) {
        Sound_queue_command_at(0x160, &rec->pos);
        count = &D_800C4C58;
        *count = (s32)((u32)*count + 1u); /* add modulo 32 bits as the MIPS addiu does */
        child = Pool_take_class60_actor();
        if (child != NULL) {
            child[0] = 1; /* PS1-layout */
            child[2] = 0x21; /* PS1-layout */
        }
        heading = Bearing_between_svec((SVECTOR *)&rec->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos);
        D_800C4C53 = 1;
        rec->vel_x = (u32)(rsin(heading) * 0x19) >> 0xB;
        rec->vel_y = -0x10;
        rec->vel_z = (u32)(rcos(heading) * 0xF) >> 9;
        rec->f09 += 1;
    } else {
        if (rec->pos.x > 0) {
            rec->pos.x = rec->pos.x - 0x14;
        } else {
            rec->pos.x = 0;
        }
    }
    ((StgMove *)rec)->fix.x = (u32)(s32)rec->pos.x << 0x10;
    ((StgMove *)rec)->fix.z = (u32)(s32)rec->pos.z << 0x10; /* z before y (Q3); in x, y, z order 4 lines differ (score 20) */
    ((StgMove *)rec)->fix.y = (u32)(s32)rec->pos.y << 0x10;
    St08_add_actor_near_entry_raised(rec, hit);
    Actor_anim_tick_b(rec);
    Shadow_queue_actor((u8 *)rec, 0x28, 0x200, 0);
}

void Actor_pose_build_yaw(u8 *);
void Actor_anim_unpack_pose(u8 *);

/* Copy the motion history, move, and bounce at the depth or collision limit.
 * Advance rotation, animation and draw state after either branch. */
void Stg_update_bouncing_actor(StgRec *rec) {
    StgMove *motion = (StgMove *)rec;
    StgSubHit *hit = (StgSubHit *)((u8 *)rec + 0x348); /* PS1-layout */

    motion->pos2 = motion->pos;
    motion->fix2 = motion->fix;
    motion->rot2 = motion->rot;
    /* Reload each updated halfword for its fixed coordinate. Caching x, y or z gives
     * 20, 19 or 35 differing lines respectively, each 416 B instead of 420 B. */
    rec->pos.x = rec->pos.x + rec->vel_x;
    rec->pos.y = rec->pos.y + rec->vel_y;
    rec->pos.z = rec->pos.z + rec->vel_z;
    motion->fix.x = (u32)(s32)rec->pos.x << 16;
    motion->fix.y = (u32)(s32)rec->pos.y << 16;
    motion->fix.z = (u32)(s32)rec->pos.z << 16;
    /* The sound branch rereads hits. Caching it gives 12 differing lines, 416 B. */
    if (rec->pos.z >= 0x400 || (hit->hits & 0x04000000)) {
        if (hit->hits & 0x04000000) {
            Sound_queue_command_at(0x162, &rec->pos);
        } else {
            Sound_queue_command_at(0x161, &rec->pos);
        }
        if (rec->vel_x < 0) {
            rec->vel_x = -0x50;
        } else {
            rec->vel_x = 0x50;
        }
        rec->vel_z = 0;
        rec->vel_y = -0x3C;
        rec->f09 += 1;
    } else {
        St08_add_actor_near_entry_raised(rec, hit);
    }
    rec->rot_z = rec->rot_z + 0x400;
    Actor_anim_step_pose(rec);
    Actor_anim_unpack_pose((u8 *)rec);
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x12C)) = rec->rot_z;
    Actor_pose_build_yaw((u8 *)rec);
    Shadow_queue_actor((u8 *)rec, 0x28, 0x200, 0);
}

/* Moves the departing object and frees it below Y = -599. Turns it about X in the
 * direction selected by its horizontal velocity, then updates and draws it. */
void Stg_step_spinning_scene_departure(StgRec *obj) {
    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    obj->pos.x = obj->pos.x + obj->vel_x; /* pos.x is read back below: a cached local changes 24 lines and shrinks the function 344 -> 340 B */
    obj->pos.y = obj->pos.y + obj->vel_y; /* pos.y is read back below: a cached local changes 27 lines and shrinks the function 344 -> 340 B */
    obj->pos.z = obj->pos.z + obj->vel_z; /* pos.z is read back below: a cached local changes 18 lines and shrinks the function 344 -> 340 B */
    ((StgMove *)obj)->fix.x = (u32)(s32)obj->pos.x << 16;
    ((StgMove *)obj)->fix.y = (u32)(s32)obj->pos.y << 16;
    ((StgMove *)obj)->fix.z = (u32)(s32)obj->pos.z << 16;
    if (obj->pos.y < -0x257) {
        Pool_defer_class20_free((u8 *)obj);
        return;
    }
    if (obj->vel_x > 0) {
        obj->rot_x = obj->rot_x + 0x400;
    } else {
        obj->rot_x = obj->rot_x - 0x400;
    }
    Actor_anim_step_pose(obj);
    Actor_anim_unpack_pose((u8 *)obj);
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x128)) = obj->rot_x;
    Actor_pose_build_yaw((u8 *)obj);
    Shadow_queue_actor((u8 *)obj, 0x28, 0x200, 0);
}

extern u32 St08_react_or_slide_states[];

/* Slot 1 of the mover table St08_scene_mover_run_handlers (run by f08): runs the state by f09 (state 1 is Stg_react_or_slide_actor).
 * Runs the state handler of a stage record: calls the function that the table St08_react_or_slide_states holds at the record's byte f09 (offset 0x09), with the record as its argument. */
void Stg_react_or_slide_run(StgRec *obj) {
    PS1_FN(StgFn, St08_react_or_slide_states[obj->f09])(obj);
}

/* The +0x348 block as Stg_init_inward_slide resets it (PS1-layout). */
typedef struct {
    u16 rot_x;
    u8 yaw_lo;     /* 0x02: low byte of facing */
    u8 cnt;        /* 0x03: high byte of facing */
    u16 rot_z;
    u8 pad6[2];
    s16 hit_flags_lo; /* 0x08: StgRec f350 */
    u16 hit_flags_hi; /* 0x0A: StgRec f352 */
} StgInward348;
PS1_LAYOUT(StgInward348, 0xC);

/* Init state of an object that enters from a random side (x = +-700, z = 600) facing inward (f56) and drifting toward
 * the middle (f44). Clears its motion, places it at y = -1 then y = -100, resets the +0x348 block, allocates an optional
 * child that points back at it, then advances f09. */
void Stg_init_inward_slide(StgRec *object) {
    StgInward348 *slide_state;
    St08Helper *helper;
    s32 initial_fixed_x, initial_fixed_y, initial_fixed_z, placed_fixed_x, placed_fixed_y, placed_fixed_z;

    object->f03 = 0;
    object->f00 |= 2;
    Table_lookup_entry_stage((u8 *)object, &object->f03);
    /* NEEDED: the original stores this word twice; a cached local of f64 gives 19 differing lines, 468 -> 476 B (f66 is an lvalue macro argument, not a read) */
    STG_SET_HALF_PAIR(object->f64, object->f66, 0, 0);
    STG_SET_HALF_PAIR(object->rot_x, object->f56, 0, 0);
    STG_SET_HALF_PAIR(object->rot_z, object->f5A, 0, 0);
    STG_SET_HALF_PAIR(object->vel_x, object->vel_y, 0, 0);
    STG_SET_HALF_PAIR(object->vel_z, object->f4A, 0, 0);
    STG_SET_HALF_PAIR(object->f64, object->f66, 0, 0);
    STG_SET_BYTE_QUAD(object->f70, object->f71, object->f72, object->f73, 0, 0, 0, 0);
    STG_SET_BYTE_QUAD(object->f74, object->f75, object->f76, object->f77, 0, 0, 0, 0);
    slide_state = (StgInward348 *)((u8 *)object + 0x348); /* PS1-layout */
    if (rand() & 1) {
        object->pos.x = 0x2BC;
        object->vel_x = -0x1E;
        object->f56 = 0x400;
    } else {
        object->pos.x = -0x2BC;
        object->vel_x = 0x1E;
        object->f56 = 0xC00;
    }
    object->pos.y = -1;
    object->pos.z = 0x258;
    /* fix and fix2 take one temporary per axis, x then z then y (each value is stored twice) */
    initial_fixed_x = (u32)(s32)object->pos.x << 0x10; /* NEEDED: a cached pos.x changes 33 lines, 468 -> 460 B. */
    ((StgMove *)object)->fix2.x = initial_fixed_x;
    ((StgMove *)object)->fix.x = initial_fixed_x;
    initial_fixed_z = (u32)(s32)object->pos.z << 0x10; /* pos.z is read back from memory: a cached local changes 24 lines and shrinks the function from 468 to 460 bytes */
    ((StgMove *)object)->fix2.z = initial_fixed_z;
    ((StgMove *)object)->fix.z = initial_fixed_z;
    initial_fixed_y = (u32)(s32)object->pos.y << 0x10;
    ((StgMove *)object)->fix2.y = initial_fixed_y;
    ((StgMove *)object)->fix.y = initial_fixed_y;
    slide_state->rot_x = 0;
    STG_SET_BYTE_PAIR_HALF(slide_state->yaw_lo, slide_state->cnt, object->f56);
    slide_state->rot_z = 0;
    STG_SET_SCALEZ_COLOUR(object, 0x500, 0);
    object->scale_xy = 0x05000500; /* the two stores before pos.y: the other order loads pos.x earlier */
    object->pos.y = -0x64;
    /* the same fix/fix2 update again after y changed, with its own temporaries */
    placed_fixed_x = (u32)(s32)object->pos.x << 0x10;
    ((StgMove *)object)->fix2.x = placed_fixed_x;
    ((StgMove *)object)->fix.x = placed_fixed_x;
    placed_fixed_z = (u32)(s32)object->pos.z << 0x10;
    ((StgMove *)object)->fix2.z = placed_fixed_z;
    ((StgMove *)object)->fix.z = placed_fixed_z;
    placed_fixed_y = (u32)(s32)object->pos.y << 0x10;
    ((StgMove *)object)->fix2.y = placed_fixed_y;
    ((StgMove *)object)->fix.y = placed_fixed_y;
    ((StgMove *)object)->pos2 = ((StgMove *)object)->pos;
    ((StgMove *)object)->rot2 = ((StgMove *)object)->rot;
    object->f15E = 0x4210;
    Actor_anim_select_yaw_pose((u8 *)object, 0, 0);
    helper = (St08Helper *)Pool_take_classE0_object();
    if (helper != NULL) {
        helper->flag = 1;
        helper->kind = 0x1F;
        helper->parent = PS1_A(object);
        helper->f03 = 0;
    }
    STG_SET_HALF_PAIR(slide_state->hit_flags_lo, slide_state->hit_flags_hi, 0, 0);
    object->f09 += 1;
}

extern u8 D_800C4C52[]; /* the scene record's byte counter at +0x52 (the addend is D_800C4C53) */
extern s32 D_800C4C54[];

/*
 * Per-frame step of a stage object that slides along X in scene state 5 and is held still (angles copied from the flag record)
 * in any other state. Each frame it saves the previous position, fix-point position and angles; in state 5 it picks the colour
 * halfword (f15E) from bit 2 of the scene flags (D_800C4C54), moves the object by its speed (f44) and frees it
 * (Pool_defer_class20_free) once it passes +-0x2BC, rebuilds the fixed-point position from the 16-bit position, takes the angles from the
 * flag record at +0x348 and, while the wobble counter (f0D) runs, swings the yaw by +-0x100 plus a per-frame term. When the
 * record's flag word (+0x350) has bit 27 set it advances the scene's byte counter (D_800C4C52 += 2 + D_800C4C53) and restarts
 * the wobble (f0D = 0x10). Then it registers a hit box at the position (Nearobj_append_single, flag word as the out-flags), clears the
 * flag word and calls the two draw steps Actor_anim_tick_b and Shadow_queue_actor. What the object is on screen was not seen, so no name.
 */
void Stg_step_inward_slide(StgRec *obj) {
    StgPos hit_pos;
    u16 yaw; /* the halfword is computed into a narrow local first, then stored */
    u8 *flag_rec = (u8 *)obj + 0x348; /* PS1-layout: the flag/counter sub-record at 0x348, its flag word at +8 */

    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    if (SCENE_STATE_BYTE == 5) {
        if (D_800C4C54[0] & 4) {
            obj->f15E = 0x4210;
        } else {
            obj->f15E = 0x7FFF;
        }
        ((StgMove *)obj)->pos.x += obj->vel_x; /* obj->vel_x is read twice: a local for it differs in 15 lines (692 B vs 688 B) */
        if (obj->vel_x < 0) {
            if (((StgMove *)obj)->pos.x < -0x2BB) {
                Pool_defer_class20_free((u8 *)obj);
                return;
            }
        } else if (((StgMove *)obj)->pos.x >= 0x2BC) {
            Pool_defer_class20_free((u8 *)obj);
            return;
        }
        ((StgMove *)obj)->fix.x = (u32)(s32)((StgMove *)obj)->pos.x << 0x10;
        ((StgMove *)obj)->fix.z = (u32)(s32)((StgMove *)obj)->pos.z << 0x10;
        ((StgMove *)obj)->fix.y = (u32)(s32)((StgMove *)obj)->pos.y << 0x10;
        ((StgMove *)obj)->rot = *(StgPos *)flag_rec;
        if (obj->f0D != 0) {
            obj->f0D--;
            if (obj->f0D & 1) {
                yaw = ((StgMove *)obj)->rot.y + 0x100 + ((obj->f03 ^ 1) * 0x30); /* obj->f03 is read twice: a local for it differs in 12 lines (684 B vs 688 B) */
            } else {
                yaw = ((StgMove *)obj)->rot.y - 0x100 - ((obj->f03 ^ 1) * 0x30);
            }
            ((StgMove *)obj)->rot.y = yaw;
        }
        if (*(u32 *)(flag_rec + 8) & 0x08000000) /* PS1-layout: the flag word at 0x350 */ {
            u8 *p = D_800C4C52;
            yaw = *p + 2;
            *p = D_800C4C53 + yaw;
            obj->f0D = 0x10;
        }
    } else {
        obj->f0D = 0;
        ((StgMove *)obj)->rot = *(StgPos *)flag_rec;
    }
    hit_pos = ((StgMove *)obj)->pos;
    hit_pos.y -= 0x14;
    Nearobj_append_single((u8 *)&hit_pos, 0x4B, 0, 0x8000, obj->f01, flag_rec + 8, 0x04800000, 0, 0x80); /* PS1-layout: flag_rec + 8 is the flag word at 0x350 */
    *(u32 *)(flag_rec + 8) = 0; /* PS1-layout */
    Actor_anim_tick_b(obj);
    Shadow_queue_actor((u8 *)obj, 0x50, 0x200, 0);
}

extern u32 St08_inward_slide_states[];

/* Slot 2 of the mover table St08_scene_mover_run_handlers (run by f08): runs the state by f09 (Stg_init_inward_slide, then its step).
 * Runs the state handler of a stage record: calls the function that the table St08_inward_slide_states holds at the record's byte f09 (offset 0x09), with the record as its argument. */
void Stg_inward_slide_run(StgRec *obj) {
    PS1_FN(StgFn, St08_inward_slide_states[obj->f09])(obj);
}

extern u32 St08_scene_mover_run_handlers[];

/* When SCENE_STATE_BYTE is 0xB, Pool_defer_class20_free(rec); otherwise calls St08_scene_mover_run_handlers[f08](rec). */
void Stg_run_scene_object_until_phase_B_a(ObjHdr *h) {
    if (SCENE_STATE_BYTE == 0xB) {
        Pool_defer_class20_free((u8 *)(StgRec *)h);
        return;
    }
    PS1_FN(StgFn, St08_scene_mover_run_handlers[((StgRec *)h)->f08])((StgRec *)h);
}

typedef void StgFnRecU32(StgRec *, u32);
extern u32 St08_actor_slot_handlers[];

/* Copies the eight bytes at +0x14 to +0x2C, the words f1C, f20 and f24 to +0x34, +0x38 and
 * +0x3C, f28 to f40 and the eight bytes at +0x54 to +0x5C. Calls St08_actor_slot_handlers[f03](rec, f28), then
 * when mask 0x02 of f00 is set Shadow_queue_actor(rec, 0xC, 0x200, 0).
 * Entry of the kind table D_80112068: keeps last frame's position, runs the handler row entry at the byte +3, draws the shadow with flag 2. */
void Stg_actor_slot_run(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;

    u32 w28;

    *(StgBytes8 *)((u8 *)rec + 0x2C) = *(StgBytes8 *)((u8 *)rec + 0x14);
    *(u32 *)&rec->f34 = rec->f1C; /* PS1-layout */
    *(u32 *)((u8 *)rec + 0x38) = rec->f20; /* PS1-layout */
    *(u32 *)((u8 *)rec + 0x3C) = rec->f24; /* PS1-layout */
    w28 = rec->f28;
    rec->f40 = w28;
    *(StgBytes8 *)((u8 *)rec + 0x5C) = *(StgBytes8 *)((u8 *)rec + 0x54);
    PS1_FN(StgFnRecU32, St08_actor_slot_handlers[rec->f03])(rec, w28);
    if (rec->f00 & 2) {
        Shadow_queue_actor((u8 *)rec, 0xC, 0x200, 0);
    }
}

extern u8 D_80113AE8[];
/* Initializes motion, sub-state and timers, enables f00 mask 0x02 and installs D_80113AE8.
 * Record_height_probe supplies the ground height for pos.y and fix.y.
 * Sets scale/colour and the initial movement values, then clears f09 and f0C.
 * Called by Stg_talk_npc_step (f08 0) and the overlay's other NPC states: the talking NPC's shared set-up (ground height, scale, colour, f78 row). */
void Stg_talk_npc_setup(StgRec *rec) {
    s32 ground_height;

    rec->rot_x = 0;
    rec->rot_z = 0;
    rec->f64 = 0x40;
    rec->f00 |= 2;
    Table_lookup_entry_stage((u8 *)rec, NULL);
    rec->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(rec, 0x200, 0);
    rec->f15E = 0x4210;
    rec->f78 = PS1_A(D_80113AE8);
    ground_height = Record_height_probe((u8 *)rec);
    rec->pos.y = ground_height;
    rec->f20 = (u32)(s32)(s16)ground_height << 0x10;
    rec->f360 = 0xA;
    rec->vel_x = 0x80;
    rec->f6E = 0;
    rec->fB0 = 0;
    rec->fB2 = 0;
    rec->f10 = 0;
    rec->f362 = 0;
    rec->f364 = 0;
    rec->f74 = 0;
    STG_SET_HALF_BYTE_BYTE(rec->sub.flags, rec->sub.f2, rec->sub.cnt, 0, 0, 0);
    STG_SET_HALF_PAIR(rec->sub.f4, rec->sub.f6, 0, 0);
    rec->vel_y = 0;
    rec->vel_z = 0;
    STG_SET_HALF_PAIR(rec->f350, rec->f352, 0, 0);
    STG_SET_HALF_PAIR(rec->f354.x, rec->f354.y, 0x80, 0);
    rec->f09 = 0;
    rec->f0C = 0;
}

void Stg_npc_pick_mode_by_distance(StgRec *r);
void Stg_npc_turn_back_after_hits(StgRec *rec, s32 on);
s32 Stg_npc_move_or_free(StgRec *rec, u32 *out);
void Stg_npc_set_turn_rate(StgRec *rec, s32 flags);
void Stg_set_slot2_flag(u8 *p, u8 on);
void Stg_set_slot01_flags(u8 *p, u8 on);

/* The same body as st1b Stg_roaming_npc_step (an actor state handler: 0 setup, 1 turn and settle on the ground, 2 wait, 3 add Bearing_step_yaw(player pos, own pos, f56, f64) to f56, 4 and 5 play
 * animations 4 and 3, 6 hold 0x258 above the ground, 8 turn by Bearing_step_toward_angle). `probe` is the value the probe helper fills in and its consumer reads; its meaning
 * is not read. The actor is unidentified; the name says what the handler does (slot 0 of the NPC handler table, the roaming NPC). */
void Stg_roaming_npc_step(StgRec *actor, u32 unused) {
    u32 probe;
    s32 turn;
    s32 ground_y;
    s32 ground_y2;
    s32 ground_y3;
    s32 turn_8;
    u32 fa4;
    s32 pos_y;
    u8 *sub = (u8 *)actor + 0x348; /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)Player_work;

    switch (actor->f08) {
    case 0:
        Stg_talk_npc_setup(actor);
        Actor_anim_select_yaw_pose((u8 *)actor, 1, 0);
        Stg_set_slot01_flags((u8 *)actor, 0U);
        Stg_set_slot2_flag((u8 *)actor, 1U);
        actor->f08 = 1;
        break;
    case 1:
        actor->rot_x = (actor->rot_x + *(u16 *)(sub + 0x18)) & 0xFFF; /* PS1-layout */
        actor->f56 = (actor->f56 + *(u16 *)(sub + 0x1A)) & 0xFFF; /* PS1-layout */
        actor->rot_z = (actor->rot_z + *(u16 *)(sub + 0x1C)) & 0xFFF; /* PS1-layout */
        if (Stg_npc_move_or_free(actor, &probe) & 0xFF) { /* & 0xFF kept: without it 40 differing lines, 1088 -> 1084 B */
            return;
        }
        ground_y = Record_height_probe((u8 *)actor);
        actor->pos.y = ground_y;
        actor->f20 = (u32)ground_y << 0x10;
        if (probe != 0) {
            Stg_npc_set_turn_rate(actor, probe);
        }
        Stg_npc_pick_mode_by_distance(actor);
        Actor_anim_tick_b(actor);
        if (actor->f09 == 0) {
            actor->f08 = 2;
        } else {
            actor->f09 = actor->f09 - 1;
        }
        break;
    case 2:
        if (actor->f09 == 0xA) {
            Stg_npc_set_turn_rate(actor, 0);
            actor->f08 = 1;
            actor->f09 = rand() & 0x3F;
        }
        Stg_npc_pick_mode_by_distance(actor);
        actor->f09 = actor->f09 + 1;
        break;
    case 3:
        turn = (s16)Bearing_step_yaw((SVECTOR *)&pl->pos, (SVECTOR *)&actor->pos, actor->f56, actor->f64); /* (s16) kept: without it 40 differing lines, 1088 -> 1080 B */
        probe = turn;
        actor->f56 = (actor->f56 + turn) & 0xFFF;
        if (Stg_npc_move_or_free(actor, &probe) & 0xFF) { /* & 0xFF kept: without it 38 differing lines, 1088 -> 1084 B */
            return;
        }
        ground_y2 = Record_height_probe((u8 *)actor);
        actor->pos.y = ground_y2;
        actor->f20 = (u32)ground_y2 << 0x10;
        if (probe != 0) {
            Stg_npc_set_turn_rate(actor, probe);
        }
        Stg_npc_pick_mode_by_distance(actor);
        goto animate;
    case 4:
        fa4 = actor->fA4;
        if (fa4 == 0 || fa4 == 8) {
            Sound_queue_command_at(0x109, &actor->pos);
            Actor_anim_select_yaw_pose((u8 *)actor, 4, 0);
            Stg_set_slot01_flags((u8 *)actor, 1U);
            Stg_set_slot2_flag((u8 *)actor, 1U);
            actor->vel_y = -0x100;
            actor->f74 = 1;
            actor->f08 = actor->f08 + 1;
        } else {
            Actor_anim_tick_b(actor);
        }
        if (Stg_npc_move_or_free(actor, &probe) & 0xFF) { /* & 0xFF kept: without it 36 differing lines, 1088 -> 1084 B */
            return;
        }
        ground_y3 = Record_height_probe((u8 *)actor);
        actor->pos.y = ground_y3;
        actor->f20 = (u32)ground_y3 << 0x10;
        if (probe != 0) {
            Stg_npc_set_turn_rate(actor, probe);
        }
        break;
    case 5:
        if (actor->fA7 < 0) {
            Actor_anim_select_yaw_pose((u8 *)actor, 3, 0);
            Stg_set_slot01_flags((u8 *)actor, 1U);
            Stg_set_slot2_flag((u8 *)actor, 0U);
            actor->f08 = actor->f08 + 1;
        } else {
            Actor_anim_tick_b(actor);
        }
        if (Stg_npc_move_or_free(actor, &probe) & 0xFF) { /* & 0xFF kept: without it 34 differing lines, 1088 -> 1084 B */
            return;
        }
        if (probe != 0) {
            Stg_npc_set_turn_rate(actor, probe);
        }
        break;
    case 6:
        actor->f56 = (actor->f56 + *(u16 *)(sub + 0x1A)) & 0xFFF; /* PS1-layout */
        probe = (s16)Record_height_probe((u8 *)actor) - 0x258; /* (s16) kept: without it 33 differing lines, 1088 -> 1080 B */
        pos_y = actor->pos.y;
        if (probe < (u32)pos_y) {
            actor->vel_y = -0x100;
        } else if ((u32)pos_y < probe) {
            actor->vel_y = 0x40;
        } else {
            actor->vel_y = 0;
        }
        if (Stg_npc_move_or_free(actor, &probe) & 0xFF) { /* & 0xFF kept: without it 30 differing lines, 1088 -> 1084 B */
            return;
        }
        if (probe != 0 || (actor->f09 & 0x3F) == 0) {
            Stg_npc_set_turn_rate(actor, probe);
        }
        Stg_npc_turn_back_after_hits(actor, probe);
        actor->f09 = actor->f09 + 1;
        goto animate;
    case 8:
        turn_8 = Bearing_step_toward_angle(actor->f66, actor->f56, actor->f64);
        probe = turn_8;
        actor->f56 = (actor->f56 + turn_8) & 0xFFF;
        if (turn_8 == 0) {
            actor->f08 = 6;
        }
    animate:
        Actor_anim_tick_b(actor);
        break;
    }
    *(u32 *)sub = 0;
}

void Stg_talk_npc_setup(StgRec *rec);
s32 Stg_talk_npc_wait_select(StgRec *);

/* Per frame: a switch on f08 then Hit_queue_test(rec, 1, -1, 0). Case 0 calls Stg_talk_npc_setup and
 * f08++. Case 1 does f08++ once Stg_talk_npc_wait_select(rec) is nonzero. Case 2 turns f56 toward the
 * player (Bearing_step_yaw with f64) and, once the turn's low halfword is 0 and Camera_is_blending() is
 * 0, calls Moji_start_stage_message(0, 0x2A) and Actor_anim_select_yaw_pose(rec, 8, 0), sets f09 = 0 and f08++. Case 3
 * waits for mask 0x08000000 of D_80098A58 to clear, then Camera_move_end_scene_restore() and
 * f08++. Case 4 when Camera_is_blending() is 0: clears mask 0x40 of the player's fBD, sets mask 0x02
 * of its f00 and f08 = 1.
 * Slot 1 of the two-entry actor handler table St08_actor_slot_handlers. */
void Stg_talk_npc_step(StgRec *r, u32 unused) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    s32 turn;

    switch (r->f08) {
    case 0:
        Stg_talk_npc_setup(r);
        r->f08 = r->f08 + 1;
        break;
    case 1:
        if (Stg_talk_npc_wait_select(r) != 0) {
            r->f08 = r->f08 + 1;
        }
        break;
    case 2:
        turn = Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)&pl->pos, r->f56, r->f64);
        r->f56 = ((u16)r->f56 + turn) & 0xFFF;
        if (((u32)turn << 0x10) == 0) {
            if (Camera_is_blending() == 0) {
                Moji_start_stage_message(0, 0x2A);
                Actor_anim_select_yaw_pose((u8 *)r, 8, 0);
                r->f09 = 0;
                r->f08 = r->f08 + 1;
            }
        }
        break;
    case 3:
        if (!(D_80098A58 & 0x08000000)) {
            Camera_move_end_scene_restore();
            r->f08 = r->f08 + 1;
        }
        break;
    case 4:
        if (Camera_is_blending() == 0) {
            pl->fBD = pl->fBD & 0xBF;
            pl->f00 |= 2;
            r->f08 = 1;
        }
        break;
    }
    Hit_queue_test((u8 *)r, 1, -1, 0);
}

/* Sets the halfwords f360 = 0, f362 = yaw_rate and f364 = 0. yaw_rate is (((rand() * a scratchpad halfword) &
 * 0xF) - 8) * 4 when flags is 0; otherwise it starts as f362, becomes 0x10 when mask 0x1000 of
 * flags is set, then is negated when mask 0x2000 is set.
 * Called by the roaming NPC with Stg_npc_move_or_free's collision bits: 0 picks a random wander turn, bit 0x1000 sets the turn to 0x10 and bit 0x2000 negates the selected turn (the stored +0x362 rate when 0x1000 is clear). */
void Stg_npc_set_turn_rate(StgRec *rec, s32 flags) {
    s32 bits;
    s32 prev;
    u16 yaw_rate;
    u8 *sub;

    yaw_rate = (u16)rec->f362;
    sub = (u8 *)rec + 0x348; /* PS1-layout */
    if (flags == 0) {
        yaw_rate = (((rand() * *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2))) & 0xF) - 8) * 4;
    } else {
        bits = flags >> 0xC;
        if (bits & 1) {
            yaw_rate = 0x10;
        }
        if (bits & 2) {
            prev = (s16)yaw_rate;
            yaw_rate = -prev;
        }
    }
    *(s16 *)(sub + 0x18) = 0; /* PS1-layout */
    *(s16 *)(sub + 0x1A) = yaw_rate; /* PS1-layout */
    *(s16 *)(sub + 0x1C) = 0; /* PS1-layout */
}

/* dist = Actor_position_distance(player, rec). When dist < 0x258 and dist < 0x190: f08 = 4. When dist <
 * 0x258 and not < 0x190, and f08 is not 3: f08 = 3, then Actor_anim_select_yaw_pose(rec, 2, 0),
 * Stg_set_slot01_flags(rec, 0), Stg_set_slot2_flag(rec, 1). When dist >= 0x258 and f08 is not 1 or 2: f08 =
 * 1 and the same three calls with 1 in place of 2 in the first.
 * Called by the NPC state machine at slot 0 of the talking NPC's table: picks f08 (1, 3 or 4) by the player's distance, starting the matching animation. */
void Stg_npc_pick_mode_by_distance(StgRec *r) {
    u32 dist;

    dist = Actor_position_distance((Pos14 *)Player_work, (Pos14 *)r);
    if (dist < 0x258) {
        if (dist < 0x190) {
            if (r->f08 != 4) {
                r->f08 = 4;
            }
        } else if (r->f08 != 3) {
            r->f08 = 3;
            /* the three calls are repeated in both arms: a shared tail changes the branch layout */
            Actor_anim_select_yaw_pose((u8 *)r, 2, 0);
            Stg_set_slot01_flags((u8 *)r, 0);
            Stg_set_slot2_flag((u8 *)r, 1);
        }
    } else if ((u32)(r->f08 - 1) >= 2) {
        r->f08 = 1;
        Actor_anim_select_yaw_pose((u8 *)r, 1, 0);
        Stg_set_slot01_flags((u8 *)r, 0);
        Stg_set_slot2_flag((u8 *)r, 1);
    }
}

/* Sets the byte at +0x107 to 0 when on is nonzero, else to -1. */
void Stg_set_slot2_flag(u8 *p, u8 on) {
    /* PS1-layout: flag byte at +0x107 of an unidentified record, 0 or -1 */
    if (on) {
        *(s8 *)(p + 0x107) = 0;
    } else {
        *(s8 *)(p + 0x107) = -1;
    }
}

/* Sets the bytes at +0xFF and +0x103 to 0 when on is nonzero, else to -1. */
void Stg_set_slot01_flags(u8 *p, u8 on) {
    /* PS1-layout: flag bytes at +0xFF and +0x103 of an unidentified record, 0 or -1 */
    if (on) {
        *(s8 *)(p + 0xFF) = 0;
        *(s8 *)(p + 0x103) = 0;
    } else {
        *(s8 *)(p + 0xFF) = -1;
        *(s8 *)(p + 0x103) = -1;
    }
}

extern s32 St08_talk_camera_target[4];
/* The same function as st04's Stg_talk_npc_wait_select (identical asm: tools/families.py). */
/* When this record is the player's target (D_800B5334), sets f64 from its turn toward the player, clears the player's f184 and
 * f00 mask 0x02, sets its fBD mask 0x40 and starts a scene-hold camera move (Camera_move_start_scene_hold) aimed just above
 * f180[0]. Returns 1, else 0.
 * State 1 of Stg_talk_npc_step: waits for the player to pick this record. */
s32 Stg_talk_npc_wait_select(StgRec *r) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    SVECTOR *pos;
    SVECTOR *ppos;

    if (PS1_RAM_REF(u32, D_800B5334) == PS1_A(r)) {
        pos = (SVECTOR *)&r->pos;
        ppos = (SVECTOR *)&pl->pos;
        /* |angle| >> 3: the call is repeated in the condition and in each arm (no shared temporary) */
        r->f64 = ((s16)Bearing_step_yaw(pos, ppos, r->f56, 0x800) < 0) ? ((u32)-(s16)Bearing_step_yaw(pos, ppos, r->f56, 0x800) >> 3)
                                                                     : ((s16)Bearing_step_yaw(pos, ppos, r->f56, 0x800) >> 3);
        pl->f184 = 0;
        pl->f00 &= 0xFD;
        pl->fBD |= 0x40;
        St08_talk_camera_target[0] = r->f180[0].vx;
        St08_talk_camera_target[1] = r->f180[0].vy - 0x20;
        St08_talk_camera_target[2] = r->f180[0].vz;
        Camera_move_start_scene_hold(St08_talk_camera_target, 0x100, Bearing_between_svec((SVECTOR *)&pl->pos, (SVECTOR *)&r->pos) + 0x800, D_800A396C);
        return 1;
    }
    return 0;
}

/* When on is nonzero: f0C++; when (s8)f0C >= 0x3D: f0C = 0, f08 = 8 and f66 = (f56 + (rand() &
 * 0x3F) + 0x7D0) & 0xFFF.
 * Called by the roaming NPC's hover mode 6 with Stg_npc_move_or_free's collision bits: after 0x3D frames with a hit ((s8)f0C >= 0x3D) it sends the NPC to mode 8 with the new heading f66 about half a turn away. */
void Stg_npc_turn_back_after_hits(StgRec *rec, s32 on) {
    s32 turn_offset;

    if (on != 0) {
        rec->f0C++;
        if ((s8)rec->f0C >= 0x3D) {
            rec->f0C = 0;
            turn_offset = (rand() & 0x3F) + 0x7D0;
            rec->f08 = 8;
            rec->f66 = (rec->f56 + turn_offset) & 0xFFF;
        }
    }
}

s32 Map_test_point_outside(StgPos *);
s32 Contact_move_actor(u8 *);
/* Calls Actor_move_by_heading(&f00, f44, f46, 0). When Map_test_point_outside(&pos) is nonzero:
 * Pool_defer_class20_free(&f00) and returns 1. Otherwise stores Contact_move_actor(rec) through out and
 * returns 0.
 * The mover of the roaming NPC and the rise-away actor: moves by (f44, f46), frees the record and returns 1 once it is outside the map, else returns 0 with the move's collision bits in *out. */
s32 Stg_npc_move_or_free(StgRec *rec, u32 *out) {
    Actor_move_by_heading((u8 *) rec, (s32) rec->vel_x, (s32) rec->vel_y, 0);
    if (Map_test_point_outside(&rec->pos) != 0) {
        Pool_defer_class20_free((u8 *) rec);
        return 1;
    }
    *out = Contact_move_actor((u8 *) rec);
    return 0;
}

void Actor_pose_build_yxz(u8 *);
/* Adds 4 to f46 and 0x20 to f54 (s16 sums), limits f54 to 0x400, then calls Actor_anim_step_pose(rec)
 * and Actor_pose_build_yxz(rec). */
void Stg_step_tilt_and_vertical_speed(StgRec *r) {
    /* both sums are read into locals first: the plain `f54 += 0x20` form reloads f54 and moves the f46 load after it */
    s16 step = r->vel_y + 4;
    s16 ang = r->rot_x + 0x20;

    r->rot_x = ang;
    r->vel_y = step;
    if (ang > 0x400) {
        r->rot_x = 0x400;
    }
    Actor_anim_step_pose(r);
    Actor_pose_build_yxz((u8 *)r);
}

extern u32 St08_npc_rise_away_handlers[];
/* Per-frame entry of the rise-away NPC: copies pos, fix and rot to pos2, fix2 and rot2, then runs state f08 of its
 * table St08_npc_rise_away_handlers (slot 0 Stg_npc_rise_away_init, slot 1 Stg_npc_rise_away_step). */
void Stg_npc_rise_away_run(StgRec *rec) {
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    PS1_FN(StgFn, St08_npc_rise_away_handlers[rec->f08])(rec);
}

/* Calls Stg_talk_npc_setup, Actor_anim_select_yaw_pose(rec, 3, rand() & 3), Stg_set_slot01_flags(rec, 1) and
 * Stg_set_slot2_flag(rec, 0). Then f46 = -0x10, f74 = 1, pos.y -= 0x50, f20 = pos.y << 16, f08++ and
 * Sound_queue_command_at(0x109, &pos).
 * Slot 0 of the rise-away actor's two-entry state table St08_npc_rise_away_handlers (slot 1 Stg_npc_rise_away_step): starts it 0x50 up and rising, with the take-off sound 0x109. */
void Stg_npc_rise_away_init(StgRec *rec) {
    u16 lowered_y;
    u8 next_step; /* codegen: a byte copy of f08 + 1 (addiu, then sb); an s32 or u32 local changes 8 lines */

    Stg_talk_npc_setup(rec);
    Actor_anim_select_yaw_pose((u8 *) rec, 3, rand() & 3);
    Stg_set_slot01_flags((u8 *) rec, 1U);
    Stg_set_slot2_flag((u8 *) rec, 0U);
    next_step = rec->f08 + 1;
    rec->vel_y = -0x10;
    rec->f74 = 1;
    lowered_y = rec->pos.y - 0x50;
    rec->pos.y = lowered_y;
    rec->f20 = (u32) lowered_y << 0x10;
    rec->f08 = next_step;
    Sound_queue_command_at(0x109, &rec->pos);
}

/* Per frame: calls Pool_defer_class20_free(rec) when pos.y, compared as unsigned, is below
 * Record_height_probe(rec) - 0x7D0 (it does not return). Then f46 -= 0x10; when Stg_npc_move_or_free(rec,
 * &probe) returns 0 in its low byte, calls Actor_anim_tick_b(rec).
 * Slot 1 of the rise-away actor's two-entry state table St08_npc_rise_away_handlers (slot 0 Stg_npc_rise_away_init): speeds the rise up by 0x10 a frame and frees the record 0x7D0 above the ground. */
void Stg_npc_rise_away_step(StgRec *rec) {
    u32 probe;
    u32 floor_y;

    floor_y = (s16) Record_height_probe((u8 *)rec) - 0x7D0;
    probe = floor_y;
    if ((u32) rec->pos.y < floor_y) {
        Pool_defer_class20_free((u8 *)rec);
    }
    rec->vel_y = (s16) (rec->vel_y - 0x10);
    if (!(Stg_npc_move_or_free(rec, &probe) & 0xFF)) {
        Actor_anim_tick_b(rec);
    }
}

extern u32 St08_fade_message_actor_states[];
/* Copies pos, fix and rot to pos2, fix2 and rot2, calls St08_fade_message_actor_states[f08](rec) and, when mask 0x02
 * of f00 is set, Shadow_queue_actor(rec, 0x30, 0x200, 0). Then when state is nonzero calls
 * Actor_anim_tick_b(rec); else state++. */
void Stg_state_dispatch_frame_update_a(ObjHdr *h) {
    ((StgMove *)h)->pos2 = ((StgMove *)h)->pos;
    ((StgMove *)h)->fix2 = ((StgMove *)h)->fix;
    ((StgMove *)h)->rot2 = ((StgMove *)h)->rot;
    PS1_FN(StgFn, St08_fade_message_actor_states[((StgRec *)h)->f08])((StgRec *)h);
    if (((StgRec *)h)->f00 & 2) {
        Shadow_queue_actor((u8 *)(StgRec *)h, 0x30, 0x200, 0);
    }
    if (((StgRec *)h)->state != 0) {
        Actor_anim_tick_b((StgRec *)h);
        return;
    }
    ((StgRec *)h)->state++;
}

void St08_init_fade_message_actor(StgRec *);

/* Per frame: a switch on f09. Case 0 calls St08_init_fade_message_actor and f09++. Case 1 when Fade_timer is 0:
 * Moji_start_stage_message(0, 3) and f09++; then falls through to case 2, which calls Actor_move_by_heading(rec,
 * 0x90, 0, 0). */
void St08_step_actor_motion_with_fade_message(StgRec *r) {
    switch (r->f09) {
    case 0:
        St08_init_fade_message_actor(r);
        r->f09 = r->f09 + 1;
        return;
    case 1:
        if (Fade_timer == 0) {
            Moji_start_stage_message(0, 3);
            r->f09 = r->f09 + 1;
        }
        /* fallthrough */
    case 2:
        Actor_move_by_heading((u8 *)r, 0x90, 0, 0);
        return;
    }
}

/* Init: f54 = 0, f58 = 0, f64 = 0x80, sets mask 0x02 of f00, calls Table_lookup_entry_stage(rec, &f03),
 * sets f158 and the word at +0x15C to 0x02000200 and 0x200, f15E = 0x4210, f78 = 0. Sets pos.y
 * and f20 (<< 16) from Record_height_probe(rec), clears f6E, fB0 and fB2, calls Actor_anim_select_yaw_pose(rec, 2,
 * 0) and sets state = 0. */
void St08_init_fade_message_actor(StgRec *r) {
    s32 y;

    r->rot_x = 0;
    r->rot_z = 0;
    r->f64 = 0x80;
    r->f00 |= 2;
    Table_lookup_entry_stage((u8 *)r, &r->f03);
    r->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(r, 0x200, 0);
    r->f15E = 0x4210;
    r->f78 = 0;
    y = Record_height_probe((u8 *)r);
    r->pos.y = y;
    r->f20 = (s32)((u32)y << 0x10);
    r->f6E = 0;
    r->fB0 = 0;
    r->fB2 = 0;
    Actor_anim_select_yaw_pose((u8 *)r, 2, 0);
    r->state = 0;
}

extern u32 St08_introduction_actor_states[];

typedef void StgFnPA(StgRec *, u32);
void Shadow_queue_actor(u8 *actor, s32 flags8, s32 div64, s32 top2);
void Actor_anim_tick_b(void *);

/* Copies the eight bytes at +0x14 to +0x2C, fix to fix2, f28 to f40 and the eight bytes at +0x54
 * to +0x5C. Calls St08_introduction_actor_states[f08](rec, f28), then when mask 0x02 of f00 is set
 * Shadow_queue_actor(rec, 0x30, 0x200, 0). Then when state is nonzero calls Actor_anim_tick_b(rec); else
 * state++. */
void Stg_state_dispatch_frame_update_b(ObjHdr *obj) {
    u32 param;
    u8 state; /* NEEDED: widening to u32 or s32 changes 1 line. */

    s32 fx;
    s32 fy;
    s32 fz;

    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    fx = ((StgMove *)obj)->fix.x;
    fy = ((StgMove *)obj)->fix.y;
    fz = ((StgMove *)obj)->fix.z;
    param = ((StgRec *)obj)->f28;
    ((StgMove *)obj)->fix2.x = fx;
    ((StgMove *)obj)->fix2.y = fy;
    ((StgMove *)obj)->fix2.z = fz;
    ((StgRec *)obj)->f40 = param;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    PS1_FN(StgFnPA, St08_introduction_actor_states[((StgRec *)obj)->f08])((StgRec *)obj, param);
    if (((StgRec *)obj)->f00 & 2) {
        Shadow_queue_actor((u8 *)obj, 0x30, 0x200, 0);
    }
    state = ((StgRec *)obj)->state;
    if (state != 0) {
        Actor_anim_tick_b(obj);
        return;
    }
    ((StgRec *)obj)->state = state + 1;
}
