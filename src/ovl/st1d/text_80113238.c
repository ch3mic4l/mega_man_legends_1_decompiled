#include "common.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "scene.h"
#include "objhdr.h"
#include "psyq/libc.h"
#include "plwork.h"
#include "ovl/stganim.h"
#include "stgmove.h"
#include "actorhelpers.h"
#include "ovl/st1d_decls.h"
#include "mojislot.h"
s32 func_80042238(u8 *);
void func_80063BC8(s32, s32, s32, s32);
void Stg_interactive_object_setup(StgRec *);
s32 Stg_interactive_object_available(StgRec *);
s32 Stg_interactive_object_facing_test(StgRec *);

/* The state handler of an interactive stage object in st1d (PS1-layout: the group flags are the halfword at +0x308), state byte +8: 0 runs Stg_interactive_object_setup and goes on; 1 picks
 * animation 0, or animation 2 (speed 0x10) with group flag 2 set, by Stg_interactive_object_available; 2 waits until the player is bound to the record (PL_WORK f184) and Stg_interactive_object_facing_test answers
 * nonzero; 3 takes the player (func_80042238, his state 3, animation 0x30, func_8002EE90(0x3FE, 1)) and marks the record; 5 and 8 play animations 1 and 2 with sounds 0x103 and 0x104
 * until the group flag 2 comes up; 7 acts by the signed bytes +0xD, +0xE and +0xC (func_80063BC8, Moji_start_row_message, scene flag 0x400 + byte +0xC); 6 and 9 step the animation,
 * moving on when the signed byte +0xA7 goes negative; 10 releases the player and clears group flag 2, back to state 1. Every state ends with func_80051B68 and the
 * effect func_800341BC (0x28) with the group's word at +0x320, cleared afterwards. */
#ifdef NON_MATCHING
/* FUNCTIONAL: the matching form needs the state 7 multiply followed by division (it only recreates scheduling) and the carry
 * temporary `next` holding the state byte across the f00 and f06 stores (carry-temp, refused 2026-11-02). */
void Stg_interactive_object_state(StgRec *rec) {
    PL_WORK *pl;
    u8 next;
    StgEffect308 *grp = (StgEffect308 *)((u8 *)rec + 0x308); /* PS1-layout: group flags and effect vector */

    pl = (PL_WORK *)D_800B51B0;
    switch (rec->f08) {
    case 0:
        Stg_interactive_object_setup(rec);
        rec->f08 = rec->f08 + 1;
        /* fallthrough */
    case 1:
        if (Stg_interactive_object_available(rec) & 0xFF) { /* matching form: the low-byte mask of the return value; plain != 0 tests (here and at the two sites below) change the code and shrink the function from 1080 to 1068 bytes */
            func_800322A8((u8 *)rec, 0, 0);
        } else {
            func_800322A8((u8 *)rec, 2, 0x10);
            grp->f308 = grp->f308 | 2;
        }
        rec->f08 = rec->f08 + 1;
        /* fallthrough */
    case 2:
        if (pl->f184 != PS1_A(rec)) {
            break;
        }
        if (Stg_interactive_object_facing_test(rec) & 0xFF) { /* matching form: low-byte mask, as above */
            rec->f08 = rec->f08 + 1;
        } else {
            pl->f184 = 0;
        }
        break;
    case 3:
        if (func_80042238((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 0;
            pl->f448 = 0x30;
            PS1_SET_BYTE_QUAD(pl->f0C, pl->f0D, pl->f0E, pl->f0F, 0, 0, 0, 0);
            func_8002EE90(0x3FE, 1);
            next = rec->f08 + 1;
            rec->f00 = rec->f00 | 1;
            rec->f06 = rec->f06 | 1;
            rec->f08 = next;
        }
        break;
    case 4:
        rec->f08 = rec->f08 + 1;
        break;
    case 5:
        if (!(grp->f308 & 2)) {
            func_800322A8((u8 *)rec, 1, 0);
            func_8001A050(0x103, &rec->pos);
        } else {
            rec->f08 = rec->f08 + 1;
        }
        rec->f08 = rec->f08 + 1;
        break;
    case 7:
        if (Stg_interactive_object_available(rec) & 0xFF) { /* matching form: low-byte mask, as above */
            s8 v = rec->f0D; /* matching form: a signed byte local (an s32 local compiles to different registers) */

            if (v == 0) {
                func_80063BC8(PS1_A(&rec->pos), 2, 0, (s8)rec->f0E);
            } else if (v == 1) {
                func_80063BC8(PS1_A(&rec->pos), 2, 0, 0);
            } else if (v & 0x80) {
                s32 n = ((u32)(v & 0x7F) << 8) | rec->f0E;

                Moji_start_row_message(2, 1, n, 0);
                func_8001DA8C((s8)rec->f0C + 0x400);
            } else if ((s8)rec->f0E == -1) {
                Moji_start_row_message(2, 2, 0, 0);
            } else {
                s32 c = (s8)rec->f0C;

                if (c == 0x40 || c == 0x42) {
                    func_80063BC8(PS1_A(&rec->pos), 2, 0, 0xC);
                } else {
                    Moji_start_row_message(2, 0, rec->f0E, 0);
                }
                func_8001DA8C((s8)rec->f0C + 0x400);
                pl->f448 = 0x35;
            }
        } else {
            Moji_start_row_message(2, 2, 0, 0);
        }
        rec->f08 = rec->f08 + 1;
        break;
    case 8:
        if (D_80098A58 & 0x08000000) {
            break;
        }
        if (!(grp->f308 & 2)) {
            func_800322A8((u8 *)rec, 2, 0);
            func_8001A050(0x104, &rec->pos);
        } else {
            rec->f08 = rec->f08 + 1;
        }
        rec->f08 = rec->f08 + 1;
        break;
    case 6:
    case 9:
        if (rec->fA7 < 0) {
            rec->f08 = rec->f08 + 1;
        }
        func_80032488(rec);
        break;
    case 10:
        func_8002EE90(0x3FE, 2);
        func_80042314((u8 *)pl);
        pl->f184 = 0;
        pl->f00 = pl->f00 | 2;
        grp->f308 = grp->f308 & 0xFFFD;
        rec->f08 = 1;
        break;
    }
    func_80051B68((u8 *)rec, 1, 0, 0);
    func_800341BC((u8 *)&rec->pos, 0x28, 0, 0x8000, rec->f01, (u8 *)&grp->f320, 0x04000000, 0, 0x80);
    STG_SET_HALF_PAIR(grp->f320.vx, grp->f320.vy, 0, 0);
}
#else
INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_80113238", Stg_interactive_object_state);
#endif

/* PS1-layout: the sub-record at +0x308 supplies the halfword at +0x16 and the word at +0x4 to a call and takes a zero word at
 * +0x18; the handler Subcity_interactive_actor_states[byte +0x8] runs on the record, and the halfword at +0x308 is set or cleared by bit 0.
 * Slot 1 of the interactive object's two-entry table Subcity_actor_slot_handlers (slot 0 Stg_interactive_object_state): its per-frame run through the five-entry f08 table. */
void Stg_interactive_object_run(StgRec *h) {
    u8 *record_bytes = (u8 *)h;
    u8 *subrecord_bytes;

    ((StgRec *)record_bytes)->fAD = ((StgRec *)record_bytes)->fAC;
    subrecord_bytes = record_bytes + 0x308; /* PS1-layout: an untyped sub-record at +0x308 reached through a byte pointer (record_bytes is a u8 * parameter) */
    ((StgRec *)record_bytes)->f15E = 0x4210;
    if (((StgRec *)record_bytes)->f08 != 0) {
        if (func_8003648C(&record_bytes[0x328], record_bytes) != 0) { /* PS1-layout: the address of f328 passed to func_8003648C as a byte pointer */
            ((StgRec *)record_bytes)->f308 = ((StgRec *)record_bytes)->f308 | 1;
        } else {
            ((StgRec *)record_bytes)->f308 = ((StgRec *)record_bytes)->f308 & 0xFFFE;
        }
    }
    PS1_FN(StgFn, Subcity_interactive_actor_states[((StgRec *)record_bytes)->f08])((StgRec *)record_bytes);
    if (((StgRec *)record_bytes)->f08 == 0) {
        func_80051B68(record_bytes, 1, -1, 0x01000000);
    } else {
        func_800341BC(&subrecord_bytes[8] /* PS1-layout: an untyped sub-record at +0x308 reached through a byte pointer (record_bytes is a u8 * parameter) */, *(s16 *)&subrecord_bytes[0x16] /* PS1-layout: an untyped sub-record at +0x308 reached through a byte pointer (record_bytes is a u8 * parameter) */, 0, 0x8000, ((StgRec *)record_bytes)->f01, &subrecord_bytes[0x18] /* PS1-layout: an untyped sub-record at +0x308 reached through a byte pointer (record_bytes is a u8 * parameter) */, *(s32 *)&subrecord_bytes[0x4] /* PS1-layout: an untyped sub-record at +0x308 reached through a byte pointer (record_bytes is a u8 * parameter) */, 0, 0);
    }
    if (((StgRec *)record_bytes)->fAD == (u8)((StgRec *)record_bytes)->fAC) {
        func_80032488(record_bytes);
    }
    *(u32 *)&subrecord_bytes[0x18] = 0; /* PS1-layout: an untyped sub-record at +0x308 reached through a byte pointer (record_bytes is a u8 * parameter) */
}

extern u32 D_8008CE74;

/* A timed step handler (state byte +9). 0 runs Stg_interactive_object_setup and animation 0; 1 waits until the player is bound to the record and Stg_interactive_object_facing_test answers nonzero (else releases him);
 * 3 starts text slot 4, animation 1 and sound 0x103, then 4 releases the player and sets the counter (byte +0xA) to 1; 5 counts it down and at 0 resets to state 1 with
 * counter 0x2D and the group word 0x048C0002. The same function as st09 Stg_interactive_object_talk (identical asm, F164).
 * Slot 0 of the interactive object's f08 table Subcity_interactive_actor_states: waits to be the player's selection, then shows text slot 4. */
void Stg_interactive_object_talk(StgRec *rec) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    StgHalves308 *grp = (StgHalves308 *)((u8 *)rec + 0x308); /* PS1-layout; D7 R1 (2026-11-11): one use, the pair store in state 5; the asm forms it once at the top (addiu a0, s0, 0x308 in the delay slot of the f09 range test) */

    switch (rec->f09) {
    case 0:
        Stg_interactive_object_setup(rec);
        func_800322A8((u8 *)rec, 0, 0);
        rec->f09 = rec->f09 + 1;
        break;
    case 1:
        if (pl->f184 == PS1_A(rec)) {
            if (Stg_interactive_object_facing_test(rec) & 0xFF) { /* matching form: low-byte mask (a full-width test changes 11 lines and shrinks the function from 352 to 348 bytes) */
                rec->f09 = rec->f09 + 1;
            } else {
                pl->f184 = 0;
            }
        }
        break;
    case 2:
        rec->f09 = rec->f09 + 1;
        break;
    case 3:
        func_8005382C(4, D_8008CE74, -1);
        func_800322A8((u8 *)rec, 1, 0);
        func_8001A050(0x103, &rec->pos);
        rec->f09 += 1;
        /* fallthrough */
    case 4:
        pl->f184 = 0;
        rec->state = 1;
        rec->f09 = rec->f09 + 1;
        break;
    case 5:
        rec->state = rec->state - 1; /* reread below, not cached in a local: a local changes 8 lines and shrinks the function from 352 to 348 bytes */
        if (rec->state == 0) {
            rec->f08 = 1;
            rec->f09 = 0;
            rec->state = 0x2D;
            STG_SET_HALF_PAIR(grp->f4, grp->f6, 2, 0x48C);
        }
        break;
    }
}

void Stg_interactive_object_take_damage(StgRec *);
/* Switch on f09. Case 0: f09 += 1, then falls into case 1. Case 1: decrements the byte at +0xA and,
 * when it reaches 0, sets f08 to 3 and f09 to 0. Calls Stg_interactive_object_take_damage(rec) in every case.
 * Slot 1 of the interactive object's f08 table Subcity_interactive_actor_states: ticks its countdown and steps on when it runs out; damage through Stg_interactive_object_take_damage. */
void Stg_interactive_object_countdown(StgRec *rec) {
    u8 step = rec->f09;
    u8 left; /* kept u8: u32 or s32 gives 5 differing lines (112 -> 108 B) */

    switch (step) {
    case 0:
        rec->f09 = step + 1;
    case 1:
        left = *((u8 *)rec + 0xA) - 1; /* PS1-layout: the countdown byte past f09 */
        *((u8 *)rec + 0xA) = left; /* PS1-layout */
        if (left == 0) {
            rec->f08 = 3;
            rec->f09 = 0;
        }
        break;
    }
    Stg_interactive_object_take_damage(rec);
}

s32 Stg_interactive_object_spawn_ahead(StgRec *);
/* The same function as st09's Stg_interactive_object_spawn_three (identical asm: tools/families.py). */
/* Waits for the group flag, then alternates allocation attempts through
 * Stg_interactive_object_spawn_ahead with four-step waits. Finally selects f08 = 1 and calls the
 * damage helper on every step; the actor identity is unknown.
 * Slot 3 of the interactive object's five-entry f08 table Subcity_interactive_actor_states (slot 0 Stg_interactive_object_talk, slot 1 Stg_interactive_object_countdown): once group flag 1 of +0x308 is set it tries a spawn (Stg_interactive_object_spawn_ahead) on each update until one succeeds (a failed allocation is retried on a later update); each success starts a four-update countdown in state before the next attempt, and after the third spawn's countdown it goes back to slot 1 with state 0x1E. */
void Stg_interactive_object_spawn_three(StgRec *rec) {
    u16 *group_flags;

    group_flags = &rec->f308; /* the original forms this address before the switch (addiu a0,s0,0x308); reading rec->f308 in the case compiles lhu 0x308(s0) instead */
    switch (rec->f09) {
    case 0:
        if (*group_flags & 1) {
            rec->f09 += 1;
        }
        break;
    case 1:
    case 3:
    case 5:
        /* the & 0xFF mask is the original's (andi v0,v0,0xff after the call); without it 10 lines differ and the function shrinks from 220 to 216 bytes */
        if (Stg_interactive_object_spawn_ahead(rec) & 0xFF) {
            rec->state = 4;
            rec->f09 += 1;
        }
        break;
    case 2:
    case 4:
    case 6:
        rec->state -= 1;
        if (rec->state == 0) {
            rec->f09 += 1;
        }
        break;
    case 7:
        rec->f08 = 1;
        rec->f09 = 0;
        rec->state = 0x1E;
        break;
    }
    Stg_interactive_object_take_damage(rec);
}

/* Takes a record from Pool_take_class80_object; when there is one: sets its kind to 5, f2 to 0x80, f3 to 0,
 * copies the 8 bytes at +0x310 of rec to its f38, then calls Stage_pickup_drop_first(rec, &rec->pos) and
 * Pool_defer_class20_free(rec).
 * Slot 4 of the interactive object's f08 table Subcity_interactive_actor_states; Stg_interactive_object_take_damage selects it when f6E <= 0 after a hit. */
void Stg_interactive_object_destroy(StgRec *rec) {
    StgFx *fx = (StgFx *)Pool_take_class80_object();

    if (fx != 0) {
        fx->kind = 5;
        fx->f2 = 0x80;
        fx->f3 = 0;
        fx->f38 = *(StgPos *)((u8 *)rec + 0x310); /* PS1-layout */
        Stage_pickup_drop_first(rec, &rec->pos);
        Pool_defer_class20_free((u8 *)rec);
    }
}

/* Calls Pool_defer_class20_free(rec). */
void St1d_defer_record_3C0_free_3AAC(StgRec *rec) {
    Pool_defer_class20_free((u8 *)rec);
}

/* Readiness test of a stage record: 1 when scene flag 0x400 + f0C is still clear and the
 * signed byte f0E is set (not -1), else 0. Callers test only the low byte. Written as an
 * early return: a single `return a && b` form turns into gcc's store-flag tail. */
s32 Stg_interactive_object_available(StgRec *obj) {
    if (Sce_flag_test(obj->f0C + 0x400) != 0 || (s8)obj->f0E == -1) {
        return 0;
    }
    return 1;
}

s32 Actor_probe_target_direction(u8 *, u8 *, s16 *, s32 *);
/* Copies the 8 bytes at +0x180 of rec to +0xC4, and the player's pos (D_800B51B0 as PL_WORK) to
 * its fC4; with the three halfwords {2, 9, 4} calls Actor_probe_target_direction(rec, D_800B51B0, test_params, result_words) and
 * returns 0 when its result has mask 0x10, else 1. */
s32 Stg_interactive_object_facing_test(StgRec *rec) {
    s32 result_words[4];
    s16 test_params[3];

    *(StgPos *)((u8 *)rec + 0xC4) = *(StgPos *)((u8 *)rec + 0x180); /* PS1-layout */
    ((PL_WORK *)D_800B51B0)->fC4 = ((PL_WORK *)D_800B51B0)->pos;
    test_params[0] = 2;
    test_params[1] = 9;
    test_params[2] = 4;
    if (Actor_probe_target_direction((u8 *)rec, D_800B51B0, test_params, result_words) & 0x10) {
        return 0;
    }
    return 1;
}

/* Reads the word at f320 (vx, vy); when its low 24 bits are nonzero and mask 0x38000000 of the word
 * is set: fB2 = f6E, f6E -= the low 24 bits, f30A = 0xA, and when f6E is <= 0 (s16) f08 = 4 and f09
 * = 0; then f15E = 0x7FFF (inside the outer test, after the inner one).
 * Called each frame by Stg_interactive_object_countdown and Stg_interactive_object_spawn_three; at f6E <= 0 it selects slot 4 (Stg_interactive_object_destroy). */
void Stg_interactive_object_take_damage(StgRec *rec) {
    u32 damage_amount;
    u32 damage_flags;

    damage_flags = *(u32 *)&rec->f320; /* vx and vy as one word */
    damage_amount = damage_flags & (0x1000000 - 1); /* low 24 bits: the damage amount */
    if ((damage_amount != 0) && (damage_flags & 0x38000000)) {
        rec->fB2 = rec->f6E;
        rec->f6E -= damage_amount;
        rec->f30A = 0xA;
        if (rec->f6E <= 0) {
            rec->f08 = 4;
            rec->f09 = 0;
        }
        rec->f15E = 0x7FFF;
    }
}

/* Builds a matrix (words 0x1000 at mtx[0], [2], [4]), calls RotMatrixY with yaw (plus 0x800 when
 * z_extent < 0), and applies it with ApplyMatrixSV to the vector (x = x_offset, y = y_offset, z = -z_extent); when
 * z_extent < 0, x is -x_offset and z is z_extent. The result is stored (as a StgPos) at out_position, which is returned.
 * Stg_interactive_object_setup turns its box corner by the heading f56 with it. */
void *Stg_turn_offset_by_heading(void *out_position, s32 yaw, s16 z_extent, s16 y_offset, s16 x_offset) {
    StgPos in;
    StgPos out;
    s32 mtx[8];
    s16 mirrored_z; /* NEEDED (formlint): local mirrored_z: s16 -> s32: 13 differing lines. */
    s16 mirrored_x; /* NEEDED (formlint): local mirrored_x: s16 -> s32: 6 differing lines, size 224 -> 220 B. */
    s32 adjusted_yaw;

    adjusted_yaw = yaw;
    mirrored_z = z_extent;
    mirrored_x = x_offset;
    if (z_extent < 0) {
        mirrored_z = -z_extent;
        mirrored_x = -x_offset;
        adjusted_yaw += 0x800;
    }
    mtx[0] = 0x1000;
    mtx[1] = 0;
    mtx[2] = 0x1000;
    mtx[3] = 0;
    mtx[4] = 0x1000;
    mtx[5] = 0;
    mtx[6] = 0;
    mtx[7] = 0;
    RotMatrixY(adjusted_yaw, (MATRIX *)mtx);
    in.x = mirrored_x;
    in.y = y_offset;
    in.z = -mirrored_z;
    ApplyMatrixSV((MATRIX *)mtx, (SVECTOR *)&in, (SVECTOR *)&out);
    *(StgPos *)out_position = out;
    return out_position;
}

/* Takes a record from Pool_take_class60_actor and, when there is one, sets it up as kind 6 (flag 3) at
 * rec's position raised by 0x3C (fix = pos << 16), with f64 = rec's f56, f9C = 0x20 and
 * fA0 = 0x10. rec's pos and fix are then restored from pos2/fix2 before
 * func_8001A050(0xB2, &rec->pos). Returns 1 when a record was taken, else 0.
 * Called by Stg_interactive_object_spawn_three (slot 3 of the interactive object's f08 table) once per spawn. */
s32 Stg_interactive_object_spawn_ahead(StgRec *rec) {
    StgRec *spawned;
    StgMove *rec_move;
    StgMove *spawned_move;

    spawned = (StgRec *)Pool_take_class60_actor();
    if (spawned != NULL) {
        spawned_move = (StgMove *)spawned;
        rec_move = (StgMove *)rec;
        spawned->f00 = 3;
        spawned->f02 = 6;
        spawned->f03 = 0;
        func_8002FEA4((u8 *)rec, 0x6E, 0, 0);
        rec_move->pos.y -= 0x3C;
        spawned_move->pos = rec_move->pos;
        spawned_move->fix.x = (s32)((u32)spawned_move->pos.x << 0x10);
        spawned_move->fix.y = (s32)((u32)spawned_move->pos.y << 0x10);
        spawned_move->fix.z = (s32)((u32)spawned_move->pos.z << 0x10);
        spawned->f64 = rec->f56;
        spawned->f9C = 0x20;
        spawned->fA0 = 0x10;
        rec_move->pos = rec_move->pos2;
        rec_move->fix = rec_move->fix2;
        func_8001A050(0xB2, &rec_move->pos);
    }
    return spawned != NULL;
}
