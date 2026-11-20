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

/* Calls Nearobj_mask_clear(f0D); f0B = 0; f08 += 1; func_8001A050(0x12B, &pos). */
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
/* Proposed Shl07_attraction_speeds; deferred with the body-edit lint rollback. */
extern s16 D_800D8C30[];
s32 func_8004B5CC(StgPos *dst, StgPos *src, s32 arg2, void *arg3);

/* Per frame: f0B++. obj = the PL_WORK func_80036294(f0C) returns; near = its pos; r =
 * func_80037634(D_800B51B0, 7); speed = D_800D8C30[D_800B56E0]. Loops over the 0x40 entries of
 * D_800A3B40 (0x48 bytes apart); for an entry whose kind byte (read signed) is nonzero, f2 == 0x87
 * and f08 < 5, it skips the entry unless each axis of near - f38 lies in -r..r and the squared
 * distance is below r * r. For an entry that passes: dir = the normalised (near - f38)
 * (VectorNormalS); with speed > 0, f38.x and f38.z move by (dir * speed) >> 12 and f38 is then run
 * through func_8004B5CC(&cur, &old, 1, D_8008A310 + f0A * 0xC); with speed <= 0, f38 is set to
 * near minus ((rand() & 0x1F) - 0x10) times dir >> 12 on x and z, y = near.y - 0x8C,
 * and the loop stops. After the loop: when obj->f170 == 7, the halfword at obj+0x532 is tested; if
 * it is 0, func_8001A008(0x12C, 0, 0) and then falls to func_80031930(rec); otherwise it is
 * decremented unless it is 0x7FFF and, if the byte at obj+0x100 is above D_80089ADA,
 * func_8001A008(0x12C, 0, 0) and then func_80031930(rec), else the function returns. When f170 is
 * not 7 it calls func_80031930(rec) directly. */
/* Moves nearby variant-0x87 effects toward the owner using the selected radius and speed.
 * A nonpositive speed relocates one effect; positive speed applies collision-adjusted motion.
 * Updates the owner timer and releases this shell when its activity gates fail. */
/* Proposed Shl07_attract_effects; deferred because the rename selects lint that needs a body edit. */
void func_800D888C(StgRec *rec) {
    StgPos near;
    StgPos dir;
    StgPos old;
    StgPos cur;
    VECTOR vec;
    PL_WORK *obj;
    StgFx *fx;
    s32 r;
    s32 speed;
    u32 i; /* unsigned: the loop test is sltiu */
    s16 timer;

    rec->f0B++;
    obj = (PL_WORK *)func_80036294(rec->f0C);
    near = obj->pos;
    r = func_80037634(D_800B51B0, 7);
    speed = D_800D8C30[D_800B56E0];
    for (i = 0; i < 0x40; i++) {
        fx = (StgFx *)(D_800A3B40 + i * 0x48); /* PS1-layout */
        if (*(s8 *)&fx->kind != 0 /* lb: kind is read signed here */ && fx->f2 == 0x87 && fx->f08 < 5) {
            dir = fx->f38;
            vec.vx = near.x - dir.x;
            if ((u32)(r * 2) < (u32)(vec.vx + r)) {
                continue;
            }
            vec.vy = near.y - dir.y;
            if ((u32)(r * 2) < (u32)(vec.vy + r)) {
                continue;
            }
            vec.vz = near.z - dir.z;
            if ((u32)(r * 2) < (u32)(vec.vz + r)) {
                continue;
            }
            if ((u32)(vec.vx * vec.vx + vec.vy * vec.vy + vec.vz * vec.vz) < (u32)(r * r)) {
                VectorNormalS(&vec, (SVECTOR *)&dir);
                old = fx->f38;
                if (speed > 0) {
                    fx->f38.x = fx->f38.x + ((dir.x * speed) >> 12);
                    fx->f38.z = fx->f38.z + ((dir.z * speed) >> 12);
                    cur = fx->f38;
                    func_8004B5CC(&cur, &old, 1, D_8008A310 + fx->f0A * 0xC);
                    fx->f38.x = cur.x;
                    fx->f38.y = cur.y;
                    fx->f38.z = cur.z;
                } else {
                    fx->f38.x = near.x - ((dir.x * ((rand() & 0x1F) - 0x10)) >> 12);
                    fx->f38.y = near.y - 0x8C;
                    fx->f38.z = near.z - ((dir.z * ((rand() & 0x1F) - 0x10)) >> 12);
                    break;
                }
            }
        }
    }
    if (obj->f170 == 7) {
        timer = *(s16 *)((u8 *)obj + 0x532); /* PS1-layout */
        if (timer == 0) {
            func_8001A008(0x12C, 0, 0);
        } else {
            if (timer != 0x7FFF) {
                *(s16 *)((u8 *)obj + 0x532) = timer - 1; /* PS1-layout */
            }
            if (*((u8 *)obj + 0x100) > D_80089ADA) { /* PS1-layout */
                func_8001A008(0x12C, 0, 0);
            } else {
                return;
            }
        }
    }
    func_80031930((u8 *)rec);
}

/* Empty: the body does nothing. */
/* Empty shell hook with no arguments or side effects.
 * Its intended operation is unknown, so its address name is retained. */
void func_800D8C20(void) {}
