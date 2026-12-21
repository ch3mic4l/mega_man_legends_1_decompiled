#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "psyq/libgte.h"
#include "psyq/libc.h"
#include "actorhelpers.h"
#include "nearobj.h"
#include "plwork.h"
#include "stgqueue.h"

extern u32 Shl07_state_handlers[];

/* Runs the state handler of a stage record: calls the function that the table Shl07_state_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
/* Runs the shell state selected by f08 through its local handler table.
 * Called by the shell overlay entry table; the shell operation is in its state handlers.
 * Family name; the main and stage copies keep their address names (other lanes). */
void Stg_dispatch_state(StgRec *obj) {
    PS1_FN(StgFn, Shl07_state_handlers[obj->f08])(obj);
}

/* Calls Nearobj_mask_clear(f0D); f0B = 0; f08 += 1; Sound_queue_command_at(0x12B, &pos). */
/* Clears the near-object mask and frame counter, then enters the attraction state.
 * Queues the start sound; runs as state 0 of Shl07_state_handlers. Name source: behaviour (the m7-solsw92 r1 proposal). */
/* FAKEMATCH(frame-pad): the unused shared_frame_slot[6] gives the original's 48 B frame (sp+16..39 unused); its only witness is shl_04 Shl04_initialize_follow in another overlay, no same-file sibling (refused 2026-11-04, 2026-11-07) */
void Shl07_initialize_attraction(StgRec *rec) {
    /* Stg_dispatch_state's frame is 24 bytes (ra at sp+16), too small to hold the gap; Shl07_attract_effects (112 B frame) is the
     * only other function with a local area large enough to examine, and it uses the candidate gap sp+16..39, so no sibling witnesses it. */
    s32 shared_frame_slot[6]; /* unused: the original's frame is 0x18 bytes larger than the C needs */
    Nearobj_mask_clear(rec->f0D);
    rec->f0B = 0;
    rec->f08 = rec->f08 + 1;
    Sound_queue_command_at(0x12B, &rec->pos);
}

extern u8 D_80089ADA;
extern u8 StgFx_spray_contact_bounds[];
extern u8 Pool_class80_records[];
extern s8 D_800B56E0;
extern s16 Shl07_attraction_speeds[];
s32 Contact_move_effect(StgPos *dst, StgPos *src, s32 mode, void *bounds);

/* Per frame: f0B++. owner = the PL_WORK Nearobj_lookup_id(f0C) returns; owner_pos = its pos; radius =
 * Weapon_get_slot_range(Player_work, 7); speed = Shl07_attraction_speeds[D_800B56E0]. Loops over the 0x40 entries of
 * Pool_class80_records (0x48 bytes apart); for an entry whose kind byte (read signed) is nonzero, f2 == 0x87
 * and f08 < 5, it skips the entry unless each axis of owner_pos - f38 lies in -radius..radius and the squared
 * distance is below radius * radius. For an entry that passes: dir = the normalised (owner_pos - f38)
 * (VectorNormalS); with speed > 0, f38.x and f38.z move by (dir * speed) >> 12 and f38 is then run
 * through Contact_move_effect(&cur, &old, 1, StgFx_spray_contact_bounds + f0A * 0xC); with speed <= 0, f38 is set to
 * owner_pos minus ((rand() & 0x1F) - 0x10) times dir >> 12 on x and z, y = owner_pos.y - 0x8C,
 * and the loop stops. After the loop: when owner->f170 == 7, the halfword at owner+0x532 is tested; if
 * it is 0, Sound_queue_command(0x12C, 0, 0) and then falls to Pool_defer_child_effect_free(rec); otherwise it is
 * decremented unless it is 0x7FFF and, if the byte at owner+0x100 is above D_80089ADA,
 * Sound_queue_command(0x12C, 0, 0) and then Pool_defer_child_effect_free(rec), else the function returns. When f170 is
 * not 7 it calls Pool_defer_child_effect_free(rec) directly. */
/* Moves nearby variant-0x87 effects toward the owner using the selected radius and speed.
 * A nonpositive speed relocates one effect; positive speed applies collision-adjusted motion.
 * Updates the owner timer and releases this shell when its activity gates fail. */
void Shl07_attract_effects(StgRec *rec) {
    StgPos owner_pos;
    StgPos dir;
    StgPos prev_pos;
    StgPos moved_pos;
    VECTOR to_owner;
    PL_WORK *owner;
    StgFx *effect;
    s32 radius;
    s32 speed;
    u32 i; /* unsigned: the loop test is sltiu */
    s16 timer;
    s32 dx, dy, dz; /* each axis difference, also stored in to_owner for VectorNormalS */

    rec->f0B++;
    owner = (PL_WORK *)Nearobj_lookup_id(rec->f0C);
    owner_pos = owner->pos;
    radius = Weapon_get_slot_range(Player_work, 7);
    speed = Shl07_attraction_speeds[D_800B56E0];
    for (i = 0; i < 0x40; i++) {
        effect = (StgFx *)(Pool_class80_records + i * 0x48); /* PS1-layout */
        if (*(s8 *)&effect->flag != 0 /* lb: kind is read signed here */ && effect->kind == 0x87 && effect->f08 < 5) {
            dir = effect->pos;
            dx = owner_pos.x - dir.x;
            to_owner.vx = dx;
            if ((u32)(radius * 2) < (u32)(dx + radius)) {
                continue;
            }
            dy = owner_pos.y - dir.y;
            to_owner.vy = dy;
            if ((u32)(radius * 2) < (u32)(dy + radius)) {
                continue;
            }
            dz = owner_pos.z - dir.z;
            to_owner.vz = dz;
            if ((u32)(radius * 2) < (u32)(dz + radius)) {
                continue;
            }
            if ((u32)(dx * dx + dy * dy + dz * dz) < (u32)(radius * radius)) {
                VectorNormalS(&to_owner, (SVECTOR *)&dir);
                prev_pos = effect->pos;
                if (speed > 0) {
                    effect->pos.x = effect->pos.x + ((dir.x * speed) >> 12);
                    effect->pos.z = effect->pos.z + ((dir.z * speed) >> 12);
                    moved_pos = effect->pos;
                    Contact_move_effect(&moved_pos, &prev_pos, 1, StgFx_spray_contact_bounds + effect->f0A * 0xC);
                    effect->pos.x = moved_pos.x;
                    effect->pos.y = moved_pos.y;
                    effect->pos.z = moved_pos.z;
                } else {
                    effect->pos.x = owner_pos.x - ((dir.x * ((rand() & 0x1F) - 0x10)) >> 12);
                    effect->pos.y = owner_pos.y - 0x8C;
                    effect->pos.z = owner_pos.z - ((dir.z * ((rand() & 0x1F) - 0x10)) >> 12);
                    break;
                }
            }
        }
    }
    if (owner->f170 == 7) {
        timer = *(s16 *)((u8 *)owner + 0x532); /* PS1-layout */
        if (timer == 0) {
            Sound_queue_command(0x12C, 0, 0);
        } else {
            if (timer != 0x7FFF) {
                *(s16 *)((u8 *)owner + 0x532) = timer - 1; /* PS1-layout */
            }
            if (*((u8 *)owner + 0x100) > D_80089ADA) { /* PS1-layout */
                Sound_queue_command(0x12C, 0, 0);
            } else {
                return;
            }
        }
    }
    Pool_defer_child_effect_free((u8 *)rec);
}

/* Empty: the body does nothing. */
/* Empty shell hook with no arguments or side effects.
 * Its intended operation is unknown, so its address name is retained. */
void func_800D8C20(void) {}
