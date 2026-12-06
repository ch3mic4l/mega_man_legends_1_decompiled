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
/* A scripted scene step on the player, driven by the step byte +2 of the record (the halfword at +8 is its timer): step 0/1 parks the player
 * (kind 3, +9 = 1, fBD bit 0x10) at the fixed position (0x258, -0x301, 0x834) with heading 0x990 and the mode byte +0x448 = 0x30; step 2 waits
 * for scene flag 0x607, clears it and times 0x20; step 3 counts the timer down, then mode 0xD and 0x10 more; step 4 counts down turning the
 * heading by -0x30 a frame, then mode 0x30 and scene flag 0x608 is cleared. Each finished step advances +2. */
void St06_step_stage_flag_607_turn(StgRec *r) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s32 timer;

    switch ((s8)r->f02) {
    case 0:
        r->f02++;
        /* fallthrough */
    case 1:
        pl->kind = 3;
        pl->f09 = 1;
        pl->savedFix.x = 0x02580000;
        pl->savedFix.y = 0xFCFF0000;
        pl->savedFix.z = 0x08340000;
        pl->fBD |= 0x10;
        func_80030150(((PlSavedMotionArr *)pl)->savedFix.values, ((PlSavedMotionArr *)pl)->savedPos.values);
        pl->savedRot.y = 0x990;
        pl->savedRot.x = 0;
        pl->savedRot.z = 0;
        pl->f448 = 0x30;
        r->f02++;
        break;
    case 2:
        if (Sce_flag_test(0x607) != 0) {
            Sce_flag_clear(0x607);
            STG_SET_BYTE_PAIR(r->f08, r->f09, 0x20, 0);
            r->f02++;
        }
        break;
    case 3:
        timer = *(u16 *)((u8 *)r + 0x8) - 1; /* PS1-layout: a halfword over f08 and f09 */
        STG_SET_BYTE_PAIR_HALF(r->f08, r->f09, timer);
        if ((s32)((u32)timer << 16) == 0) { /* the original tests the halfword shifted up, as St06_step_timed_actor_mode_flag_609 does */
            pl->f448 = 0xD;
            STG_SET_BYTE_PAIR(r->f08, r->f09, 0x10, 0);
            r->f02++;
        }
        break;
    case 4:
        timer = *(u16 *)((u8 *)r + 0x8) - 1; /* PS1-layout: a halfword over f08 and f09 */
        STG_SET_BYTE_PAIR_HALF(r->f08, r->f09, timer);
        if ((s32)((u32)timer << 16) == 0) { /* the original tests the halfword shifted up, as St06_step_timed_actor_mode_flag_609 does */
            pl->f448 = 0x30;
            Sce_flag_clear(0x608);
            r->f02++;
        } else {
            pl->savedRot.y = (pl->savedRot.y - 0x30) & 0xFFF;
        }
        break;
    case 5: /* the jump table has six entries */
        break;
    }
}

/* Five-step sequence on the record at St06_spawned_slot_3_actor, stepped by r->f02 (+0x02): step 0 sets its f56 (+0x56) to 0x200;
 * steps 1..3 each wait for Sce_flag_test(0x608) and then clear that flag (Sce_flag_clear) and set the record's f09 (+0x09),
 * zero its state halfword (+0x0A..0x0B) and move to the next step (step 1 also calls func_8001DA8C(0x607) and sets f0D = 0,
 * step 2 clears 0x607 and sets f0D = 1, f56 = 0, step 3 sets f09 = 1 and calls func_80053A08(0, 0xB));
 * step 4 waits until mask 0x08000000 of D_80098A58 is clear, calls func_8001DA8C(0x604) and advances. */
void St06_step_flag_608_actor_modes(StgRec *r) {
    StgRec *s = PS1_P(StgRec, St06_spawned_slot_3_actor);

    switch ((s8)r->f02) {
    case 0:
        s->f56 = 0x200;
        r->f02++;
        break;
    case 1:
        if (Sce_flag_test(0x608U) != 0) {
            Sce_flag_clear(0x608U);
            func_8001DA8C(0x607U);
            s->f09 = 3;
            ((StgStateHw *)s)->state_f0B = 0; /* PS1-layout: a halfword over state and f0B */
            s->f0D = 0;
            r->f02++;
        }
        break;
    case 2:
        if (Sce_flag_test(0x608U) != 0) {
            Sce_flag_clear(0x608U);
            Sce_flag_clear(0x607U);
            s->f09 = 3;
            ((StgStateHw *)s)->state_f0B = 0; /* PS1-layout: a halfword over state and f0B */
            s->f0D = 1;
            s->f56 = 0;
            r->f02++;
        }
        break;
    case 3:
        if (Sce_flag_test(0x608U) != 0) {
            Sce_flag_clear(0x608U);
            s->f09 = 1;
            ((StgStateHw *)s)->state_f0B = 0; /* PS1-layout: a halfword over state and f0B */
            func_80053A08(0, 0xB);
            r->f02++;
        }
        break;
    case 4:
        if (!(D_80098A58 & 0x08000000)) {
            func_8001DA8C(0x604U);
            r->f02++;
        }
        break;
    }
}

/* Three-step sequence on r (step at +0x02, halfword counter at +0x08), acting on the record at St06_spawned_slot_4_actor: step 0 loads the
 * counter with 0x258 and falls into step 1, which counts it down each call; at zero it sets the record's f09 (+0x09) to 2,
 * zeroes its state halfword (+0x0A..0x0B) and advances; step 2 waits for Sce_flag_test(0x609), clears that flag
 * (Sce_flag_clear) and advances. */
void St06_step_timed_actor_mode_flag_609(StgRec *r) {
    s32 phase;
    u32 remaining;
    StgRec *d;

    d = PS1_P(StgRec, St06_spawned_slot_4_actor);
    /* (s8) kept: without it 1 differing line (formlint) */
    phase = (s8)r->f02;
    switch (phase) {
    case 0:
        STG_SET_BYTE_PAIR(r->f08, r->f09, 0x58, 0x2);
        r->f02 = r->f02 + 1;
        /* fallthrough */
    case 1:
        remaining = *(u16 *)((u8 *)r + 0x8) - 1; /* PS1-layout: a halfword over f08 and f09 */
        STG_SET_BYTE_PAIR_HALF(r->f08, r->f09, remaining);
        if ((s32)((u32)remaining << 16) == 0) {
            d->f09 = 2;
            ((StgStateHw *)d)->state_f0B = 0; /* PS1-layout: a halfword over state and f0B */
            r->f02 = r->f02 + 1;
        }
        break;
    case 2:
        if (Sce_flag_test(0x609) != 0) {
            Sce_flag_clear(0x609);
            r->f02 = r->f02 + 1;
        }
        break;
    }
}

/* Calls Camera_step_scene_script() and Scene_step_script_record(); h is unused. st06's second copy of
 * Stg_step_camera_and_scene_scripts (text.c), the same body, named by the same-unit suffix rule. */
void Stg_step_camera_and_scene_scripts_b(StgHdlRec *h) {
    Camera_step_scene_script();
    Scene_step_script_record();
}

typedef struct {
    u32 count; /* 0x00: how many 0x14-byte spawn records */
    u32 recs;  /* 0x04: the PS1 address of the records */
} SpawnList8; /* PS1-layout: an 8-byte spawn list of St06_slot_spawn_lists */
PS1_LAYOUT(SpawnList8, 8);
extern SpawnList8 St06_slot_spawn_lists[];
extern u32 St06_spawned_slot_actors[]; /* the actor address of each slot this file spawned */

/* Spawns every record of spawn list `which` of St06_slot_spawn_lists with Scene_spawn_record, copies each slot's actor address from Scene_slot_actors
 * to St06_spawned_slot_actors, clears bit 0x20 of the actor's byte +6 and flags the slot in the mask St06_spawned_slot_mask (bit 31 - slot). */
void St06_spawn_list_into_slots(s32 which) {
    SpawnList8 *list = &St06_slot_spawn_lists[(s8)which]; /* the caller passes a byte-sized list number */
    s16 i = 0; /* halfword counter: the original sign-extends it each turn (s32 changes 37 lines and shrinks the function from 236 to 220 bytes) */
    s32 slot;
    u32 addr;

    if (list->count != 0) {
        do {
            u8 *rec = PS1_P(u8, i * 0x14 + list->recs); /* PS1-layout: 0x14-byte spawn records; the index first as the original adds it */
            slot = rec[0]; /* PS1-layout: byte 0 of the spawn record is its actor slot */
            Scene_spawn_record(rec);
            i++;
            addr = St06_spawned_slot_actors[slot] = Scene_slot_actors[slot];
            PS1_P(StgRec, addr)->f06 &= 0xDF;
            St06_spawned_slot_mask |= (1U << 31) >> slot;
        } while ((u32)i < list->count);
    }
}

/* For every actor this file's spawn lists placed (St06_spawn_list_into_slots), calls Stg_run_queued_obj_slot for slot 0, 1, 2, ... while the
 * spawned-slot mask St06_spawned_slot_mask is non-zero (re-read after every call). Each call sets that actor's state f08 to 2, runs its
 * class handler once and clears its mask bit. Stg_city_hall_step_three_actor_scene calls it at its end. */
void St06_set_spawned_actors_state_2(void) {
    s32 i;

    i = 0;
    if (St06_spawned_slot_mask != 0) {
        do {
            Stg_run_queued_obj_slot(i);
            i += 1;
        } while (St06_spawned_slot_mask != 0);
    }
}

extern u32 St06_spawned_slot_actors[]; /* the actor address of each slot this file spawned */

/* Runs slot `which` of this file's actors (state 2) if its bit is set in the mask St06_spawned_slot_mask (bit 31 - slot): a class-0x20 actor (Pool_class_of_id of its byte +1)
 * gets state 2 and its handler from main's table at scratchpad +0x58 (row byte +2, entry byte +4), a class-0x60 one state 2 and the handler at
 * scratchpad +0x60 (entry byte +2); then the slot's mask bit is cleared. */
void Stg_run_queued_obj_slot(s8 which) {
    StgRec *rec;
    s32 cls;
    s32 kind;
    u32 *tab;

    if (St06_spawned_slot_mask & ((1U << 31) >> which)) {
        rec = PS1_P(StgRec, St06_spawned_slot_actors[which]);
        cls = Pool_class_of_id(rec->f01);
        switch (cls) {
        case 0x20:
            /* read before the state store, as the original does, and again in case 0x60: one read before the switch, kept in the s32
             * `kind`, gives 13 differing lines, 256 -> 252 B; kept in a u8 local (formlint's variant), 15 lines, 256 -> 264 B */
            kind = rec->f02;
            rec->f08 = 2;
            tab = PS1_P(u32, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)))[kind]);
            PS1_FN(ObjCall, tab[rec->f04])((ObjHdr *)rec);
            break;
        case 0x60:
            rec->f08 = 2;
            PS1_FN(ObjCall, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)))[rec->f02])((ObjHdr *)rec);
            break;
        }
        St06_spawned_slot_mask &= ~((1U << 31) >> which);
    }
}

/* Fills the 12-byte entry entry_idx (low byte) of the table St06_scene_slots: byte 0 = 1, bytes 2 and 3 = 0, word at +4 =
 * St06_scene_slot_handlers[src_idx & 0xFF]. */
void Stg_scene_slot_start(s32 entry_idx, s32 src_idx) {
    u8 *ent = &St06_scene_slots[(entry_idx & 0xFF) * 0xC];

    ent[0] = 1;
    ent[2] = 0;
    ent[3] = 0;
    *(u32 *)(ent + 4) = St06_scene_slot_handlers[src_idx & 0xFF]; /* PS1-layout */
}

/* Clears byte 0 of the 12-byte entry entry_idx (low byte) in the table St06_scene_slots. */
void Stg_scene_slot_stop(s32 entry_idx) {
    St06_scene_slots[(entry_idx & 0xFF) * 0xC] = 0;
}

/* Initialises the eight 12-byte entries of St06_scene_slots: flags = 0, pad1[0] = the entry index, pad1[1] and pad1[2] = 0;
 * then clears the byte just past the table. */
void Stg_scene_slots_reset(void) {
    ObjSlot *s;
    s32 i;

    i = 0;
    s = (ObjSlot *)St06_scene_slots; /* PS1-layout: the byte table viewed as its 8 slots of 12 bytes */
    do {
        s->flags = 0;
        s->pad1[0] = i;
        s->pad1[1] = 0;
        s->pad1[2] = 0;
        s++;
        i++;
    } while (i < 8);
    *PS1_P(u8, PS1_A(s)) = 0; /* PS1-layout: s is one past the eight slots; the original clears the byte there */
}

/* Runs the handler of a stage record: calls the function that the table St06_city_hall_intro_phases holds at the record's byte f04 (offset 0x04), with the record as its argument. */
/* Calls this record's f04-indexed table entry with the record. */
void Stg_dispatch_f04(StgRec *obj) {
    PS1_FN(StgFn, St06_city_hall_intro_phases[obj->f04])(obj);
}
