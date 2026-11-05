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

/* Runs the shell state selected by f08 through its local handler table.
 * Called by the shell overlay entry table; the shell operation is in its state handlers.
 * Proposed Stg_dispatch_state; family copies outside this pool. */
void func_800D8804(StgRec *obj) {
    PS1_FN(StgFn, Shl07_state_handlers[obj->f08])(obj);
}

/* Clears the near-object mask and frame counter, then enters the attraction state.
 * Queues the start sound; runs as state 0.
 * Proposed Shl07_initialize_attraction; unused frame space has only an other-overlay witness. */
void func_800D8840(StgRec *rec) {
    /* unused frame slot shared with the sibling functions shl_04:Shl04_initialize_follow (in other stage overlays): the same 48 B frame, registers saved at sp+40/44, unused local area sp+16..39 */
    s32 shared_frame_slot[6]; /* unused: the original's frame is 0x18 bytes larger than the C needs */
    Nearobj_mask_clear(rec->f0D);
    rec->f0B = 0;
    rec->f08 = rec->f08 + 1;
    func_8001A050(0x12B, &rec->pos);
}

extern u8 D_80089ADA;
extern u8 D_8008A310[];
extern u8 D_800A3B40[];
extern s8 D_800B56E0;
extern s16 Shl07_attraction_speeds[];
void func_8004B5CC(StgPos *dst, StgPos *src, s32 arg2, u8 *arg3);

/* Moves nearby variant-0x87 effects toward the owner using the selected radius and speed.
 * A nonpositive speed relocates one effect; positive speed applies collision-adjusted motion.
 * Updates the owner timer and releases this shell when its activity gates fail. */
void Shl07_attract_effects(StgRec *rec) {
    StgPos owner_pos;
    StgPos direction;
    StgPos previous_pos;
    StgPos next_pos;
    VECTOR delta;
    PL_WORK *owner;
    StgFx *fx;
    s32 radius;
    s32 speed;
    u32 i; /* unsigned: the loop test is sltiu */
    s16 timer;

    rec->f0B++;
    owner = (PL_WORK *)func_80036294(rec->f0C);
    owner_pos = owner->pos;
    radius = func_80037634(D_800B51B0, 7);
    speed = Shl07_attraction_speeds[D_800B56E0];
    for (i = 0; i < 0x40; i++) {
        fx = (StgFx *)(D_800A3B40 + i * 0x48); /* PS1-layout */
        if (*(s8 *)&fx->kind != 0 /* lb: kind is read signed here */ && fx->f2 == 0x87 && fx->f08 < 5) {
            direction = fx->f38;
            delta.vx = owner_pos.x - direction.x;
            if ((u32)(radius * 2) < (u32)(delta.vx + radius)) {
                continue;
            }
            delta.vy = owner_pos.y - direction.y;
            if ((u32)(radius * 2) < (u32)(delta.vy + radius)) {
                continue;
            }
            delta.vz = owner_pos.z - direction.z;
            if ((u32)(radius * 2) < (u32)(delta.vz + radius)) {
                continue;
            }
            if ((u32)(delta.vx * delta.vx + delta.vy * delta.vy + delta.vz * delta.vz) < (u32)(radius * radius)) {
                VectorNormalS(&delta, (SVECTOR *)&direction);
                previous_pos = fx->f38;
                if (speed > 0) {
                    fx->f38.x = fx->f38.x + ((direction.x * speed) >> 12);
                    fx->f38.z = fx->f38.z + ((direction.z * speed) >> 12);
                    next_pos = fx->f38;
                    func_8004B5CC(&next_pos, &previous_pos, 1, D_8008A310 + fx->f0A * 0xC);
                    fx->f38.x = next_pos.x;
                    fx->f38.y = next_pos.y;
                    fx->f38.z = next_pos.z;
                } else {
                    fx->f38.x = owner_pos.x - ((direction.x * ((rand() & 0x1F) - 0x10)) >> 12);
                    fx->f38.y = owner_pos.y - 0x8C;
                    fx->f38.z = owner_pos.z - ((direction.z * ((rand() & 0x1F) - 0x10)) >> 12);
                    break;
                }
            }
        }
    }
    if (owner->f170 == 7) {
        timer = *(s16 *)((u8 *)owner + 0x532); /* PS1-layout */
        if (timer == 0) {
            func_8001A008(0x12C, 0, 0);
        } else {
            if (timer != 0x7FFF) {
                *(s16 *)((u8 *)owner + 0x532) = timer - 1; /* PS1-layout */
            }
            if (*((u8 *)owner + 0x100) > D_80089ADA) { /* PS1-layout */
                func_8001A008(0x12C, 0, 0);
            } else {
                return;
            }
        }
    }
    func_80031930((u8 *)rec);
}

/* Empty shell hook with no arguments or side effects.
 * Its intended operation is unknown, so its address name is retained. */
void func_800D8C20(void) {}
