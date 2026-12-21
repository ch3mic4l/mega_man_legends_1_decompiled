#include "common.h"
#include "actorhelpers.h"
#include "stgmove.h"
#include "ps1ptr.h"
#include "objhdr.h"
#include "actoranim.h"
#include "ovl/stgrec.h"

extern u32 Motion_script_rows[]; /* per-kind tables (rows of addresses, indexed by the record's byte at +3) */
extern u8 Motion_object_collision_bounds[];  /* six signed halfwords with the object collision bounds */
void Motion_step_object(u8 *rec, u8 *sub);
void Table_lookup_entry_stage(u8 *rec, u8 *key);

/* Marks the stage object live, looks up its stage entry and clears the motion fields.
 * Looks up the script by object kind and instance index. An object without a
 * script goes directly to release. Otherwise, advance to the first motion step. */
void Motion_init_object(u8 *obj, u8 *motion) {
    u32 *script_row;
    u32 script;

    /* PS1-layout: object live byte +0, motion constant +0x15C (one word over StgRec f15C/f15E) and pointer field +0x78 */
    obj[0] |= 2;
    Table_lookup_entry_stage(obj, 0);
    ((StgRec *)obj)->scale_xy = 0x4000400;
    *(u32 *)(obj + 0x15C) = 0x42100400;
    *(u32 *)(obj + 0x78) = PS1_A(Motion_object_collision_bounds);
    /* PS1-layout: object motion fields +0x44..+0x64 and word +0x10 */
    *(s16 *)(obj + 0x54) = 0;
    *(s16 *)(obj + 0x58) = 0;
    *(s32 *)(obj + 0x64) = 0;
    *(s32 *)(obj + 0x44) = 0;
    *(s32 *)(obj + 0x48) = 0;
    *(s32 *)(obj + 0x4C) = 0;
    *(s32 *)(obj + 0x50) = 0;
    *(s32 *)(obj + 0x54) = 0;
    *(s32 *)(obj + 0x58) = 0;
    *(s32 *)(obj + 0x10) = 0;
    /* PS1-layout: object kind +0xC and script index +3 */
    script_row = PS1_P(u32, Motion_script_rows[(s8)obj[0xC]]);
    script = script_row[obj[3]];
    *(u32 *)motion = script;
    if (script == 0) {
        /* PS1-layout: object dispatch state at +8 */
        obj[8] = 2;
    } else {
        /* PS1-layout: script index and wait at +4/+6, deltas at +8..+0xE and flags at +0x12/+0x13 */
        *(s16 *)(motion + 4) = 0;
        *(s16 *)(motion + 6) = 0;
        *(s16 *)(motion + 8) = 0;
        motion[0x12] = 0;
        obj[0xAC] = 0xFF; /* PS1-layout: current animation selector */
        motion[0x13] = 0xFF;
        *(s16 *)(motion + 0xA) = 0;
        *(s16 *)(motion + 0xC) = 0;
        *(s16 *)(motion + 0xE) = 0;
        obj[8]++;
        Motion_step_object(obj, motion);
    }
}

/* Runs a stage object's motion script until a step ends it. sub holds the script's address (u32 at +0), the read index in halfwords (u16 at +4)
 * and the countdown (s16 at +6); rec is the object record. Each step is an opcode halfword (1..27) and its operand halfwords: the position and
 * angle setters (1..4: +0x14/+0x16/+0x18 and the 16.16 words +0x1C/+0x20/+0x24 made from them), the speed and offset setters (5..12), the
 * deltas kept in sub (+8, +0xA, +0xC, +0xE), the move-by-angle flag (sub +0x12), the sound request (+0xD/+0xE/+0xF), the three halfwords
 * at +0x158, a jump (26) and a stop that puts the record in state 2 (27). Opcode 0 ends the step: the countdown becomes the operand - 1.
 * An opcode outside 0..27 loops on the same word. The script address and the index are read again at every use, as the asm does, and case 27 comes
 * before case 26 as the asm lays them out (case 26's index store is the one the other cases' stores cross-jump into). */
/* The start of the object's motion state (sub, at +0x348 of the record; it goes on: +0x14 keeps the previous +0x13, see Motion_step_object): the script address,
 * the read index in halfwords, the countdown, the deltas, the move-by-angle flag. */
typedef struct {
    u32 code;       /* the script (a PS1 address) */
    u16 pc;         /* the read index, in halfwords */
    s16 wait;       /* the countdown of the step */
    u16 d8, dA, dC, dE; /* the deltas of opcodes 13, 23, 24, 25 */
    u8 pad10[2];
    u8 by_angle;    /* opcodes 15 / 16 */
    u8 b13;         /* opcode 14 */
} MotionSub;
PS1_LAYOUT(MotionSub, 0x14);
#define OP_PC (ms->pc)
#define OP_ARG(k) (PS1_P(u16, ms->code)[OP_PC + (k)]) /* the script address and the index read again at each use, as the asm does */
void Motion_script_run(u8 *rec, u8 *sub) {
    MotionSub *ms = (MotionSub *)sub;

    while (PS1_P(s16, ms->code)[OP_PC] != 0) { /* the opcode read as signed */
        switch ((s16)OP_ARG(0)) {
        /* PS1-layout: rec +0x14..+0x18 the position halfwords, +0x1C..+0x24 their 16.16 words, +0x44..+0x56 the speeds and offsets, +0xAC, +0xD..+0xF the sound
         * request, +0x158..+0x15C, +8 the state */
        case 1:
            *(u16 *)(rec + 0x14) = OP_ARG(1);
            *(u16 *)(rec + 0x16) = OP_ARG(2);
            *(u16 *)(rec + 0x18) = OP_ARG(3);
            *(s32 *)(rec + 0x1C) = *(s16 *)(rec + 0x14) << 16;
            *(s32 *)(rec + 0x20) = *(s16 *)(rec + 0x16) << 16;
            *(s32 *)(rec + 0x24) = *(s16 *)(rec + 0x18) << 16;
            OP_PC += 4;
            break;
        case 2:
            *(u16 *)(rec + 0x14) = OP_ARG(1);
            *(s32 *)(rec + 0x1C) = *(s16 *)(rec + 0x14) << 16;
            OP_PC += 2;
            break;
        case 3:
            *(u16 *)(rec + 0x16) = OP_ARG(1);
            *(s32 *)(rec + 0x20) = *(s16 *)(rec + 0x16) << 16;
            OP_PC += 2;
            break;
        case 4:
            *(u16 *)(rec + 0x18) = OP_ARG(1);
            *(s32 *)(rec + 0x24) = *(s16 *)(rec + 0x18) << 16;
            OP_PC += 2;
            break;
        case 5:
            rec[0xAC] = OP_ARG(1);
            OP_PC += 2;
            break;
        case 6:
            *(u16 *)(rec + 0x44) = OP_ARG(1);
            OP_PC += 2;
            break;
        case 7:
            *(u16 *)(rec + 0x4C) = OP_ARG(1);
            OP_PC += 2;
            break;
        case 8:
            *(u16 *)(rec + 0x46) = OP_ARG(1);
            OP_PC += 2;
            break;
        case 9:
            *(u16 *)(rec + 0x4E) = OP_ARG(1);
            OP_PC += 2;
            break;
        case 10:
            *(u16 *)(rec + 0x48) = OP_ARG(1);
            OP_PC += 2;
            break;
        case 11:
            *(u16 *)(rec + 0x50) = OP_ARG(1);
            OP_PC += 2;
            break;
        case 12:
            *(u16 *)(rec + 0x56) = OP_ARG(1);
            OP_PC += 2;
            break;
        case 13:
            ms->d8 = OP_ARG(1);
            OP_PC += 2;
            break;
        case 14:
            ms->b13 = OP_ARG(1);
            OP_PC += 2;
            break;
        case 15:
            ms->by_angle = 0;
            OP_PC += 1;
            break;
        case 16:
            ms->by_angle = 1;
            OP_PC += 1;
            break;
        case 17:
            rec[0xD] = 1;
            rec[0xE] = OP_ARG(1);
            rec[0xF] = 0;
            OP_PC += 2;
            break;
        case 18:
            rec[0xD] = 0;
            OP_PC += 1;
            break;
        case 19:
            *(u16 *)(rec + 0x158) = OP_ARG(1);
            *(u16 *)(rec + 0x15A) = OP_ARG(2);
            *(u16 *)(rec + 0x15C) = OP_ARG(3);
            OP_PC += 4;
            break;
        case 20:
            *(u16 *)(rec + 0x158) = OP_ARG(1);
            OP_PC += 2;
            break;
        case 21:
            *(u16 *)(rec + 0x15A) = OP_ARG(1);
            OP_PC += 2;
            break;
        case 22:
            *(u16 *)(rec + 0x15C) = OP_ARG(1);
            OP_PC += 2;
            break;
        case 23:
            ms->dA = OP_ARG(1);
            OP_PC += 2;
            break;
        case 24:
            ms->dC = OP_ARG(1);
            OP_PC += 2;
            break;
        case 25:
            ms->dE = OP_ARG(1);
            OP_PC += 2;
            break;
        case 27:
            rec[8] = 2;
            return;
        case 26:
            OP_PC = OP_ARG(1);
            break;
        }
    }
    ms->wait = OP_ARG(1) - 1;
    OP_PC += 2;
}
#undef OP_ARG
#undef OP_PC

typedef struct { u8 b[8]; } B8;   /* the 8- and 16-byte records, as the original copies them (B8 byte-aligned, B16 word-aligned) */
typedef struct { u32 w[4]; } B16;
void Sound_queue_command(u16 id, s32 word_a, s32 word_b);
void Motion_script_run(u8 *rec, u8 *sub);
void Actor_anim_select_yaw_pose(u8 *rec, s32 anim_id, s32 entry_idx);

/* Updates an active stage object in slot 1 of Motion_object_state_handlers. Takes a snapshot, advances Motion_script_run
 * when the countdown expires, and applies velocity and motion deltas. Services sound requests and
 * refreshes animation when the motion state or facing changes. sub is the object's motion state. */
void Motion_step_object(u8 *rec, u8 *sub) {
    s32 x, y, z;

    rec[0xAD] = rec[0xAC];
    sub[0x14] = sub[0x13];
    *(B8 *)(rec + 0x2C) = *(B8 *)(rec + 0x14); /* PS1-layout */
    *(B16 *)(rec + 0x34) = *(B16 *)(rec + 0x1C);
    *(B8 *)(rec + 0x5C) = *(B8 *)(rec + 0x54);
    if (*(s16 *)(sub + 6) == 0) {
        Motion_script_run(rec, sub);
    } else {
        (*(s16 *)(sub + 6))--;
    }
    *(u16 *)(rec + 0x44) += *(u16 *)(rec + 0x4C);
    *(u16 *)(rec + 0x46) += *(u16 *)(rec + 0x4E);
    *(u16 *)(rec + 0x48) += *(u16 *)(rec + 0x50);
    if (sub[0x12] != 0) {
        *(s32 *)(rec + 0x1C) += *(s16 *)(rec + 0x44) << 12;
        *(s32 *)(rec + 0x20) += *(s16 *)(rec + 0x46) << 12;
        *(s32 *)(rec + 0x24) += *(s16 *)(rec + 0x48) << 12;
        x = *(s16 *)(rec + 0x1E); /* PS1-layout */
        y = *(s16 *)(rec + 0x22); /* PS1-layout */
        z = *(s16 *)(rec + 0x26); /* PS1-layout */
        ((StgRec *)rec)->pos.x = x;
        ((StgRec *)rec)->pos.y = y;
        ((StgRec *)rec)->pos.z = z;
    } else {
        /* PS1-layout: signed movement components at +0x44, +0x46 and +0x48 */
        Actor_move_by_heading(rec, *(s16 *)(rec + 0x44), *(s16 *)(rec + 0x46), *(s16 *)(rec + 0x48));
    }
    *(u16 *)(rec + 0x56) += *(u16 *)(sub + 8);
    *(u16 *)(rec + 0x158) += *(u16 *)(sub + 0xA);
    *(u16 *)(rec + 0x15A) += *(u16 *)(sub + 0xC);
    *(u16 *)(rec + 0x15C) += *(u16 *)(sub + 0xE);
    if (((s8 *)rec)[0xD] != 0) {
        switch ((s8)rec[0xE]) {
        case 0:
            if (((s8 *)rec)[0xF] == 0) {
                Sound_queue_command(0xD6, 0, 0);
                rec[0xF] = 0x12;
            } else {
                ((s8 *)rec)[0xF]--;
            }
            break;
        case 1:
            if (((s8 *)rec)[0xF] == 0) {
                Sound_queue_command(0xD7, 0, 0);
                rec[0xF] = 0xA;
            } else {
                ((s8 *)rec)[0xF]--;
            }
            break;
        case 2:
            if (((s8 *)rec)[0xF] == 0) {
                Sound_queue_command(0xD7, 0, 0);
                rec[0xF] = 8;
            } else {
                ((s8 *)rec)[0xF]--;
            }
            break;
        case 3:
            Sound_queue_command(0xDA, 0, 0);
            rec[0xD] = 0;
            break;
        case 4:
            Sound_queue_command(0xD9, 0, 0);
            rec[0xD] = 0;
            break;
        }
    }
    if (sub[0x13] != sub[0x14]) {
        rec[0x110] = sub[0x13];
    }
    if (rec[0xAD] != rec[0xAC]) {
        Actor_anim_select_yaw_pose(rec, rec[0xAC], 0); /* PS1-layout */
    } else {
        Actor_anim_tick_b(rec);
    }
}


/* Releases the object through the 0x3C0-byte pool's deferred free path.
 * The motion state argument is part of the handler signature. */
void Motion_release_object(u8 *obj, u8 *motion) {
    Pool_defer_class20_free(obj);
}

typedef void ActFn(u8 *rec, u8 *sub);
extern u32 Motion_object_state_handlers[]; /* motion-state handler addresses (PS1-layout: code addresses are u32) */

/* ObjCall entry in Title_scene_motion_handlers. Selects the motion handler by state byte +8
 * and passes it the object and its motion state at +0x348. */
void Motion_dispatch_object(ObjHdr *obj) {
    /* PS1-layout: dispatch state byte +8 and motion state at +0x348 */
    PS1_FN(ActFn, Motion_object_state_handlers[((u8 *)obj)[8]])((u8 *)obj, (u8 *)obj + 0x348);
}

extern s16 Fade_timer[]; /* the fade-in countdown the title states wait on */
u8 *Pool_take_class20_actor(void);
void Pool_apply_flags(s32 a, s32 b);

/* The scene start object's sub-state machine (s16 at +0xA): step 0 (once Fade_timer is 0) spawns 16 pool records and sets the
 * 0x12C-frame countdown (s16 at +6); step 1 counts it down, then plays a sound and advances the index at +8 (0..8); step 2 waits for
 * Fade_timer and, for kinds 4, 5 and 6, goes back to step 0.
 * MATCHING (m7-swfix17; was FUNCTIONAL): the C was already byte for byte the asm with the []-declared scalar Fade_timer (outside the gp
 * window), the form docs/compiler.md ("Extern redeclaration") prescribes for objects reached by absolute address; it was kept FUNCTIONAL only
 * for that declaration. */
void Title_step_scene_objects(u8 *task) {
    s32 slot_index;
    u8 *actor;
    s32 kind;

    switch (*(s16 *)(task + 0xA)) { /* PS1-layout */
    case 0:
        if (Fade_timer[0] == 0) {
            for (slot_index = 0; slot_index < 16; slot_index++) {
                actor = Pool_take_class20_actor();
                if (actor != 0) {
                    ((StgRec *)actor)->f00 = 1;
                    ((StgRec *)actor)->f03 = slot_index;
                    ((StgRec *)actor)->f02 = 0;
                    *(u16 *)(actor + 4) = 0; /* PS1-layout */
                    *(s32 *)(actor + 0xC) = 0; /* PS1-layout */
                    actor[0xC] = *(u16 *)(task + 8); /* PS1-layout */
                }
            }
            *(s16 *)(task + 6) = 0x12C; /* PS1-layout */
            *(s16 *)(task + 0xA) += 1; /* PS1-layout */
        }
        break;
    case 1:
        if (*(s16 *)(task + 6) == 0) { /* PS1-layout */
            Pool_apply_flags(2, 0x80);
            *(s16 *)(task + 8) += 1; /* PS1-layout */
            if (*(s16 *)(task + 8) >= 9) { /* PS1-layout */
                *(s16 *)(task + 8) = 0; /* PS1-layout */
            }
            *(s16 *)(task + 0xA) += 1; /* PS1-layout */
        } else {
            *(s16 *)(task + 6) -= 1; /* PS1-layout */
        }
        break;
    case 2:
        if (Fade_timer[0] == 0) {
            kind = task[0]; /* PS1-layout */
            /* kind 6 tested as a signed byte: without the (s8) cast, 8 differing lines, size 380 -> 372 B (formlint) */
            if ((u32)(kind - 4) < 2 || (s8)kind == 6) {
                *(s16 *)(task + 0xA) = 0; /* PS1-layout */
            }
        }
        break;
    }
}
