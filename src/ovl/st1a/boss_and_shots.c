/* DATA-OK: decompiled code, not game data. The hex literals are record offsets, flag masks and addresses read from the asm. */
#include "common.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "psyq/libgpu.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "stgspawn.h"
#include "actoranim.h"
#include "scene.h"
#include "psyq/libc.h"
#include "memmap.h"
#include "objhdr.h"
#include "stagedata.h"
#include "actorhelpers.h"
#include "playerpos.h"
#include "plwork.h"
#include "stgqueue.h"
#include "movecheck.h"
#include "ovl/st1a_decls.h"
u8 *Pool_take_small_effect(void);

/* Per frame, switch on f09. Case 0 (and default) allocates a record with Pool_take_class60_actor and fills
 * it in when non-NULL, calls Sound_queue_command(0x20C, 0, 0) and Hud_life_gauge_blink_clear(), clears the halfword
 * at record offset 0x50E, sets f0B to 0x5A and advances f09. Case 1 spawns three Pool_take_small_effect
 * effects per frame at positions from the table at record offset 0x180 (index from the 0x50E
 * cursor times 3), each coordinate jittered by (rand() & 0xFF) - 0x80; it bumps the cursor
 * (reset to 0 at 5 or more), decrements f0B, advances f09 when f0B reaches 0 and calls
 * Sce_flag_set(0x6C) when f0B is 0xA. Cases 2 to 7 each advance f09; case 8 does nothing. */
void MainGate_step_kind_16_joint_bursts(StgRec *rec) {
    s32 n;
    s32 i;
    StgFx *fx;
    u8 *o;
    u8 *s = (u8 *)rec + 0x440; /* PS1-layout: the s16 cursor at +0xCE (record offset 0x50E) */

    switch (rec->f09) {
    case 0: /* stacked on default: with only three arms cc1 compiles a compare chain, not the original jump table */
    default:
        o = Pool_take_class60_actor();
        if (o != NULL) {
            ((ObjHdr *)o)->flag = 1;
            ((ObjHdr *)o)->kind = 0x33;
            ((StgRec *)o)->f03 = 0xFC;
            ((StgRec *)o)->pos.x = 0xC8;
            ((StgRec *)o)->pos.y = 0xC8;
            ((StgRec *)o)->pos.z = 0xC8;
            ((StgRec *)o)->pos.w = 0x700;
            o[0xB] = 0x20; /* PS1-layout; matching form: byte +0xB is stored before +0xA (forward order changes two lines) */
            ((StgRec *)o)->state = 0;
        }
        Sound_queue_command(0x20C, 0, 0);
        Hud_life_gauge_blink_clear();
        *(s16 *)(s + 0xCE) = 0; /* PS1-layout */
        rec->f0B = 0x5A;
        rec->f09 = rec->f09 + 1;
        return;
    case 1:
        n = *(s16 *)(s + 0xCE) * 3; /* PS1-layout */
        for (i = n; i < n + 3; i++) {
            fx = (StgFx *)Pool_take_small_effect();
            if (fx != NULL) {
                fx->flag = 5;
                fx->kind = 0x80;
                fx->f3 = 2;
                fx->pos = *(StgPos *)((u8 *)rec + 0x180 + i * 8); /* PS1-layout: the walk runs past f180[10] (up to 15 positions) */
                fx->pos.x = (u16)(fx->pos.x - 0x80 + (rand() & 0xFF)); /* kept as written (formlint: cast `(u16)` removed gives 3 differing lines; mask `& 0xFF` removed gives 21 differing lines) */
                fx->pos.y = (u16)(fx->pos.y - 0x80 + (rand() & 0xFF)); /* kept as written (formlint: cast `(u16)` removed gives 3 differing lines; mask `& 0xFF` removed gives 21 differing lines) */
                fx->pos.z = (u16)(fx->pos.z - 0x80 + (rand() & 0xFF)); /* kept as written (formlint: cast `(u16)` removed gives 3 differing lines; mask `& 0xFF` removed gives 21 differing lines) */
            }
        }
        *(s16 *)(s + 0xCE) = *(u16 *)(s + 0xCE) + 1; /* PS1-layout */
        if (*(s16 *)(s + 0xCE) >= 5) { /* PS1-layout */
            *(s16 *)(s + 0xCE) = 0; /* PS1-layout */
        }
        rec->f0B = rec->f0B - 1; /* kept as written (formlint: reread `rec->f0B` x3 cached in a new local of the field's own type gives 33 differing lines, size 580 -> 572 B) */
        if (rec->f0B == 0) {
            rec->f09 = rec->f09 + 1;
        }
        if (rec->f0B == 0xA) {
            Sce_flag_set(0x6C);
            return;
        }
        break;
    /* states 2..7 each advance alone; one stacked arm changes the register that holds rec (the duplicated arms are kept for the match) */
    case 2:
        rec->f09 = rec->f09 + 1;
        return;
    case 3:
        rec->f09 = rec->f09 + 1;
        return;
    case 4:
        rec->f09 = rec->f09 + 1;
        return;
    case 5:
        rec->f09 = rec->f09 + 1;
        return;
    case 6:
        rec->f09 = rec->f09 + 1;
        return;
    case 7:
        rec->f09 = rec->f09 + 1;
        return;
    case 8:
        break;
    }
}

/* When state is not 1: allocates a record with Pool_take_class60_actor, fills it in when non-NULL, sets
 * f0B to 0x1E and advances state. When state is 1: decrements f0B and, at 0, clears the halfword
 * at record offset 0x4DE and sets f09 to 1, state to 0 and f0B to 0. */
void Stg_boss_step_opening_wait(StgRec *rec) {
    u8 *obj;
    u32 st;

    st = rec->state;
    if ((st == 0) || (st != 1)) { /* redundant == 0 test kept: it makes cc1 emit the original beqz/beq pair */
        obj = Pool_take_class60_actor();
        if (obj != NULL) {
            /* PS1-layout: unsigned halfword stores at 0x14, 0x16, 0x18 and 0x1A. */
            ((ObjHdr *)obj)->flag = 1;
            ((ObjHdr *)obj)->kind = 0x33;
            ((StgRec *)obj)->f03 = 0xFC;
            *(u16 *)&obj[0x16] = 0x10;
            *(u16 *)&obj[0x18] = 0x10;
            *(u16 *)&obj[0x1A] = 0x500;
            *(u16 *)&obj[0x14] = 0;
            ((StgRec *)obj)->f0B = 0x1E;
            ((StgRec *)obj)->state = 0;
        }
        rec->f0B = 0x1E;
        rec->state = rec->state + 1;
        return;
    }
    rec->f0B = rec->f0B - 1; /* kept as written (formlint: reread `rec->f0B` x2 cached in a new local of the field's own type gives 6 differing lines, size 204 -> 200 B) */
    if (rec->f0B == 0) {
        *(u16 *)((u8 *)rec + 0x4DE) = 0; /* PS1-layout */
        rec->f09 = 1;
        rec->state = 0;
        rec->f0B = 0;
    }
}

/* PS1-layout: decision mode and the four most recent choices at actor +0x440. */
typedef struct {
    u8 pad0[0x9E];
    s16 mode;
    u8 choice, previous, previous2, previous3;
} StgChoiceHistory;
PS1_LAYOUT(StgChoiceHistory,0xA4);
/* Shifts the recent state history and draws from the mode probability table.
 * Writes the chosen state and uses signed life versus half-life for next mode.
 * Repeats matching history choices up to sixteen draws, calling the RNG
 * each attempt; runs at the start of the next action. */
void Stg_boss_step_select_attack(StgRec *record) {
    StgChoiceHistory *history=(StgChoiceHistory *)((u8 *)record+0x440); /* PS1-layout: mode/history subrecord ends at +0x4E3. */
    u32 attempts=0;
    u32 choice;
    history->previous3=history->previous2;
    history->previous2=history->previous;
    history->previous=history->choice;
    switch(history->mode) {
    case 0:
        choice=rand()&15;
        if(choice<8) {
            history->choice=2;
            record->f09=2;
            record->state=0;
            record->f0B=0;
        }
        else {
            history->choice=3;
            record->f09=3;
            record->state=0;
            record->f0B=0;
        }
        if(record->f6E<record->fB0/2) history->mode=2;
        else history->mode=1;
        break;
    case 1:
    /* NEEDED: goto retry loops. As do/while, for or while loops gcc 2.7.2 hoists the state constants into s3/s4
     * (40 differing lines, 724 B vs 716 B); the target reloads them inside the loop, as a goto loop compiles. */
    retry1:
        {
            choice=rand()&15;
            if(choice<2) {
                history->choice=2;
                record->f09=2;
                record->state=0;
                record->f0B=0;
                if(record->f6E<record->fB0/2) history->mode=2;
                else history->mode=1;
            }
            else if(choice<3) {
                history->choice=3;
                record->f09=3;
                record->state=0;
                record->f0B=0;
                if(record->f6E<record->fB0/2) history->mode=2;
                else history->mode=1;
            }
            else if(choice<9) {
                history->choice=4;
                record->f09=4;
                record->state=0;
                record->f0B=0;
                history->mode=0;
            }
            else {
                history->choice=5;
                record->f09=5;
                record->state=0;
                record->f0B=0;
                history->mode=0;
            }
            if(history->previous!=history->choice || history->previous2!=history->previous) break;
            attempts++;
            if(attempts<16) goto retry1;
        }
        break;
    case 2:
    retry2:
        {
            choice=rand()&15;
            if(choice<3) {
                history->choice=2;
                record->f09=2;
                record->state=0;
                record->f0B=0;
                if(record->f6E<record->fB0/2) history->mode=2;
                else history->mode=1;
            }
            else if(choice<8) {
                history->choice=4;
                record->f09=4;
                record->state=0;
                record->f0B=0;
                history->mode=0;
            }
            else if(choice<10) {
                history->choice=5;
                record->f09=5;
                record->state=0;
                record->f0B=0;
                history->mode=0;
            }
            else {
                history->choice=6;
                record->f09=6;
                record->state=0;
                record->f0B=0;
                history->mode=0;
            }
            if(history->previous!=history->choice || history->previous2!=history->previous) break;
            attempts++;
            if(attempts<16) goto retry2;
        }
        break;
    }
}

s32 St1a_pos_in_octagon_inner(StgPos *);
extern s8 D_80132F10[];

/* The record as MainGate_queue_kind_16_joint_near_objects walks it (PS1-layout): 16 joint positions at 0x180 (StgRec's f180 declares 11) and 16 joint matrices at 0x240. */
typedef struct {
    u8 pad000[0x180];
    SVECTOR pos[16]; /* 0x180 */
    u8 pad200[0x40];
    MATRIX mat[16];  /* 0x240 */
} StgJointRec;
PS1_LAYOUT(StgJointRec, 0x440);

typedef struct {
    STG_REC_HEAD_PREFIX
    u8 f0F;
    STG_REC_010
    STG_REC_0C4_GENERIC
    STG_REC_0CC
    SVECTOR f180[11];
    StgPos point_a;
    u8 pad1E0[0x18];
    StgPos attachment;
} St1aCarrier;
PS1_LAYOUT(St1aCarrier, 0x200);
STATIC_ASSERT(STG_OFF(St1aCarrier, attachment) == 0x1F8, st1a_carrier_attachment);

/* Per frame, switch on state, with the sub-record at record offset 0x440. State 0 copies the
 * player pos into it; 1 turns toward it with Bearing_step_yaw (adding the step to f56) and, once
 * the step is 0, sets sub fields and calls Sound_queue_command_at(0x1EB) (plus 0x1FC one time in four by
 * rand() & 3); 2 turns toward the player and adds D_80132F10[fA4] to pos.y; 3 waits for fA7 < 0
 * (Sound_queue_command_at(0x1EC)); 4 turns toward the player for the first 9 counts of the halfword at
 * sub+0xC8, calls Actor_move_by_heading(record, 0x400, 0, 0), ends when St1a_pos_in_octagon_inner(&pos) is 0
 * (Sound_queue_command_at(0x1ED)) and spawns a Pool_take_small_effect effect at the position at record offset
 * 0x1D8 or 0x1F8 (by mask 0x01 of the scratchpad halfword at +2), with y -0x1F; 5 sets sub
 * fields; 6 lowers pos.y by 0xA (floor -0x33) and turns toward a target built from the pos; 7
 * calls Actor_move_by_heading(record, -0x1E0, 0, 0) until MainGate_pos_in_circle_900_at_z_400(&pos) is nonzero; 8 sets f09 to 1,
 * state to 0, f0B to 0. */
void Stg_boss_step_charge_attack(StgRec *record) {
    u8 *attack = (u8 *)record + 0x440; /* PS1-layout: the sub-record at record offset 0x440 */
    StgFx *effect;
    s16 target_pos[4];
    s32 yaw_step;

    switch (record->state) {
    case 0: /* stacked on default */
    default:
        ((StgSub440 *)attack)->pos = ((PL_WORK *)Player_work)->pos;
        record->state = record->state + 1;
        return;
    case 1:
        yaw_step = Bearing_step_yaw((SVECTOR *)&record->pos, (SVECTOR *)attack, record->f56 & 0xFFF, 0x80);
        if (yaw_step == 0) {
            *(u16 *)(attack + 0x98) = 1; /* PS1-layout */
            ((StgSub440 *)attack)->anim_id = 1;
            ((StgSub440 *)attack)->anim_entry = 0;
            if (!(rand() & 3)) {
                Sound_queue_command_at(0x1FC, &record->pos);
            }
            Sound_queue_command_at(0x1EB, &record->pos);
            record->state = record->state + 1;
            return;
        }
        record->f56 = record->f56 + yaw_step;
        return;
    case 2:
        record->f56 = record->f56 + Bearing_step_yaw((SVECTOR *)&record->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, record->f56 & 0xFFF, 0x80);
        record->pos.y = record->pos.y + D_80132F10[record->fA4];
        record->f20 = (u32)record->pos.y << 16;
        if (record->fA7 < 0) {
            *(u16 *)(attack + 0x98) = 1; /* PS1-layout */
            ((StgSub440 *)attack)->anim_id = 2;
            ((StgSub440 *)attack)->anim_entry = 0;
            record->state = record->state + 1;
            return;
        }
        return;
    case 3:
        if (record->fA7 < 0) {
            Sound_queue_command_at(0x1EC, &record->pos);
            *(u16 *)(attack + 0x98) = 1; /* PS1-layout */
            ((StgSub440 *)attack)->anim_id = 3;
            ((StgSub440 *)attack)->anim_entry = 0;
            *(u16 *)(attack + 0x9C) = 1; /* PS1-layout */
            *(u16 *)(attack + 0xC8) = 0; /* PS1-layout */
            record->state = record->state + 1;
            return;
        }
        break;
    case 4:
        *(u16 *)(attack + 0xC8) = *(u16 *)(attack + 0xC8) + 1; /* PS1-layout */
        if (*(s16 *)(attack + 0xC8) < 0xA) { /* PS1-layout */
            record->f56 = record->f56 + Bearing_step_yaw((SVECTOR *)&record->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, record->f56 & 0xFFF, 0x20);
        }
        Actor_move_by_heading((u8 *)record, 0x400, 0, 0);
        if (St1a_pos_in_octagon_inner(&record->pos) == 0) {
            Sound_queue_command_at(0x1ED, &record->pos);
            record->state = record->state + 1;
        }
        effect = (StgFx *)Pool_take_small_effect();
        if (effect != NULL) {
            effect->flag = 5;
            effect->kind = 0x1D;
            effect->f0E = 1;
            effect->f0D = 0;
            effect->f3 = 0x22;
            if (*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 1) {
                effect->pos = ((St1aCarrier *)record)->point_a;
            } else {
                effect->pos = ((St1aCarrier *)record)->attachment;
            }
            effect->pos.y = -0x1F;
            return;
        }
        break;
    case 5:
        *(u16 *)(attack + 0x98) = 1; /* PS1-layout */
        ((StgSub440 *)attack)->anim_id = 4;
        ((StgSub440 *)attack)->anim_entry = 0;
        *(u16 *)(attack + 0x9C) = 0; /* PS1-layout */
        record->state = record->state + 1;
        return;
    case 6:
        record->pos.y = record->pos.y - 0xA;
        if (record->pos.y < -0x32) {
            record->pos.y = -0x33;
        }
        record->f20 = (u32)record->pos.y << 16;
        target_pos[0] = record->pos.x * 2;
        target_pos[1] = record->pos.y;
        target_pos[2] = (record->pos.z * 2) - 0x400;
        yaw_step = Bearing_step_yaw((SVECTOR *)&record->pos, (SVECTOR *)target_pos, record->f56 & 0xFFF, 0x80);
        if ((record->fA7 < 0) && (yaw_step == 0) && (record->pos.y == -0x33)) {
            *(u16 *)(attack + 0x98) = 1; /* PS1-layout */
            ((StgSub440 *)attack)->anim_id = 0;
            ((StgSub440 *)attack)->anim_entry = 0;
            record->state = record->state + 1;
            return;
        }
        record->f56 = record->f56 + yaw_step;
        return;
    case 7:
        Actor_move_by_heading((u8 *)record, -0x1E0, 0, 0);
        if (MainGate_pos_in_circle_900_at_z_400((s16 *)&record->pos) != 0) {
            record->state = record->state + 1;
            return;
        }
        break;
    case 8:
        record->f09 = 1;
        record->state = 0;
        record->f0B = 0;
        break;
    }
}

s32 St1a_pos_in_octagon_outer(s16 *);
extern s8 D_80132F20[28];

/* The sub-record at 0x440 of the record, as Stg_boss_step_leap_attack uses it (PS1-layout: offsets from 0x440 in the comments). */
/* The sub-record at 0x440 of the record, as Stg_boss_step_alternating_quakes uses it: the target position, the animation request (0x98..0x9B), a frame
 * counter, the address of the glow effect the boss carries and a flag (PS1-layout: offsets from 0x440 in the comments). */
typedef struct {
    StgPos pos;      /* 0x00 */
    u8 pad8[0x90];
    s16 f98;         /* 0x98 */
    u8 f9A;          /* 0x9A */
    u8 f9B;          /* 0x9B */
    s16 f9C;         /* 0x9C */
    u8 pad9E[0x6];
    s16 leap_count;  /* 0xA4 */
    s16 fA6;         /* 0xA6 */
    StgPos leap_from; /* 0xA8 */
    VECTOR aim_delta; /* 0xB0 */
    s16 leap_frames; /* 0xC0 */
    u8 padC2[0x2];
    s16 fC4;         /* 0xC4 */
} StgChaseSub;
PS1_LAYOUT(StgChaseSub, 0xC8);

/* The shot object Pool_take_class60_actor hands out, as Stg_boss_step_leap_attack fills it (PS1-layout: offsets in the comments). */
typedef struct {
    u8 f00;          /* 0x00 */
    u8 pad01;
    u8 f02;          /* 0x02 */
    u8 f03;          /* 0x03 */
    u8 pad04[0x84];
    s32 f88;         /* 0x88 */
    MATRIX f8C;      /* 0x8C */
    StgPos carry_pos; /* 0xAC */
} StgChaseShot;
PS1_LAYOUT(StgChaseShot, 0xB4);

/* Per frame, switch on state, with the sub-record at record offset 0x440. State 0 clears its fA4
 * and fA6; 1 copies the player pos into it; 2 turns toward it with Bearing_step_yaw (step added to
 * f56) and, once the step is 0, sets sub fields (Sound_queue_command_at(0x200) one time in four). State 3
 * with fA4 >= 0x10 turns toward the player; at fA4 == 0x10 it sets sub fields and returns, else
 * it counts the sub's fC0 up (once it reaches 0x14 it picks the next state: state + 1, 6 or 5)
 * and blends f1C/f20/f24 and pos from sub.pos and sub.fA8 on every such frame; with
 * fA4 below 0x10 it aims sub.pos at the player and adds D_80132F20[fA4] to pos.y. State 4 with
 * fA4 < 0x18 spawns a Pool_take_class60_actor record, then when MainGate_add_height_clamp_at_minus_33(record, -5) is nonzero and fA7
 * < 0 sets state 0xF. State 5 and 6 aim sub.pos (player-based, or (0, -1, 0x400)), turn toward
 * it and call MainGate_add_height_clamp_at_minus_33(record, 0); when fA7 < 0 they set state 3. State 15 sets f09 to 1,
 * state to 0, f0B to 0. */
void Stg_boss_step_leap_attack(StgRec *record) {
    StgChaseSub *sub;
    SVECTOR aim_vector;
    StgChaseShot *shot; /* the player record is read through ((PL_WORK *)Player_work) at each use (no PL_WORK * local) */
    s32 step;
    u16 height; /* matching form: an unsigned halfword local gives the lhu/sh/sll of the original (a signed one sign-extends) */
    s32 elapsed_frames;
    s32 remaining_frames;
    s32 x; /* matching forms: x, y, z are word locals so the three halfword loads are lh, as in the original (a direct halfword copy compiles to lhu) */
    s32 y;
    s32 z;

    sub = (StgChaseSub *)((u8 *)record + 0x440); /* PS1-layout */
    switch (record->state) {
    case 0:
    default:
        sub->leap_count = 0;
        sub->fA6 = 0;
        record->state = record->state + 1;
        return;
    case 1:
        sub->pos = ((PL_WORK *)Player_work)->pos;
        record->state = record->state + 1;
        return;
    case 2:
        step = Bearing_step_yaw((SVECTOR *)&record->pos, (SVECTOR *)sub, record->f56 & 0xFFF, 0x80);
        if (step != 0) {
            record->f56 = record->f56 + step;
            return;
        }
        if (!(rand() & 3)) {
            Sound_queue_command_at(0x200, &record->pos);
        }
        sub->f98 = 1;
        sub->f9A = 0x11;
        sub->f9B = 0;
        record->state = record->state + 1;
        return;
    case 3:
        if (record->fA4 >= 0x10) {
            record->f56 = record->f56 + Bearing_step_yaw((SVECTOR *)&record->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, record->f56 & 0xFFF, 0x80);
            if (record->fA4 == 0x10) {
                Sound_queue_command_at(0x1EE, &record->pos);
                aim_vector.vx = sub->pos.x - record->pos.x;
                aim_vector.vy = sub->pos.y - record->pos.y;
                aim_vector.vz = sub->pos.z - record->pos.z;
                SquareRoot0(aim_vector.vx * aim_vector.vx + aim_vector.vy * aim_vector.vy + aim_vector.vz * aim_vector.vz);
                sub->leap_from = record->pos;
                sub->leap_frames = 0;
                sub->fC4 = record->f56 + Bearing_step_yaw((SVECTOR *)&record->pos, (SVECTOR *)sub, record->f56 & 0xFFF, 0x800);
                return;
            }
            sub->leap_frames = sub->leap_frames + 1;
            if (sub->leap_frames >= 0x14) {
                sub->leap_count = sub->leap_count + 1;
                if (MainGate_pos_in_circle_900_at_z_400((s16 *)&record->pos) != 0) {
                    Sound_queue_command_at(0x1F0, &record->pos);
                    sub->f98 = 1;
                    sub->f9A = 0x12;
                    sub->f9B = 0;
                    Camera_set_shake_from_distance(0x28, 0x64, 0xFA0, (s16 *)&record->pos);
                    sub->f9C = 2;
                    record->state = record->state + 1;
                } else if (sub->leap_count == 2) { /* the three arms repeat the same calls and stores: one shared copy compiles differently (kept apart for the match) */
                    Sound_queue_command_at(0x1EF, &record->pos);
                    sub->f98 = 1;
                    sub->f9A = 0x13;
                    sub->f9B = 0;
                    Camera_set_shake_from_distance(0x28, 0x64, 0xFA0, (s16 *)&record->pos);
                    sub->f9C = 2;
                    record->state = 6;
                } else {
                    Sound_queue_command_at(0x1EF, &record->pos);
                    sub->f98 = 1;
                    sub->f9A = 0x13;
                    sub->f9B = 0;
                    Camera_set_shake_from_distance(0x28, 0x64, 0xFA0, (s16 *)&record->pos);
                    sub->f9C = 2;
                    record->state = 5;
                }
            }
            elapsed_frames = sub->leap_frames;
            remaining_frames = 0x14 - elapsed_frames;
            record->f1C = (u32)((sub->pos.x * elapsed_frames + sub->leap_from.x * remaining_frames) / 20) << 0x10;
            record->f24 = (u32)((sub->pos.z * elapsed_frames + sub->leap_from.z * remaining_frames) / 20) << 0x10;
            record->f20 = (elapsed_frames * 0x70000) * elapsed_frames - elapsed_frames * 0x8C0000 + 0xFFFF0000;
            x = *(s16 *)((u8 *)record + 0x1E); /* PS1-layout: the high halfword of f1C */
            y = *(s16 *)((u8 *)record + 0x22); /* PS1-layout: the high halfword of f20 */
            z = *(s16 *)((u8 *)record + 0x26); /* PS1-layout: the high halfword of f24 */
            record->pos.x = x;
            record->pos.y = y;
            record->pos.z = z;
            return;
        }
        if (St1a_pos_in_octagon_outer((s16 *)&((PL_WORK *)Player_work)->pos) != 0) {
            sub->pos = ((PL_WORK *)Player_work)->pos;
        } else {
            sub->aim_delta.vx = -((PL_WORK *)Player_work)->pos.x;
            sub->aim_delta.vy = ((PL_WORK *)Player_work)->pos.y;
            sub->aim_delta.vz = 0x400 - ((PL_WORK *)Player_work)->pos.z;
            VectorNormalS(&sub->aim_delta, &aim_vector);
            sub->pos.x = ((PL_WORK *)Player_work)->pos.x + ((aim_vector.vx * 0x19) >> 10);
            sub->pos.y = ((PL_WORK *)Player_work)->pos.y + ((aim_vector.vy * 0x19) >> 10);
            sub->pos.z = ((PL_WORK *)Player_work)->pos.z + ((aim_vector.vz * 0x19) >> 10);
        }
        height = record->pos.y + D_80132F20[record->fA4];
        record->pos.y = height;
        record->f20 = (u32)height << 0x10;
        record->f56 = record->f56 + Bearing_step_yaw((SVECTOR *)&record->pos, (SVECTOR *)sub, record->f56 & 0xFFF, 0x80);
        return;
    case 4:
        if (record->fA4 < 0x18) {
            shot = (StgChaseShot *)Pool_take_class60_actor();
            if (shot != NULL) {
                shot->f00 = 1;
                shot->f02 = 0x33;
                shot->f03 = 0xFF;
                shot->f88 = record->f88;
                shot->carry_pos = ((St1aCarrier *)record)->attachment;
                shot->carry_pos.w = 0xF;
                shot->f8C = ((StgJointRec *)record)->mat[15];
            }
        }
        if (MainGate_add_height_clamp_at_minus_33(record, -5) != 0) {
            if (record->fA7 < 0) {
                sub->f98 = 1;
                sub->f9A = 0;
                sub->f9B = 0;
                sub->f9C = 0;
                record->state = 0xF;
            }
        }
        return;
    case 5:
        if (St1a_pos_in_octagon_outer((s16 *)&((PL_WORK *)Player_work)->pos) != 0) {
            sub->pos = ((PL_WORK *)Player_work)->pos;
        } else {
            sub->aim_delta.vx = -((PL_WORK *)Player_work)->pos.x;
            sub->aim_delta.vy = ((PL_WORK *)Player_work)->pos.y;
            sub->aim_delta.vz = 0x400 - ((PL_WORK *)Player_work)->pos.z;
            VectorNormalS(&sub->aim_delta, &aim_vector);
            sub->pos.x = ((PL_WORK *)Player_work)->pos.x + ((aim_vector.vx * 0x19) >> 10);
            sub->pos.y = ((PL_WORK *)Player_work)->pos.y + ((aim_vector.vy * 0x19) >> 10);
            sub->pos.z = ((PL_WORK *)Player_work)->pos.z + ((aim_vector.vz * 0x19) >> 10);
        }
        record->f56 = record->f56 + Bearing_step_yaw((SVECTOR *)&record->pos, (SVECTOR *)sub, record->f56 & 0xFFF, 0x80);
        MainGate_add_height_clamp_at_minus_33(record, 0);
        if (record->fA7 < 0) {
            sub->f98 = 1;
            sub->f9B = 0x10;
            sub->f9A = 0;
            record->state = 3;
        }
        return;
    case 6: /* the tail below repeats case 5's (a shared tail compiles differently, kept apart for the match) */
        sub->pos.y = -1;
        sub->pos.x = 0;
        sub->pos.z = 0x400;
        record->f56 = record->f56 + Bearing_step_yaw((SVECTOR *)&record->pos, (SVECTOR *)sub, record->f56 & 0xFFF, 0x80);
        MainGate_add_height_clamp_at_minus_33(record, 0);
        if (record->fA7 < 0) {
            sub->f98 = 1;
            sub->f9B = 0x10;
            sub->f9A = 0;
            record->state = 3;
        }
        return;
    case 7: /* empty arms keep the jump table at 16 entries */
    case 8:
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
        break;
    case 15:
        record->f09 = 1;
        record->state = 0;
        record->f0B = 0;
        break;
    }
}

/* Per frame, switch on state, with the sub-record at record offset 0x440. State 0 copies the
 * player pos into it; 1 turns toward it with Bearing_step_yaw (step added to f56) and, once the
 * step is 0, calls Sound_queue_command_at(0x1F1, &pos) and sets sub fields; 2 turns toward the player,
 * adds D_80132F3C[fA4] to pos.y (synced into f20) and, when fA7 < 0, calls Sound_queue_command_at with
 * 0x1FF and 0x1F2; 3 calls Sound_queue_command_at(0x1F3) when fA4 is 2 and, for an even fA4 from 2 to 10,
 * spawns a Pool_take_class60_actor object from the position at record offset 0x1D8 (y -2) with a
 * normalized x/z direction toward the pos, then on fA7 < 0 sets sub fields; 4 waits for fA7 < 0;
 * 5 sets f09 to 1, state to 0, f0B to 0 once MainGate_add_height_clamp_at_minus_33(rec, -5) is nonzero; each of states
 * 0 to 4 ends by advancing state. States 6 to 8 do nothing. */
void Stg_boss_step_aimed_shot_volley(StgRec *rec) {
    StgSub440 *sub;
    s32 step;
    StgEffObj *obj;
    StgPos *target;
    VECTOR dir;
    s16 y; /* kept as written (formlint: local `y`: s16 -> s32 gives 15 differing lines) */
    u32 st;
    u8 a4; /* kept as written (formlint: local `a4`: u8 -> u32 gives 14 differing lines, size 672 -> 676 B; local `a4`: u8 -> s32 gives 14 differing lines, size 672 -> 676 B) */

    st = rec->state;
    sub = (StgSub440 *)((u8 *)rec + 0x440); /* PS1-layout */
    switch (st) {
    case 0:
    default:
        sub->pos = ((PL_WORK *)Player_work)->pos;
        rec->state = rec->state + 1;
        return;
    case 1:
        step = Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)sub, rec->f56 & 0xFFF, 0x80);
        if (step != 0) {
            rec->f56 = rec->f56 + step;
            return;
        }
        Sound_queue_command_at(0x1F1, &rec->pos);
        sub->anim_request = 1;
        sub->anim_id = 5;
        sub->anim_entry = 0;
        rec->state = rec->state + 1;
        return;
    case 2:
        rec->f56 = rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, rec->f56 & 0xFFF, 0x80);
        y = rec->pos.y + D_80132F3C[rec->fA4];
        rec->pos.y = y;
        rec->f20 = (u32)(s32)y << 0x10;
        if (rec->fA7 < 0) {
            Sound_queue_command_at(0x1FF, &rec->pos);
            Sound_queue_command_at(0x1F2, &rec->pos);
            sub->anim_request = 1;
            sub->anim_id = 6;
            sub->anim_entry = 0;
            rec->state = rec->state + 1;
        }
        return;
    case 3:
        if (rec->fA4 == 2) {
            Sound_queue_command_at(0x1F3, &rec->pos);
        }
        a4 = rec->fA4;
        if (((u32)(a4 - 2) < 9U) && !(a4 & 1)) {
            obj = (StgEffObj *)Pool_take_class60_actor();
            if (obj != NULL) {
                target = &((St1aCarrier *)rec)->point_a;
                obj->flag = 1;
                obj->kind = 0x32;
                obj->f03 = 3;
                dir.vx = target->x - rec->pos.x;
                dir.vy = 0;
                dir.vz = target->z - rec->pos.z;
                VectorNormalS(&dir, &obj->dir);
                obj->pos = *target;
                obj->pos.y = -2;
            }
        }
        if (rec->fA7 < 0) {
            sub->anim_request = 1;
            sub->anim_id = 7;
            sub->anim_entry = 0;
            rec->state = rec->state + 1;
        }
        break;
    case 4:
        if (rec->fA7 < 0) {
            sub->anim_request = 1;
            sub->anim_id = 0;
            sub->anim_entry = 0;
            rec->state = rec->state + 1;
        }
        break;
    case 5:
        if (MainGate_add_height_clamp_at_minus_33(rec, -5) != 0) {
            rec->f09 = 1;
            rec->state = 0;
            rec->f0B = 0;
        }
        break;
    case 6:
    case 7:
    case 8:
        break;
    }
}

/* Per frame, switch on state, with the sub-record at record offset 0x440. State 0 copies the
 * StgPos at Player_work_pos into it; 1 turns toward it with Bearing_step_yaw (step added to f56) and,
 * once the step is 0, sets sub fields and spawns a Pool_take_class60_actor object that is stored in
 * sub.fD8 and given the addresses of D_800B5558 and record; 2 turns toward Player_work_pos and waits
 * for fA7 < 0; 3 when fA4 is 9 calls Sound_queue_command_at(0x1FD) and sets fC to 1 on the object in
 * sub.fD8, then waits for fA7 < 0; 4 sets f09 to 1, state to 0, f0B to 0. States 0 to 3 end by
 * advancing state. States 5 to 8 do nothing. */
/* FAKEMATCH(frame-pad): the unused pad[4] gives the original's 48 B frame (sp+16..31 unused); its frame siblings are in other files (refused 2026-11-04, 2026-11-07: same-file sibling only) */
void Stg_boss_step_release_linked_object(StgRec *record) {
    StgSub440 *sub;
    s32 step;
    StgEffObj *obj;
    s32 st;
    s32 pad[4]; /* unused: the original frame is 16 bytes larger */

    st = record->state;
    sub = (StgSub440 *)((u8 *)record + 0x440); /* PS1-layout */
    switch (st) {
    case 0:
    default:
        sub->pos = *(StgPos *)Player_work_pos;
        record->state = record->state + 1;
        return;
    case 1:
        step = Bearing_step_yaw((SVECTOR *)&record->pos, (SVECTOR *)sub, record->f56 & 0xFFF, 0x80);
        if (step != 0) {
            record->f56 = record->f56 + step;
            return;
        }
        sub->anim_request = 1;
        sub->anim_id = 0xF;
        sub->anim_entry = 0;
        record->state = record->state + 1;
        obj = (StgEffObj *)Pool_take_class60_actor();
        if (obj != NULL) {
            sub->carried_shot = PS1_A(obj);
            obj->flag = 1;
            obj->kind = 0x33; /* store order kept for the match (it fixes which registers hold 1 and 0x33) */
            obj->f03 = 1;
            obj->target = PS1_A(D_800B5558);
            obj->carrier = PS1_A(record);
            return;
        }
        return;
    case 2:
        record->f56 = record->f56 + Bearing_step_yaw((SVECTOR *)&record->pos, (SVECTOR *)Player_work_pos, record->f56 & 0xFFF, 0x80);
        if (record->fA7 < 0) {
            sub->anim_request = 1;
            sub->anim_id = 0x10;
            sub->anim_entry = 0;
            record->state = record->state + 1;
        }
        break;
    case 3:
        if (record->fA4 == 9) {
            Sound_queue_command_at(0x1FD, &record->pos);
            PS1_P(StgEffObj, sub->carried_shot)->release = 1;
        }
        if (record->fA7 < 0) {
            sub->anim_request = 1;
            sub->anim_id = 0;
            sub->anim_entry = 0;
            record->state = record->state + 1;
        }
        break;
    case 4:
        record->f09 = 1;
        record->state = 0;
        record->f0B = 0;
        break;
    case 5:
    case 6:
    case 7:
    case 8:
        break;
    }
}

typedef struct {
    StgPos pos;      /* 0x00 */
    u8 pad8[0x90];
    s16 f98;         /* 0x98 */
    u8 f9A;          /* 0x9A */
    u8 f9B;          /* 0x9B */
    u8 pad9C[0x30];
    s16 frames;      /* 0xCC, frame counter */
    u8 padCE[0x2];
    u32 glow_fx;     /* 0xD0, address of the StgFx the boss carries */
    u8 padD4[0xC];
    s32 fE0;         /* 0xE0 */
} StgSub440C;
PS1_LAYOUT(StgSub440C, 0xE4);
extern s8 D_80132F58[];
extern s16 Math_cos_table[];
extern s16 D_800BBCF8[];

/* A boss's attack sequence, one step per frame by record->state: 0 (and 10) takes the player's position as the target; 1 turns towards
 * it, then spawns the glow effect it carries between the two points at 0x1D8 / 0x1F8, plays two sounds and requests animation 8; 2 throws
 * dust around itself, rises by the per-frame table D_80132F58 and moves the glow, then animation 9; 3..14 turn towards the player with an
 * alternating -0x40 / +0x40 bias, each ending its animation with a quake from one of the two points; 15 waits, 16 hands back to step 0. */
void Stg_boss_step_alternating_quakes(StgRec *record) {
    StgSub440C *attack;
    StgFx *effect;
    StgFx *secondary_effect;
    StgFx *glow;
    s32 dust_index;
    s32 step_value;
    u16 height; /* stays u16: widening it to s32 or u32 changes 15 lines */
    u32 anim_frame;

    attack = (StgSub440C *)((u8 *)record + 0x440); /* PS1-layout */
    switch (record->state) {
    case 0:
    default:
        attack->pos = ((PL_WORK *)Player_work)->pos;
        record->state += 1;
        return;
    case 1:
        step_value = Bearing_step_yaw((SVECTOR *)&record->pos, (SVECTOR *)attack, record->f56 & 0xFFF, 0x80);
        if (step_value != 0) {
            record->f56 += step_value;
            return;
        }
        glow = (StgFx *)Pool_take_small_effect();
        attack->glow_fx = PS1_A(glow);
        if (glow != NULL) {
            glow->flag = 5;
            PS1_P(StgFx, attack->glow_fx)->kind = 0x1D;
            *(s8 *)&PS1_P(StgFx, attack->glow_fx)->f0D = -0x80; /* matching form: the original stores a signed byte (li -0x80); the u8 field gives li 0x80 */
            PS1_P(StgFx, attack->glow_fx)->f0E = 1;
            PS1_P(StgFx, attack->glow_fx)->f0F = 1;
            PS1_P(StgFx, attack->glow_fx)->f3 = 3;
            PS1_P(StgFx, attack->glow_fx)->pos.x = (record->f1D8 + ((St1aCarrier *)record)->attachment.x) >> 1;
            PS1_P(StgFx, attack->glow_fx)->pos.y = (record->f1DA + ((St1aCarrier *)record)->attachment.y) >> 1;
            PS1_P(StgFx, attack->glow_fx)->pos.z = (((St1aCarrier *)record)->point_a.z + ((St1aCarrier *)record)->attachment.z) >> 1;
        }
        Sound_queue_command_at(0x1FE, &record->pos);
        Sound_queue_command_at(0x1F7, &record->pos);
        attack->f98 = 1;
        attack->f9A = 8;
        attack->f9B = 0;
        record->state += 1;
        attack->frames = 0;
        return;
    case 2:
        attack->frames += 1;
        step_value = rand() & 0x3F;
        dust_index = 0;
        do {
            effect = (StgFx *)Pool_take_small_effect();
            if (effect != NULL) {
                effect->flag = 5;
                effect->kind = 0x1D;
                effect->f0D = 3;
                effect->f0E = 1;
                effect->f3 = 0x22;
                effect->pos.x = record->pos.x + (D_800BBCF8[step_value] * 0x1000 >> 16); /* matching form: a plain >> 4 of the table entry compiles to lhu, sll 16, sra 20 (the original: lh, sra 4); with both plain the function grows from 2868 to 2876 bytes (69 differing lines) */
                effect->pos.y = -0x1F - (rand() & 0x3F);
                effect->pos.z = record->pos.z + (Math_cos_table[step_value] * 0x1000 >> 16); /* matching form, as for x */
                step_value = (step_value + 0x15) & 0x3F;
            }
            dust_index += 1;
        } while (dust_index < 2);
        if (attack->fE0 != 0 && attack->frames == 0x50) {
            effect = (StgFx *)Pool_take_small_effect();
            if (effect != NULL) {
                effect->flag = 5;
                effect->kind = 0x80;
                effect->f3 = 6;
                effect->f0F = 3;
                effect->pos = record->pos;
                effect->pos.y = -1;
            }
        }
        anim_frame = record->fA4;
        if (anim_frame >= 0x2B) {
            if (anim_frame == 0x2B) {
                Sound_queue_command_at(0x1F8, &record->pos);
                secondary_effect = (StgFx *)Pool_take_class60_actor();
                if (secondary_effect != NULL) {
                    secondary_effect->flag = 1;
                    secondary_effect->kind = 0x33;
                    secondary_effect->f3 = 0xFC;
                    ((StgRec *)secondary_effect)->pos.x = 0xFF;
                    ((StgRec *)secondary_effect)->pos.y = 0x10;
                    ((StgRec *)secondary_effect)->pos.z = 0x10;
                    ((StgRec *)secondary_effect)->pos.w = 0x500;
                    secondary_effect->f0B = 0x1E;
                    secondary_effect->f0A = 0;
                }
            }
            if (record->fA4 == 0x30) {
                effect = (StgFx *)Pool_take_small_effect();
                if (effect != NULL) {
                    effect->flag = 5;
                    effect->kind = 0x80;
                    effect->f3 = 6;
                    effect->f0F = 3;
                    effect->pos = record->pos;
                    effect->pos.y = -1;
                }
            }
            PS1_P(StgFx, attack->glow_fx)->pos.x = (record->f1D8 + ((St1aCarrier *)record)->attachment.x) >> 1;
            PS1_P(StgFx, attack->glow_fx)->pos.y = ((record->f1DA + ((St1aCarrier *)record)->attachment.y) >> 1) - 0x64;
            PS1_P(StgFx, attack->glow_fx)->pos.z = (((St1aCarrier *)record)->point_a.z + ((St1aCarrier *)record)->attachment.z) >> 1;
            PS1_P(StgFx, attack->glow_fx)->f0F += 0xA;
            if ((u8)PS1_P(StgFx, attack->glow_fx)->f0F >= 0xDC) {
                PS1_P(StgFx, attack->glow_fx)->f0F = 0xDC;
            }
            if (*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 1) {
                secondary_effect = (StgFx *)Pool_take_class60_actor();
                if (secondary_effect != NULL) {
                    secondary_effect->flag = 1;
                    secondary_effect->kind = 0x32;
                    secondary_effect->f3 = 0;
                    ((StgRec *)secondary_effect)->pos = PS1_P(StgFx, attack->glow_fx)->pos;
                }
            }
        }
        record->f56 += Bearing_step_yaw((SVECTOR *)&record->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, record->f56 & 0xFFF, 0x80);
        height = record->pos.y + D_80132F58[record->fA4];
        record->pos.y = height;
        record->f20 = (u32)(s32)height << 0x10;
        if (record->fA7 < 0 && attack->frames >= 0x5B) {
            secondary_effect = (StgFx *)Pool_take_class60_actor();
            if (secondary_effect != NULL) {
                secondary_effect->flag = 1;
                secondary_effect->kind = 0x33;
                secondary_effect->f3 = 0xFC;
                ((StgRec *)secondary_effect)->pos.y = 0x10;
                ((StgRec *)secondary_effect)->pos.z = 0x10;
                ((StgRec *)secondary_effect)->pos.w = 0x3E8;
                ((StgRec *)secondary_effect)->pos.x = 0;
                secondary_effect->f0B = 0x1E;
                secondary_effect->f0A = 0;
            }
            Sound_queue_command(0x20C, 0, 0);
            attack->f98 = 1;
            attack->f9A = 9;
            attack->f9B = 0;
            record->state += 1;
        }
        return;
    case 3:
        anim_frame = record->fA4;
        if (anim_frame < 8) {
            PS1_P(StgFx, attack->glow_fx)->pos.x = (record->f1D8 + ((St1aCarrier *)record)->attachment.x) >> 1;
            PS1_P(StgFx, attack->glow_fx)->pos.y = ((record->f1DA + ((St1aCarrier *)record)->attachment.y) >> 1) - 0x64;
            PS1_P(StgFx, attack->glow_fx)->pos.z = (((St1aCarrier *)record)->point_a.z + ((St1aCarrier *)record)->attachment.z) >> 1;
            PS1_P(StgFx, attack->glow_fx)->f0D -= 0x10;
        } else if (anim_frame == 8) {
            Pool_release_small_effect(PS1_P(u8, attack->glow_fx));
        }
        record->f56 += Bearing_step_yaw((SVECTOR *)&record->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, record->f56 & 0xFFF, 0x80);
        if (record->fA7 < 0) {
            Stg_boss_spawn_kind_32_above_player();
            attack->f98 = 1;
            attack->f9A = 0xA;
            attack->f9B = 0;
            record->state += 1;
        }
        break;
    case 4:
        record->f56 = (s16)(record->f56 - 0x40) + Bearing_step_yaw((SVECTOR *)&record->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, record->f56 & 0xFFF, 0x80); /* matching form: the (s16) keeps cc1's fold from reassociating to (step -+ 0x40) + f56; the plain sum gives 2 differing lines in each of the ten cases */
        if (record->fA7 < 0) {
            Stg_boss_spawn_kind_32_above_player();
            attack->f98 = 1;
            attack->f9A = 0xC;
            attack->f9B = 0;
            Camera_set_shake_from_distance(0x1E, 0x64, 0xFA0, (s16 *)((u8 *)record + 0x1F8)); /* PS1-layout */
            record->state += 1;
        }
        break;
    case 5:
        record->f56 = (s16)(record->f56 + 0x40) + Bearing_step_yaw((SVECTOR *)&record->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, record->f56 & 0xFFF, 0x80); /* matching form, as in case 4 */
        if (record->fA7 < 0) {
            Stg_boss_spawn_kind_32_above_player();
            attack->f98 = 1;
            attack->f9A = 0xB;
            attack->f9B = 0;
            Camera_set_shake_from_distance(0x1E, 0x64, 0xFA0, (s16 *)((u8 *)record + 0x1D8)); /* PS1-layout */
            record->state += 1;
        }
        break;
    case 6:
        record->f56 = (s16)(record->f56 - 0x40) + Bearing_step_yaw((SVECTOR *)&record->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, record->f56 & 0xFFF, 0x80); /* matching form, as in case 4 */
        if (record->fA7 < 0) {
            Stg_boss_spawn_kind_32_above_player();
            attack->f98 = 1;
            attack->f9A = 0xC;
            attack->f9B = 0;
            Camera_set_shake_from_distance(0x1E, 0x64, 0xFA0, (s16 *)((u8 *)record + 0x1F8)); /* PS1-layout */
            record->state += 1;
        }
        break;
    case 7:
        record->f56 = (s16)(record->f56 + 0x40) + Bearing_step_yaw((SVECTOR *)&record->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, record->f56 & 0xFFF, 0x80); /* matching form, as in case 4 */
        if (record->fA7 < 0) {
            Stg_boss_spawn_kind_32_above_player();
            attack->f98 = 1;
            attack->f9A = 0xB;
            attack->f9B = 0;
            Camera_set_shake_from_distance(0x1E, 0x64, 0xFA0, (s16 *)((u8 *)record + 0x1D8)); /* PS1-layout */
            record->state += 1;
        }
        break;
    case 8:
        record->f56 = (s16)(record->f56 - 0x40) + Bearing_step_yaw((SVECTOR *)&record->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, record->f56 & 0xFFF, 0x80); /* matching form, as in case 4 */
        if (record->fA7 < 0) {
            Stg_boss_spawn_kind_32_above_player();
            attack->f98 = 1;
            attack->f9A = 0xC;
            attack->f9B = 0;
            Camera_set_shake_from_distance(0x1E, 0x64, 0xFA0, (s16 *)((u8 *)record + 0x1F8)); /* PS1-layout */
            record->state += 1;
        }
        break;
    case 9:
        record->f56 = (s16)(record->f56 + 0x40) + Bearing_step_yaw((SVECTOR *)&record->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, record->f56 & 0xFFF, 0x80); /* matching form, as in case 4 */
        if (record->fA7 < 0) {
            Stg_boss_spawn_kind_32_above_player();
            attack->f98 = 1;
            attack->f9A = 0xB;
            attack->f9B = 0;
            Camera_set_shake_from_distance(0x1E, 0x64, 0xFA0, (s16 *)((u8 *)record + 0x1D8)); /* PS1-layout */
            record->state += 1;
        }
        break;
    case 11:
        record->f56 = (s16)(record->f56 - 0x40) + Bearing_step_yaw((SVECTOR *)&record->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, record->f56 & 0xFFF, 0x80); /* matching form, as in case 4 */
        if (record->fA7 < 0) {
            Stg_boss_spawn_kind_32_above_player();
            attack->f98 = 1;
            attack->f9A = 0xC;
            attack->f9B = 0;
            Camera_set_shake_from_distance(0x1E, 0x64, 0xFA0, (s16 *)((u8 *)record + 0x1F8)); /* PS1-layout */
            record->state += 1;
        }
        break;
    case 12:
        record->f56 = (s16)(record->f56 + 0x40) + Bearing_step_yaw((SVECTOR *)&record->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, record->f56 & 0xFFF, 0x80); /* matching form, as in case 4 */
        if (record->fA7 < 0) {
            Stg_boss_spawn_kind_32_above_player();
            attack->f98 = 1;
            attack->f9A = 0xB;
            attack->f9B = 0;
            Camera_set_shake_from_distance(0x1E, 0x64, 0xFA0, (s16 *)((u8 *)record + 0x1D8)); /* PS1-layout */
            record->state += 1;
        }
        break;
    case 13:
        record->f56 = (s16)(record->f56 - 0x40) + Bearing_step_yaw((SVECTOR *)&record->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, record->f56 & 0xFFF, 0x80); /* matching form, as in case 4 */
        if (record->fA7 < 0) {
            Stg_boss_spawn_kind_32_above_player();
            attack->f98 = 1;
            attack->f9A = 0xC;
            attack->f9B = 0;
            Camera_set_shake_from_distance(0x1E, 0x64, 0xFA0, (s16 *)((u8 *)record + 0x1F8)); /* PS1-layout */
            record->state += 1;
        }
        break;
    case 14:
        record->f56 = (s16)(record->f56 + 0x40) + Bearing_step_yaw((SVECTOR *)&record->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, record->f56 & 0xFFF, 0x80); /* matching form, as in case 4 */
        if (record->fA7 < 0) {
            attack->f98 = 1;
            attack->f9A = 0xE;
            attack->f9B = 0;
            Camera_set_shake_from_distance(0x1E, 0x64, 0xFA0, (s16 *)((u8 *)record + 0x1D8)); /* PS1-layout */
            record->state += 1;
        }
        break;
    case 15:
        if (record->fA7 < 0) {
            attack->f98 = 1;
            attack->f9A = 0;
            attack->f9B = 0;
            record->state += 1;
        }
        break;
    case 16:
        if (MainGate_add_height_clamp_at_minus_33(record, -5) != 0) {
            record->f09 = 1;
            record->state = 0;
            record->f0B = 0;
        }
        break;
    }
}

/* Sets f08 to 2, f09 to 0, state to 0 and f0B to 0. */
void Stg_boss_step_enter_defeat(StgRec *record) {
    record->f08 = 2;
    record->f09 = 0;
    record->state = 0;
    record->f0B = 0;
}

/* Whether the point (x, z - 0x400) lies inside an octagon centred on the origin: |x| and |z| below
 * 0x538 and |x| + |z| below 0x8E5. */
s32 St1a_pos_in_octagon_inner(StgPos *pos) {
    s32 x;
    s32 z;

    x = pos->x;
    z = pos->z - 0x400;
    if (x < 0x538 && z < 0x538 && x >= -0x537 && z >= -0x537 && z < x + 0x8E5 && z < -x + 0x8E5
        && x - 0x8E5 < z && -x - 0x8E5 < z) {
        return 1;
    }
    return 0;
}

/* The larger twin of St1a_pos_in_octagon_inner: whether the point (pos[0], pos[2] - 0x400) lies inside an octagon
 * centred on the origin, |x| and |z| below 0x59C and |x| + |z| below 0x973. */
s32 St1a_pos_in_octagon_outer(s16 *pos) {
    s32 x;
    s32 z;

    x = pos[0];
    z = pos[2] - 0x400;
    if (x < 0x59C && z < 0x59C && x >= -0x59B && z >= -0x59B && z < x + 0x973 && z < -x + 0x973
        && x - 0x973 < z && -x - 0x973 < z) {
        return 1;
    }
    return 0;
}

/* Returns 1 when the squared distance of the s16 pair (pos[0], pos[2] - 0x400) is at most
 * 0xC5C0F, else 0. */
s32 MainGate_pos_in_circle_900_at_z_400(s16 *pos) {
    s32 dx = pos[0];
    s32 dy = pos[2] - 0x400;

    return (dx * dx + dy * dy) <= 0xC5C0F;
}

/* A point of the joint table St1a_kind_16_joint_points: an offset vector in the joint's frame, a size byte and the joint index (PS1-layout: offsets in the comments). */
typedef struct {
    s16 x;           /* 0x0 */
    s16 y;           /* 0x2 */
    s16 z;           /* 0x4 */
    u8 size;         /* 0x6 */
    u8 joint;        /* 0x7 */
} StgJointPt;
PS1_LAYOUT(StgJointPt, 8);

extern StgJointPt St1a_kind_16_joint_points[18];
extern u32 St1a_joint_point_colours_a[][4];
extern u32 St1a_joint_point_colours_b[][4];

/* Fires Nearobj_append_single for the 18 points of St1a_kind_16_joint_points: each point's offset is rotated by its joint's matrix (record 0x240 + joint * 32), moved
 * to the joint's position (0x180 + joint * 8) and passed with the point's size and the slot 0x448 + i * 8; the colour word comes from St1a_joint_point_colours_a
 * (points 0..7) or St1a_joint_point_colours_b (points 8..17, last argument 0x80), row = the word at 0x520, column color_index. */
void MainGate_queue_kind_16_joint_near_objects(StgRec *record, s32 color_index) {
    SVECTOR v;
    s32 i;
    u8 *s = (u8 *)record + 0x440; /* PS1-layout */

    PS1_RESIDUE(v.pad); /* the pad halfword is stack residue on the PS1; Nearobj_append_single copies all 8 bytes */
    for (i = 0; i < 8; i++) {
        ApplyMatrixSV(&((StgJointRec *)record)->mat[St1a_kind_16_joint_points[i].joint], (SVECTOR *)&St1a_kind_16_joint_points[i], &v); /* PS1-layout: the point's x, y, z as an SVECTOR (its pad is the size and joint bytes) */
        v.vx += ((StgJointRec *)record)->pos[St1a_kind_16_joint_points[i].joint].vx; /* PS1-layout */
        v.vy += ((StgJointRec *)record)->pos[St1a_kind_16_joint_points[i].joint].vy; /* PS1-layout */
        v.vz += ((StgJointRec *)record)->pos[St1a_kind_16_joint_points[i].joint].vz; /* PS1-layout */
        /* PS1-layout: s + 8 + i * 8 is the slot at record 0x448 + i * 8, s + 0xE0 the word at record 0x520 */
        Nearobj_append_single((u8 *)&v, St1a_kind_16_joint_points[i].size, 0, 0x8000, record->f01, s + 8 + i * 8, St1a_joint_point_colours_a[*(s32 *)(s + 0xE0)][color_index], 0, 0);
    }
    for (i = 8; i < 18; i++) {
        ApplyMatrixSV(&((StgJointRec *)record)->mat[St1a_kind_16_joint_points[i].joint], (SVECTOR *)&St1a_kind_16_joint_points[i], &v); /* PS1-layout: the point's x, y, z as an SVECTOR (its pad is the size and joint bytes) */
        v.vx += ((StgJointRec *)record)->pos[St1a_kind_16_joint_points[i].joint].vx; /* PS1-layout */
        v.vy += ((StgJointRec *)record)->pos[St1a_kind_16_joint_points[i].joint].vy; /* PS1-layout */
        v.vz += ((StgJointRec *)record)->pos[St1a_kind_16_joint_points[i].joint].vz; /* PS1-layout */
        /* PS1-layout: s + 8 + i * 8 is the slot at record 0x448 + i * 8, s + 0xE0 the word at record 0x520 */
        Nearobj_append_single((u8 *)&v, St1a_kind_16_joint_points[i].size, 0, 0x8000, record->f01, s + 8 + i * 8, St1a_joint_point_colours_b[*(s32 *)(s + 0xE0)][color_index], 0, 0x80);
    }
}

/* Takes damage for the boss record: copies the life f6E to fB2, takes the first non-zero hit value (low 24 bits) of the 18 hit slots at 0x448 + i * 8 (the
 * slots MainGate_queue_kind_16_joint_near_objects hands to Nearobj_append_single) and clears them all. A hit above the remaining life ends it: with the player still alive (life >= 0) it sets the
 * player's f449, the life to 0, the halfword at 0x4D8 to -1 and the state f09 to 7 (f0A and f0B to 0); otherwise only the life drops to 0. A smaller hit plays
 * sound 0xA0, lights the record (f15E = 0x7FFF) and subtracts it; no hit sets f15E back to 0x4210. When the life changed, it finds the first of the steps
 * 6, 12, 16, 19, 25, 32, 38, 44, 48, 51 and 57 sixty-fourths of the maximum fB0 the life is at or below and, the first time for that step (one bit each in the
 * word at 0x51C), plays a pain sound: 0x204, 0x203, 0x202 or 0x201 at the steps 6, 16, 32 and 48, else 0x1FA or 0x1FB at random. */
void Stg_boss_apply_hit_damage(StgRec *record) {
    u8 *hit_work = (u8 *)record + 0x440; /* PS1-layout */
    s32 slot;
    s32 damage;
    s32 life_unit;

    record->fB2 = record->f6E;
    for (slot = 0; slot < 18; slot++) {
        damage = *(u32 *)(hit_work + 8 + slot * 8) & 0x00FFFFFF; /* PS1-layout: the hit slots at record 0x448; the low 24 bits are the damage, not an OT link */
        if (damage != 0) {
            break;
        }
    }
    for (slot = 17; slot >= 0; slot--) {
        *(u32 *)(hit_work + 8 + slot * 8) = 0; /* PS1-layout */
    }
    if (record->f6E < damage) {
        if (((PL_WORK *)Player_work)->life >= 0) {
            ((PL_WORK *)Player_work)->f449 = 1;
            record->f6E = 0;
            ((StgSub440 *)hit_work)->anim_request = -1;
            record->f09 = 7;
            record->state = 0;
            record->f0B = 0;
        } else {
            record->f6E = 0;
        }
    } else if (damage != 0) {
        Sound_queue_command_at(0xA0, &record->pos);
        record->f15E = 0x7FFF;
        record->f6E -= damage;
    } else {
        record->f15E = 0x4210;
    }
    if (record->f6E == record->fB2) {
        return;
    }
    life_unit = record->fB0 >> 6;
    if (record->f6E <= life_unit * 6) {
        if (*(u32 *)(hit_work + 0xDC) & 1) { /* PS1-layout: the flag word at record 0x51C */
            return;
        }
        *(u32 *)(hit_work + 0xDC) |= 1; /* PS1-layout */
        Sound_queue_command_at(0x204, &record->pos);
    } else if (record->f6E <= life_unit * 12) {
        if ((*(u32 *)(hit_work + 0xDC) >> 1) & 1) { /* PS1-layout; matching form: the bit is tested shifted down (srl/andi); `& 2` changes 31 lines */
            return;
        }
        *(u32 *)(hit_work + 0xDC) |= 2; /* PS1-layout */
        if (rand() & 1) {
            Sound_queue_command_at(0x1FA, &record->pos);
        } else {
            Sound_queue_command_at(0x1FB, &record->pos);
        }
    } else if (record->f6E <= life_unit * 16) {
        if ((*(u32 *)(hit_work + 0xDC) >> 2) & 1) { /* PS1-layout */
            return;
        }
        *(u32 *)(hit_work + 0xDC) |= 4; /* PS1-layout */
        Sound_queue_command_at(0x203, &record->pos);
    } else if (record->f6E <= life_unit * 19) {
        if ((*(u32 *)(hit_work + 0xDC) >> 3) & 1) { /* PS1-layout */
            return;
        }
        *(u32 *)(hit_work + 0xDC) |= 8; /* PS1-layout */
        if (rand() & 1) {
            Sound_queue_command_at(0x1FA, &record->pos);
        } else {
            Sound_queue_command_at(0x1FB, &record->pos);
        }
    } else if (record->f6E <= life_unit * 25) {
        if ((*(u32 *)(hit_work + 0xDC) >> 4) & 1) { /* PS1-layout */
            return;
        }
        *(u32 *)(hit_work + 0xDC) |= 0x10; /* PS1-layout */
        if (rand() & 1) {
            Sound_queue_command_at(0x1FA, &record->pos);
        } else {
            Sound_queue_command_at(0x1FB, &record->pos);
        }
    } else if (record->f6E <= life_unit * 32) {
        if ((*(u32 *)(hit_work + 0xDC) >> 5) & 1) { /* PS1-layout */
            return;
        }
        *(u32 *)(hit_work + 0xDC) |= 0x20; /* PS1-layout */
        Sound_queue_command_at(0x202, &record->pos);
    } else if (record->f6E <= life_unit * 38) {
        if ((*(u32 *)(hit_work + 0xDC) >> 6) & 1) { /* PS1-layout */
            return;
        }
        *(u32 *)(hit_work + 0xDC) |= 0x40; /* PS1-layout */
        if (rand() & 1) {
            Sound_queue_command_at(0x1FA, &record->pos);
        } else {
            Sound_queue_command_at(0x1FB, &record->pos);
        }
    } else if (record->f6E <= life_unit * 44) {
        if ((*(u32 *)(hit_work + 0xDC) >> 7) & 1) { /* PS1-layout */
            return;
        }
        *(u32 *)(hit_work + 0xDC) |= 0x80; /* PS1-layout */
        if (rand() & 1) {
            Sound_queue_command_at(0x1FA, &record->pos);
        } else {
            Sound_queue_command_at(0x1FB, &record->pos);
        }
    } else if (record->f6E <= life_unit * 48) {
        if ((*(u32 *)(hit_work + 0xDC) >> 8) & 1) { /* PS1-layout */
            return;
        }
        *(u32 *)(hit_work + 0xDC) |= 0x100; /* PS1-layout */
        Sound_queue_command_at(0x201, &record->pos);
    } else if (record->f6E <= life_unit * 51) {
        if ((*(u32 *)(hit_work + 0xDC) >> 9) & 1) { /* PS1-layout */
            return;
        }
        *(u32 *)(hit_work + 0xDC) |= 0x200; /* PS1-layout */
        if (rand() & 1) {
            Sound_queue_command_at(0x1FA, &record->pos);
        } else {
            Sound_queue_command_at(0x1FB, &record->pos);
        }
    } else if (record->f6E <= life_unit * 57) {
        if ((*(u32 *)(hit_work + 0xDC) >> 10) & 1) { /* PS1-layout */
            return;
        }
        *(u32 *)(hit_work + 0xDC) |= 0x400; /* PS1-layout */
        if (rand() & 1) {
            Sound_queue_command_at(0x1FA, &record->pos);
        } else {
            Sound_queue_command_at(0x1FB, &record->pos);
        }
    }
}

/* Adds height_step to pos.y (16-bit); when the result is below -0x32 sets pos.y to -0x33 and returns 1,
 * else returns 0. Always sets f1C, f20, f24 to pos.x, pos.y, pos.z shifted left by 16. */
s32 MainGate_add_height_clamp_at_minus_33(StgRec *record, s32 height_step) {
    s16 next_height;
    s32 clamped;

    next_height = (u16)record->pos.y + height_step;
    record->pos.y = next_height;
    clamped = 0;
    if (next_height < -0x32) {
        record->pos.y = -0x33;
        clamped = 1;
    }
    record->f1C = (u32)(s32)record->pos.x << 0x10;
    record->f20 = (u32)(s32)record->pos.y << 0x10;
    record->f24 = (u32)(s32)record->pos.z << 0x10;
    return clamped;
}

/* Adds height_step to pos.y (16-bit); when the result is -1 or more sets pos.y to -1 and returns 1,
 * else returns 0. Always sets f1C, f20, f24 to pos.x, pos.y, pos.z shifted left by 16. */
s32 MainGate_add_height_clamp_at_minus_1(StgRec *record, s32 height_step) {
    s16 next_height;
    s32 clamped;

    next_height = (u16)record->pos.y + height_step;
    record->pos.y = next_height;
    clamped = 0;
    if (next_height >= -1) {
        record->pos.y = -1;
        clamped = 1;
    }
    record->f1C = (u32)(s32)record->pos.x << 0x10;
    record->f20 = (u32)(s32)record->pos.y << 0x10;
    record->f24 = (u32)(s32)record->pos.z << 0x10;
    return clamped;
}

/* Allocates a record with Pool_take_class60_actor and, when non-NULL, sets flag to 1, kind to 0x32, f03 to
 * 1, pos to the StgPos at Player_work_pos with pos.y reduced by 0x3E8. */
void Stg_boss_spawn_kind_32_above_player(void) {
    StgEffObj *obj;

    obj = (StgEffObj *)Pool_take_class60_actor();
    if (obj != NULL) {
        ((ObjHdr *)obj)->flag = 1;
        ((ObjHdr *)obj)->kind = 0x32;
        obj->f03 = 1;
        obj->pos = *(StgPos *)Player_work_pos;
        obj->pos.y = (u16)obj->pos.y - 0x3E8;
    }
}

/* Allocates a record with Pool_take_class40_actor. When non-NULL: sets f00 to 1, f02 to 0x16, pos to (0,
 * -0x33, 0x400), clears f04, f44 to f58, sets mask 0x20 of f06, sets fix to pos shifted left by
 * 16 and copies pos, fix and rot to pos2, fix2 and rot2, calls Hud_rows_clear, stores byte 8 of
 * the Stage_class_40_kind_table entry for f02, shifted left by 8, in f6E, fB0 and fB2, then calls
 * Hud_row_take(r, 0, 0, 0x81, 0x806468) and Hud_life_gauge_blink_hold. Returns the record, or NULL when the
 * allocation failed. */
StgRec *MainGate_spawn_kind_16_hud_actor(void) {
    StgRec *r = (StgRec *)Pool_take_class40_actor();
    s32 v;

    if (r != NULL) {
        r->f00 = 1;
        r->f02 = 0x16;
        r->pos.y = -0x33;
        r->pos.z = 0x400;
        r->pos.x = 0;
        r->f04 = 0;
        r->rot_z = 0;
        r->f56 = 0;
        r->rot_x = 0;
        r->vel_z = 0;
        r->vel_y = 0;
        r->vel_x = 0;
        r->f06 |= 0x20;
        ((StgMove *)r)->fix.x = (u32)r->pos.x << 16;
        ((StgMove *)r)->fix.y = (u32)r->pos.y << 16;
        ((StgMove *)r)->fix.z = (u32)r->pos.z << 16;
        ((StgMove *)r)->pos2 = ((StgMove *)r)->pos;
        ((StgMove *)r)->fix2 = ((StgMove *)r)->fix;
        ((StgMove *)r)->rot2 = ((StgMove *)r)->rot;
        Hud_rows_clear();
        v = (u32)PS1_P(u8, *PS1_P(u32, Stage_class_40_kind_table + r->f02 * 4))[8] << 8; /* PS1-layout: entry of the table, byte +8 */
        r->f6E = v;
        r->fB0 = v;
        r->fB2 = v;
        Hud_row_take((u8 *)r, 0, 0, 0x81, 0x806468);
        Hud_life_gauge_blink_hold();
    } else {
        return NULL; /* the return in each arm (null arm first) keeps the early-out layout */
    }
    return r;
}

/* Two-state step on f08. State 0 (init): f00 mask 0x02, Table_lookup_entry_stage, clears f44..f4A and f78, scale/colour, animation 0x14
 * (Actor_anim_select_yaw_pose), clears f0C..f0F, advances f08. State 1: Actor_move_by_heading with f44 when it is nonzero; then a set f0C starts
 * animation f0D and clears f0C, else Actor_anim_tick_b. St1a_pool_40_kind_16_handlers[1]: class-0x40 kind 0x16, sub 1. */
void MainGate_step_kind_16_sub_1_actor(ObjHdr *header) {
    StgRec *record = (StgRec *)header;
    s32 forward_speed;

    switch (record->f08) {
    case 0:
        record->f00 |= 2;
        Table_lookup_entry_stage((u8 *) record, NULL);
        STG_SET_HALF_PAIR(record->vel_x, record->vel_y, 0, 0);
        STG_SET_HALF_PAIR(record->vel_z, record->f4A, 0, 0);
        record->scale_xy = 0x02000200;
        STG_SET_SCALEZ_COLOUR(record, 0x200, 0x4210);
        record->f78 = 0;
        Actor_anim_select_yaw_pose((u8 *) record, 0x14, 0);
        record->f0C = 0;
        record->f0D = 0;
        record->f0E = 0;
        record->f0F = 0;
        record->f08 = record->f08 + 1;
        return;
    case 1:
        forward_speed = record->vel_x;
        if (forward_speed != 0) {
            Actor_move_by_heading((u8 *) record, forward_speed, 0, 0);
        }
        if (record->f0C == 0) {
            Actor_anim_tick_b((u8 *) record);
            return;
        }
        Actor_anim_select_yaw_pose((u8 *) record, (s32) record->f0D, 0);
        record->f0C = 0;
        return;
    }
}

/* Copies pos, fix and rot to pos2, fix2 and rot2, then calls the handler St1a_sprite_drop_states[f08] with
 * the record. */
void Stg_sprite_drop_run(ObjHdr *h) {
    StgRec *record = (StgRec *)h;
    ((StgMove *)record)->pos2 = ((StgMove *)record)->pos;
    ((StgMove *)record)->fix2 = ((StgMove *)record)->fix;
    ((StgMove *)record)->rot2 = ((StgMove *)record)->rot;
    PS1_FN(StgFn, St1a_sprite_drop_states[record->f08])(record);
}

/* File-local sprite/shot tail at 0x90..0x9B of a StgRec: unsigned previous position (fx_x, fx_y, fx_z),
 * sprite size (fx_size) and animation phase (fx_phase). Readers (all lhu):
 *   fx_x, fx_y, fx_z: Stg_enemy_shot_fly_aimed, Stg_enemy_shot_fly_kind1, Stg_enemy_shot_fly_kind2
 *   fx_size: Stg_sprite_drop_init, Stg_sprite_drop_step, Stg_enemy_shot_fly_aimed, Stg_enemy_shot_fly_kind1, Stg_enemy_shot_fly_kind2
 *   fx_phase: Stg_sprite_drop_step, Stg_enemy_shot_fly_aimed, Stg_enemy_shot_fly_kind1, Stg_enemy_shot_fly_kind2
 */
typedef struct {
    u8 pad00[0x90];
    u16 fx_x;     /* 0x90 */
    u16 fx_y;     /* 0x92 */
    u16 fx_z;     /* 0x94 */
    u8 pad96[0x2];
    u16 fx_size;  /* 0x98 */
    u16 fx_phase; /* 0x9A */
} St1aSpriteFxRec;
PS1_LAYOUT(St1aSpriteFxRec, 0x9C);

/* Sets up the effect record that st05's func_801204C4 steps from its table st05's D_80131CDC (state 0): bits 0x22 of f00, a sprite packet (+0x88 header, +0x8C colour, +0x90..+0x94 the position, +0x96 / +0x97 the
 * texture bytes: 0x40 / 0x80, or the first pair of St1a_sprite_drop_u (flag 8 clear) / St1a_sprite_drop_alt_u with flag 1 of f0F set; +0x98 the size, +0x9A cleared), the kind byte f0E and the lifetime f0B from the flag bits
 * of f0F (1, 2, 0x10, 0x20), starts the effect Nearobj_append_single on +0xBC and sets the state f08 to 2 when Contact_probe_actor returns nonzero, else to the next one.
 * The same function as st05's Stg_sprite_drop_init (identical asm: tools/families.py).
 * Slot 0 of the sprite drop's state table (by f08) St1a_sprite_drop_states. */
void Stg_sprite_drop_init(StgRec *record) {
    u32 flags;

    record->f00 |= 0x22;
    ((St1aSpriteFxRec *)record)->fx_phase = 0;
    /* `record->f0F` is read 5 times: cached in a local it gives 33 differing lines (452 -> 436 B) (formlint) */
    flags = record->f0F;
    if (!(flags & 1)) {
        ((StgEffectMotionRec *)record)->shape_u = 0x40;
        ((StgEffectMotionRec *)record)->shape_v = 0x80;
        if (!(record->f0F & 0x10)) {
            record->f8C = 0x2C808080;
        } else {
            record->f8C = 0x2C6060C0;
        }
        record->f88 = 0x3D08000E;
    } else {
        if (!(flags & 8)) {
            ((StgEffectMotionRec *)record)->shape_u = St1a_sprite_drop_u[0];
            ((StgEffectMotionRec *)record)->shape_v = St1a_sprite_drop_v[0];
        } else {
            ((StgEffectMotionRec *)record)->shape_u = St1a_sprite_drop_alt_u[0];
            ((StgEffectMotionRec *)record)->shape_v = St1a_sprite_drop_alt_v[0];
        }
        record->f8C = 0x2C808080;
        record->f88 = 0x3D48000E;
    }
    ((St1aSpriteFxRec *)record)->fx_x = record->pos.x;
    ((St1aSpriteFxRec *)record)->fx_y = record->pos.y;
    ((St1aSpriteFxRec *)record)->fx_z = record->pos.z;
    if (!(record->f0F & 2)) {
        ((St1aSpriteFxRec *)record)->fx_size = 0x20;
        if (!(record->f0F & 0x10)) {
            record->f0E = 4;
        } else {
            record->f0E = 0x20;
        }
    } else {
        ((St1aSpriteFxRec *)record)->fx_size = 0x10;
        record->f0E = 8;
    }
    if (!(record->f0F & 0x20)) {
        record->f0B = 0xF0;
    } else {
        record->f0B = 0x4B;
    }
    record->f10 = 0;
    record->f78 = 0;
    STG_SET_HALF_PAIR(record->fBC, record->fBE, 0, 0);
    Nearobj_append_single((u8 *)&record->pos, ((St1aSpriteFxRec *)record)->fx_size, 0, 0xA000, record->f01, (u8 *)record + 0xBC /* PS1-layout */,
                  *(s8 *)&record->f0E | 0x08000000, 0, 0x80);
    if (Contact_probe_actor((u8 *)record) != 0) {
        record->f08 = 2;
    } else {
        record->f08 = record->f08 + 1;
    }
}

/* Per frame: decrements f0B. With mask 0x01 of f0F clear it advances the halfword at record
 * offset 0x9A by 8 (masked 0x3F); otherwise it sets the bytes at 0x96 and 0x97 from the
 * St1a_sprite_drop_u table (St1a_sprite_drop_alt_u when mask 0x08 of f0F is set) at index ((0xF0 - f0B) % 6) * 2,
 * sets f8C and calls Shadow_queue_at_ground(&pos, 0x30, 0x200, 0). While f0B is nonzero and pos.y is
 * negative it adds f4C, f4E, f50 to f44, f46, f48, adds those shifted left by 8 to f1C, f20,
 * f24, calls Math_round_fixed_to_s16 and copies pos to the halfwords at 0x90 to 0x94; otherwise it clears
 * f00 and calls Pool_defer_class60_free. Then, when mask 0x02000000 of the word at 0xBC is set, it clears
 * that word, advances f08 and returns; otherwise it calls Nearobj_append_single, clears the word, calls
 * Contact_probe_actor (nonzero advances f08) and, with mask 0x04 of f0F clear, calls Stage_idx_damage_hit_mask(r,
 * 0x28).
 * Slot 1 of the sprite drop's state table (by f08) St1a_sprite_drop_states. */
void Stg_sprite_drop_step(StgRec *record) {
    s32 idx;
    s32 r;
    u32 flags;
    /* Widening `cnt`: u8 -> u32: formlint 19 differing lines, size 616 -> 608 B. */
    /* Widening `cnt`: u8 -> s32: formlint 18 differing lines, size 616 -> 612 B. */
    u8 cnt;

    flags = record->f0F;
    cnt = record->f0B - 1;
    record->f0B = cnt;
    if (!(flags & 1)) {
        ((St1aSpriteFxRec *)record)->fx_phase = (((St1aSpriteFxRec *)record)->fx_phase + 8) & 0x3F;
    } else {
        idx = (0xF0 - cnt) % 6;
        if (!(flags & 8)) {
            ((StgEffectMotionRec *)record)->shape_u = St1a_sprite_drop_u[idx * 2];
            ((StgEffectMotionRec *)record)->shape_v = St1a_sprite_drop_v[idx * 2];
        } else {
            ((StgEffectMotionRec *)record)->shape_u = St1a_sprite_drop_alt_u[idx * 2];
            ((StgEffectMotionRec *)record)->shape_v = St1a_sprite_drop_alt_v[idx * 2];
        }
        record->f8C = 0x2C808080;
        PC_HOOK(key_part, 0);
        Shadow_queue_at_ground(&record->pos, 0x30, 0x200, 0);
    }
    if ((record->f0B != 0) && (record->pos.y < 0)) {
        /* Caching record->vel_x: formlint 17 differing lines. */
        record->vel_x = record->vel_x + record->accel_x;
        /* Caching record->vel_y: formlint 16 differing lines. */
        record->vel_y = record->vel_y + record->accel_y;
        /* Caching record->vel_z: formlint 21 differing lines. */
        record->vel_z = record->vel_z + record->f50;
        record->f1C = record->f1C + (s32)((u32)(s32)record->vel_x << 8);
        record->f20 = record->f20 + (s32)((u32)(s32)record->vel_y << 8);
        record->f24 = record->f24 + (s32)((u32)(s32)record->vel_z << 8);
        Math_round_fixed_to_s16(((StgMotionArr *)record)->fix.values, ((StgMotionArr *)record)->pos.values);
        ((St1aSpriteFxRec *)record)->fx_x = record->pos.x;
        ((St1aSpriteFxRec *)record)->fx_y = record->pos.y;
        ((St1aSpriteFxRec *)record)->fx_z = record->pos.z;
    } else {
        record->f00 = 0;
        Pool_defer_class60_free((u8 *)record);
    }
    if (((StgRecWords *)record)->wBC & 0x02000000) { /* PS1-layout */
        STG_SET_HALF_PAIR(record->fBC, record->fBE, 0, 0);
        record->f08 = record->f08 + 1;
        return;
    }
    Nearobj_append_single((u8 *)&record->pos, ((St1aSpriteFxRec *)record)->fx_size, 0, 0xA000, record->f01, (u8 *)record + 0xBC /* PS1-layout */, *(s8 *)&record->f0E | 0x08000000, 0, 0x80);
    STG_SET_HALF_PAIR(record->fBC, record->fBE, 0, 0);
    r = Contact_probe_actor((u8 *)record);
    if (r != 0) {
        record->f08 = record->f08 + 1;
    }
    if (!(record->f0F & 4)) {
        Stage_idx_damage_hit_mask(r, 0x28);
    }
}

/* Allocates a Pool_take_small_effect effect. When non-NULL, fills it with Stg_sprite_drop_set_end_fx_kind7(rec, fx) if mask
 * 0x01 of f0F is set, else Stg_sprite_drop_set_end_fx_kind3(rec, fx). In every case it then clears f00 and calls
 * Pool_defer_class60_free(rec).
 * Slot 2 of the sprite drop's state table (by f08) St1a_sprite_drop_states. */
void Stg_sprite_drop_end(StgRec *record) {
    StgFx *fx;

    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        /* f00 = 0 is stored in each arm (a shared store after the if compiles differently) */
        if (record->f0F & 1) {
            Stg_sprite_drop_set_end_fx_kind7(record, fx);
            record->f00 = 0;
        } else {
            Stg_sprite_drop_set_end_fx_kind3(record, fx);
            record->f00 = 0;
        }
    } else {
        record->f00 = 0;
    }
    Pool_defer_class60_free((u8 *)record);
}

/* Sets effect's kind to 7, f2 to 0x80, f3 to 0x42 and f38 to the record's pos. */
void Stg_sprite_drop_set_end_fx_kind7(StgRec *record, StgFx *effect) {
    effect->flag = 7;
    effect->kind = 0x80;
    effect->f3 = 0x42;
    effect->pos = record->pos;
}

/* Sets effect's kind to 3, f2 to 0x83, f3 to 0, f1C to pos.x, f1E to -1 and f20 to pos.z. */
void Stg_sprite_drop_set_end_fx_kind3(StgRec *record, StgFx *effect) {
    effect->flag = 3;
    effect->kind = 0x83;
    effect->f3 = 0;
    effect->f1C = record->pos.x;
    effect->f1E = -1;
    effect->f20 = record->pos.z;
}

/* Runs the state handler of a stage record: calls the function that the table St1a_spark_emitter_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St1a_dispatch_spark_emitter(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St1a_spark_emitter_handlers[obj->f08])(obj);
}

/* Sets f08 to 1, f09, state, f0B, f0C and f0D to 0 and f0E to 0x18. Sets pos to the high
 * halfwords of f1C, f20 and f24, copying them to the halfwords at record offsets 0x90, 0x92 and
 * 0x94, copies fix and pos to fix2 and pos2, and sets fCC to ratan2 of the differences (the
 * value at Player_work_pos minus pos.x, the value at D_800B51C8 minus pos.z). */
void Stg_spark_emitter_init(StgRec *rec) {
    StgMove *m;
    u32 y;
    u32 z;
    u32 x;

    m = (StgMove *)rec;
    x = ((StgRecPosHalves *)rec)->f1C_hi; /* PS1-layout */
    y = ((StgRecPosHalves *)rec)->f20_hi; /* PS1-layout */
    z = ((StgRecPosHalves *)rec)->f24_hi; /* PS1-layout */
    rec->f08 = 1;
    rec->f09 = 0;
    rec->state = 0;
    rec->f0B = 0;
    rec->f0C = 0;
    rec->f0D = 0;
    rec->f0E = 0x18;
    rec->pos.x = x;
    ((StgEffectMotionRec *)rec)->effect_x = x;
    rec->pos.y = y;
    ((StgEffectMotionRec *)rec)->effect_y = y;
    rec->pos.z = z;
    ((StgEffectMotionRec *)rec)->effect_z = z;
    m->fix2 = m->fix;
    m->pos2 = m->pos;
    rec->fCC = ratan2(*Player_work_pos - rec->pos.x, *D_800B51C8 - rec->pos.z);
}

/* Gets a record from Nearobj_lookup_id((s8)f0F) and allocates a Pool_take_small_effect effect. When the
 * effect is non-NULL, it fills it (f0C from f01, f0D, f28 from fCC, position from the halfwords
 * at 0x188 to 0x18C of the first record), increments f0C, decrements f0E and, when f0E reaches
 * 0, advances f08. Always increments f0D. */
void Stg_spark_emitter_spawn_step(StgRec *rec) {
    StgRec *anchor;
    StgFx *fx;
    s8 left; /* left stays s8 (the asm's width): s32 changes 3 differing lines, size 228 -> 224 B (formlint NEEDED) */

    anchor = (StgRec *)Nearobj_lookup_id((s8)rec->f0F);
    fx = (StgFx *)Pool_take_small_effect();
    if (fx != 0) {
        fx->flag = 1;
        fx->kind = 0x13;
        fx->f3 = 0;
        fx->f0C = rec->f01;
        fx->f0D = rec->f0D;
        fx->f28 = rec->fCC;
        fx->f1C = *(u16 *)((u8 *)anchor + 0x188); /* PS1-layout */
        fx->f1E = *(u16 *)((u8 *)anchor + 0x18A); /* PS1-layout */
        fx->f20 = *(u16 *)((u8 *)anchor + 0x18C); /* PS1-layout */
        rec->f0C = rec->f0C + 1;
        left = rec->f0E - 1;
        rec->f0E = left;
        if (left == 0) {
            rec->f08 = rec->f08 + 1;
        }
    }
    rec->f0D = rec->f0D + 1;
}

/* Calls Pool_defer_class60_free(rec) when f0C is 0. */
void Stg_spark_emitter_release_when_idle(StgRec *record) {
    if (record->f0C == 0) {
        Pool_defer_class60_free((u8 *)record);
    }
}

/* Runs the state handler of a stage record: calls the function that the table St1a_enemy_shot_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St1a_dispatch_enemy_shot(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St1a_enemy_shot_handlers[obj->f08])(obj);
}

/* Initializes the record: sets f88, f8C, f10 and f78, sets mask 0x22 of f00, sets pos to the
 * high halfwords of f1C, f20 and f24 (also copied to the halfwords at 0x90 to 0x94), copies fix
 * and pos to fix2 and pos2 and sets the bytes and halfwords at 0x96 to 0x9A and f0D. Then switch
 * on f03: cases 3 and 0 set f08 to 1, f0B to 0x78 and set f44 and f48 from rsin and rcos of f64
 * and f46 from the player's f3EA (case 3 first changes the halfword at 0x98, f8C and f0D); case
 * 1 sets f08 to 2, f0B to 0x3C and f56 from f64; case 2 sets f08 to 3, f0B to 0x3C, f44 from f0C
 * and f56 from f64. Ends with Contact_probe_actor (nonzero calls Pool_defer_class60_free), f9C = 0 and
 * Sound_queue_command_at(0x1AF, &pos).
 * Slot 0 of the enemy shot's state table (by f08) St1a_enemy_shot_handlers. */
void Stg_enemy_shot_init(StgRec *rec) {
    u32 x, y, z;
    s32 mode;
    PL_WORK *pl = (PL_WORK *)Player_work; /* held in a register across the calls (matching form) */

    rec->f88 = 0x3D08000E;
    rec->f8C = 0x2C808080;
    rec->f10 = 0;
    rec->f78 = 0;
    rec->f00 |= 0x22;
    /* the upper halves of the fix words 0x1C/0x20/0x24, read after the flag store (matching order) */
    x = ((StgRecPosHalves *)rec)->f1C_hi; /* PS1-layout */
    y = ((StgRecPosHalves *)rec)->f20_hi; /* PS1-layout */
    z = ((StgRecPosHalves *)rec)->f24_hi; /* PS1-layout */
    rec->pos.x = x;
    ((St1aSpriteFxRec *)rec)->fx_x = x;
    rec->pos.y = y;
    ((St1aSpriteFxRec *)rec)->fx_y = y;
    rec->pos.z = z;
    ((St1aSpriteFxRec *)rec)->fx_z = z;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    mode = rec->f03;
    ((StgEffectMotionRec *)rec)->shape_u = 0xE0;
    ((StgEffectMotionRec *)rec)->shape_v = 0x20;
    ((St1aSpriteFxRec *)rec)->fx_size = 0x20;
    rec->f0D = 0x14;
    ((St1aSpriteFxRec *)rec)->fx_phase = 0;
    switch (mode) {
    case 3:
        ((St1aSpriteFxRec *)rec)->fx_size = 0x30;
        rec->f8C = 0x2C8080FF;
        rec->f0D = 0x28;
        /* fallthrough */
    case 0:
        rec->f08 = 1;
        rec->f09 = 0;
        rec->state = 0;
        rec->f0B = 0x78;
        rec->f0E = 0;
        rec->vel_x = (u32)(-rsin(rec->f64) * 9) >> 10;
        rec->vel_y = (pl->f3EA - rec->pos.y) / ((Actor_position_distance((Pos14 *)rec, (Pos14 *)pl) + 0x24) / 36);
        rec->vel_z = (u32)(-rcos(rec->f64) * 9) >> 10;
        rec->accel_x = 0;
        rec->accel_y = 0;
        rec->f50 = 0;
        break;
    case 1:
        rec->f08 = 2;
        rec->f0B = 0x3C;
        rec->f09 = 0;
        rec->state = 0;
        rec->f0E = 0;
        rec->vel_x = 0x200;
        rec->vel_y = 0;
        rec->vel_z = 0;
        rec->accel_x = 0;
        rec->accel_y = 0;
        rec->f50 = 0;
        rec->rot_x = 0;
        rec->rot_z = 0;
        rec->f56 = rec->f64;
        break;
    case 2:
        rec->f08 = 3;
        rec->f0B = 0x3C;
        rec->f09 = 0;
        rec->state = 0;
        rec->f0E = 0;
        rec->vel_y = 0;
        rec->vel_z = 0;
        rec->accel_x = 0;
        rec->accel_y = 0;
        rec->f50 = 0;
        rec->rot_x = 0;
        rec->rot_z = 0;
        rec->vel_x = (s32)((u32)(u8)rec->f0C << 24) >> 20;
        rec->f56 = rec->f64;
        break;
    }
    if (Contact_probe_actor((u8 *)rec) != 0) {
        Pool_defer_class60_free((u8 *)rec);
    }
    rec->f9C = 0;
    Sound_queue_command_at(0x1AF, &rec->pos);
}

/* FUNCTIONAL: equivalence checked against the asm by the functest (src/pc/functest/st1a_Stg_enemy_shot_fly_aimed.c). The best plain form is 13 differing lines (600 B against 604 B, permuter score 515):
 * cc1 computes &f1C and &pos, the arguments of Math_round_fixed_to_s16, before the join of the state update where the original computes them after it (docs/hard/hard-m7-sweep83.md).
 *
 * The per-tick step of an effect object (PS1-layout record): saves the motion block (fix2 = fix, pos2 = pos), counts the byte f0B down and ends the object (Pool_defer_class60_free) when it reaches 0.
 * Otherwise the animation state advances 0, 2, 4, 6, 0 ...; it indexes the byte tables D_801330A4 / D_801330A5 for the bytes +0x96 / +0x97, the phase +0x9A advances by 8 (mod 64), the velocity
 * (f44 + f4C, f46, f48 + f50, 16.16) moves the fixed-point position f1C.. and Math_round_fixed_to_s16 turns that into pos. The trail counter f0E (a signed byte) spawns a trail effect (Pool_take_small_effect: kind 1,
 * +2 = 0xF, +3 = 4, the previous position +0x90..+0x94 at its +0x1C..) when it is 0 or counts down to 0 and the allocation succeeds (f0E is then 2; on failure it stays 0); the previous position becomes pos. Always last: a hit (Contact_probe_actor
 * nonzero, or the flag 0x02000000 of f9C) sets the state f08 = 4 and the bytes +0x96 / +0x97 to 0 / 0x40; else with the flag f00 & 1 it starts the effect Nearobj_append_single on pos. f9C is cleared. */
extern u8 D_801330A4[];
extern u8 D_801330A5[];

/* Per frame: copies fix and pos to fix2 and pos2 and decrements f0B; at 0 it calls
 * Pool_defer_class60_free(rec). Otherwise it steps state by 2 (6 wraps to 0), sets the bytes at 0x96 and
 * 0x97 from D_801330A4 and D_801330A5 at the new state, advances the halfword at 0x9A by 8
 * (masked 0x3F), moves fix by (f44 + f4C, f46, f48 + f50) shifted left by 16, calls
 * Math_round_fixed_to_s16, counts f0E down and, when it is 0, spawns a Pool_take_small_effect effect at the
 * halfwords at 0x90 to 0x94 (then f0E = 2), and copies pos to those halfwords. Then, when
 * Contact_probe_actor is nonzero or mask 0x02000000 of f9C is set, it sets f08 to 4 and the bytes at
 * 0x96 and 0x97 to 0 and 0x40; else when mask 0x01 of f00 is set it calls Nearobj_append_single. It
 * always clears f9C.
 * Slot 1 of the enemy shot's state table (by f08) St1a_enemy_shot_handlers. */
void Stg_enemy_shot_fly_aimed(StgRec *record) {
    StgFx *fx;
    s8 cnt; /* narrow, as the original (lb, then sll 24 for the test): an s32 changes 14 lines and shrinks the function from 604 to 592 bytes */
    s32 s;
    s32 t;

    ((StgMove *)record)->fix2 = ((StgMove *)record)->fix;
    ((StgMove *)record)->pos2 = ((StgMove *)record)->pos;
    record->f0B = record->f0B - 1; /* stored, then tested from the register: a cached local changes 11 lines and shrinks the function from 604 to 596 bytes */
    if (record->f0B == 0) {
        Pool_defer_class60_free((u8 *)record);
    } else {
        t = record->state;
        if (t == 6) {
            s = 0;
        } else {
            s = t + 2;
        }
        record->state = s;
        ((StgEffectMotionRec *)record)->shape_u = D_801330A4[s & 0xFF];
        ((StgEffectMotionRec *)record)->shape_v = D_801330A5[record->state];
        ((St1aSpriteFxRec *)record)->fx_phase = (((St1aSpriteFxRec *)record)->fx_phase + 8) & 0x3F;
        ((StgMove *)record)->fix.x += (u32)(s32)(record->vel_x + record->accel_x) << 16;
        ((StgMove *)record)->fix.y += (u32)(s32)record->vel_y << 16;
        ((StgMove *)record)->fix.z += (u32)(s32)(record->vel_z + record->f50) << 16;
        Math_round_fixed_to_s16(((StgMotionArr *)record)->fix.values, ((StgMotionArr *)record)->pos.values);
        cnt = record->f0E;
        if (cnt != 0) {
            cnt = cnt - 1;
            record->f0E = cnt;
        }
        if (cnt == 0) {
            fx = (StgFx *)Pool_take_small_effect();
            if (fx != NULL) {
                fx->flag = 1;
                fx->kind = 0xF;
                fx->f3 = 4;
                fx->f0C = 0;
                fx->f1C = ((St1aSpriteFxRec *)record)->fx_x;
                fx->f1E = ((St1aSpriteFxRec *)record)->fx_y;
                fx->f20 = ((St1aSpriteFxRec *)record)->fx_z;
                record->f0E = 2;
            }
        }
        ((St1aSpriteFxRec *)record)->fx_x = ((StgMove *)record)->pos.x;
        ((St1aSpriteFxRec *)record)->fx_y = ((StgMove *)record)->pos.y;
        ((St1aSpriteFxRec *)record)->fx_z = ((StgMove *)record)->pos.z;
    }
    if (Contact_probe_actor((u8 *)record) != 0 || (record->f9C & 0x02000000)) {
        record->f08 = 4;
        ((StgEffectMotionRec *)record)->shape_u = 0;
        ((StgEffectMotionRec *)record)->shape_v = 0x40;
    } else if (record->f00 & 1) {
        Nearobj_append_single((u8 *)&((StgMove *)record)->pos, ((St1aSpriteFxRec *)record)->fx_size + 0x10, 0, 0xA000, record->f01, (u8 *)record + 0x9C, record->f0D | 0x08000000, 0, 0x80); /* PS1-layout */
    }
    record->f9C = 0;
}

/* The same function as st09's Stg_enemy_shot_fly_kind1 (identical asm: tools/families.py). */
/* Saves position and fixed position, counts down f0B and updates movement,
 * texture fields and periodic effects. Collision selects f08 = 4; the expiry
 * path calls Pool_defer_class60_free. The object identity is unknown.
 * Slot 2 of the enemy shot's state table (by f08) St1a_enemy_shot_handlers. */
void Stg_enemy_shot_fly_kind1(StgRec *rec) {
    StgFx *effect;
    u32 current_state;
    s32 next_state;

    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    rec->f0B = rec->f0B - 1; /* reread, not cached in a local: a local is 11 differing lines, 536 -> 528 B (formlint) */
    if (rec->f0B == 0) {
        Pool_defer_class60_free((u8 *)rec);
    } else {
        current_state = rec->state;
        /* Matching form: the else arm (assigning next_state = current_state + 2 first changes the registers). */
        if (current_state == 6) {
            next_state = 0;
        } else {
            next_state = current_state + 2;
        }
        rec->state = next_state;
        ((StgEffectMotionRec *)rec)->shape_u = D_801330A4[rec->state];
        /* Matching form: the 0x97 store comes before the 0x9A update. */
        ((StgEffectMotionRec *)rec)->shape_v = D_801330A5[rec->state];
        ((St1aSpriteFxRec *)rec)->fx_phase = (((St1aSpriteFxRec *)rec)->fx_phase + 8) & 0x3F;
        Actor_move_by_heading((u8 *)rec, rec->vel_x, rec->vel_y, rec->vel_z);
        if (*(s8 *)&rec->f0E == 0 || (rec->f0E = *(s8 *)&rec->f0E - 1, *(s8 *)&rec->f0E == 0)) {
            effect = (StgFx *)Pool_take_small_effect();
            if (effect != NULL) {
                effect->flag = 1;
                effect->kind = 0xF;
                effect->f3 = 4;
                effect->f0C = 0;
                effect->f1C = ((St1aSpriteFxRec *)rec)->fx_x;
                effect->f1E = ((St1aSpriteFxRec *)rec)->fx_y;
                effect->f20 = ((St1aSpriteFxRec *)rec)->fx_z;
                rec->f0E = 2;
            }
        }
        ((St1aSpriteFxRec *)rec)->fx_x = rec->pos.x;
        ((St1aSpriteFxRec *)rec)->fx_y = rec->pos.y;
        ((St1aSpriteFxRec *)rec)->fx_z = rec->pos.z;
    }
    if (Contact_probe_actor((u8 *)rec) != 0 || (rec->f9C & 0x02000000)) {
        rec->f08 = 4;
        ((StgEffectMotionRec *)rec)->shape_u = 0;
        ((StgEffectMotionRec *)rec)->shape_v = 0x40;
    } else if (rec->f00 & 1) {
        Nearobj_append_single((u8 *)&rec->pos, ((St1aSpriteFxRec *)rec)->fx_size + 0x10, 0, 0xA000, rec->f01, (u8 *)rec + 0x9C /* PS1-layout */, rec->f0D | 0x08000000, 0, 0x80);
    }
    rec->f9C = 0;
}

/* The same function as st09's Stg_enemy_shot_fly_kind1 (identical asm: tools/families.py). */
/* Saves position and fixed position, counts down f0B and updates movement,
 * texture fields and periodic effects. Collision selects f08 = 4; the expiry
 * path calls Pool_defer_class60_free. The object identity is unknown.
 * Slot 3 of the enemy shot's state table (by f08) St1a_enemy_shot_handlers. */
void Stg_enemy_shot_fly_kind2(StgRec *rec) {
    StgFx *effect;
    u32 current_state;
    s32 next_state;

    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    rec->f0B = rec->f0B - 1; /* reread, not cached in a local: a local is 11 differing lines, 536 -> 528 B (formlint) */
    if (rec->f0B == 0) {
        Pool_defer_class60_free((u8 *)rec);
    } else {
        current_state = rec->state;
        /* Matching form: the else arm (assigning next_state = current_state + 2 first changes the registers). */
        if (current_state == 6) {
            next_state = 0;
        } else {
            next_state = current_state + 2;
        }
        rec->state = next_state;
        ((StgEffectMotionRec *)rec)->shape_u = D_801330A4[rec->state];
        /* Matching form: the 0x97 store comes before the 0x9A update. */
        ((StgEffectMotionRec *)rec)->shape_v = D_801330A5[rec->state];
        ((St1aSpriteFxRec *)rec)->fx_phase = (((St1aSpriteFxRec *)rec)->fx_phase + 8) & 0x3F;
        Actor_move_by_heading((u8 *)rec, rec->vel_x, rec->vel_y, rec->vel_z);
        if (*(s8 *)&rec->f0E == 0 || (rec->f0E = *(s8 *)&rec->f0E - 1, *(s8 *)&rec->f0E == 0)) {
            effect = (StgFx *)Pool_take_small_effect();
            if (effect != NULL) {
                effect->flag = 1;
                effect->kind = 0xF;
                effect->f3 = 4;
                effect->f0C = 0;
                effect->f1C = ((St1aSpriteFxRec *)rec)->fx_x;
                effect->f1E = ((St1aSpriteFxRec *)rec)->fx_y;
                effect->f20 = ((St1aSpriteFxRec *)rec)->fx_z;
                rec->f0E = 2;
            }
        }
        ((St1aSpriteFxRec *)rec)->fx_x = rec->pos.x;
        ((St1aSpriteFxRec *)rec)->fx_y = rec->pos.y;
        ((St1aSpriteFxRec *)rec)->fx_z = rec->pos.z;
    }
    if (Contact_probe_actor((u8 *)rec) != 0 || (rec->f9C & 0x02000000)) {
        rec->f08 = 4;
        ((StgEffectMotionRec *)rec)->shape_u = 0;
        ((StgEffectMotionRec *)rec)->shape_v = 0x40;
    } else if (rec->f00 & 1) {
        Nearobj_append_single((u8 *)&rec->pos, ((St1aSpriteFxRec *)rec)->fx_size + 0x10, 0, 0xA000, rec->f01, (u8 *)rec + 0x9C /* PS1-layout */, rec->f0D | 0x08000000, 0, 0x80);
    }
    rec->f9C = 0;
}

/* Hands the record `rec` back to the 32-slot actor pool at Pool_class60_records (0x10C bytes a slot): one call of Pool_defer_class60_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later.
 * Slot 4 of the enemy shot's state table (by f08) St1a_enemy_shot_handlers. */
void Stg_enemy_shot_release(StgRec *rec) {
    Pool_defer_class60_free((u8 *)rec);
}

/* Returns 1 when Chase_step_toward_player(record_bytes + 0xCC, record_bytes) is nonzero, else 0. */
s32 Stg_hoverer_chase_step_nonzero(u8 *record_bytes) {
    /* PS1-layout: a sub-record at +0xCC of an unidentified record */
    return Chase_step_toward_player(record_bytes + 0xCC, record_bytes) != 0;
}

/* Returns 1 when Chase_step_toward_player(record_bytes + 0xCC, record_bytes) is 0, else 0. */
s32 Stg_hoverer_chase_step_zero(u8 *record_bytes) {
    /* PS1-layout: a sub-record at +0xCC of an unidentified record */
    return Chase_step_toward_player(record_bytes + 0xCC, record_bytes) == 0;
}

/* Initializes the record: sets mask 0x06 of f00, calls Table_lookup_entry_stage(r, 0), sets f78 to the
 * address of D_801330AC, f74 to 1, f0C and f44 to 0, f56 to rand() & 0xFFF, fB4, fE4, calls
 * Chase_init on the sub-record at offset 0xCC with (1, -0x60), clears fEC and fE8, sets fDC
 * to rand() & 0xFFF, and stores Record_height_probe(r) in fDE. When pos.y is above that height minus
 * 0x82 it sets pos.y to the height minus 0x82 and fE0 to 0x82, else fE0 is pos.y minus the
 * height. Sets the halfword at offset 0xE2 to -0x82 and advances f08. */
/* Initializes animation and motion, clamps the height against ground minus 0x82 and seeds the sub-record.
 * The object kind and motion table are unidentified, so their offset names stay. */
void Stg_hoverer_init(StgRec *rec) {
    s32 ground_height;
    StgSubCC *sub;

    rec->f00 |= 6;
    Table_lookup_entry_stage((u8 *)rec, 0);
    rec->f78 = PS1_A(D_801330AC);
    rec->f74 = 1;
    rec->f0C = 0;
    rec->vel_x = 0;
    rec->f56 = rand() & 0xFFF;
    sub = (StgSubCC *)((u8 *)rec + 0xCC); /* PS1-layout; small Q5 (2026-11-11): one pass plus the f16 store. */
    rec->fB4 = 0x808080;
    rec->fE4 = 0x02000000;
    Chase_init((u8 *)sub, 1, -0x60);
    rec->fEC = 0;
    rec->fE8 = 0;
    rec->fDC = rand() & 0xFFF;
    ground_height = Record_height_probe((u8 *)rec);
    rec->fDE = ground_height;
    if ((s16)ground_height - 0x82 < rec->pos.y) { /* NEEDED: signed return halfword (sll/sra 16); removing (s16): 13 lines, 256 -> 244 B. */
        rec->pos.y = ground_height - 0x82;
        rec->fE0 = 0x82;
    } else {
        rec->fE0 = rec->pos.y - ground_height;
    }
    sub->f16 = -0x82;
    rec->f08++;
}

/*
 * A stage object's per-frame step (st0e; the same code as the copies in the other stages): the phase fDC advances by 0x22 and, with the sine of it, sets f20 (the y
 * word, from fDE + fE0); f44 counts down by 5 to 0; Position_add_rotated_offset moves the object and, while Contact_move_actor reports no hit, the height Record_height_probe returns pulls
 * the sub-record's halfword +0x12 toward it by at most 0xA per frame, and Math_round_fixed_to_s16 rounds the position.
 * The same function as st0e's Stg_hoverer_idle (identical asm: tools/families.py). */
void Stg_hoverer_idle(StgRec *r) {
    StgSubCC *sub = (StgSubCC *)((u8 *)r + 0xCC); /* PS1-layout: the sub-record starts at +0xCC */
    u16 h; /* u16 needed: s32 / u32 differ by 6 lines */
    s16 d; /* s16 needed: s32 differs by 12 lines, 432 -> 420 B */

    if (Stg_hoverer_chase_step_nonzero((u8 *)r) != 0) {
        r->f09 = 1;
        r->vel_y = 0;
        r->f66 = r->f56;
    }
    r->fDC += 0x22;
    r->f20 = ((u32)(r->fDE + r->fE0) << 16) + (u32)(rsin(r->fDC) * 0x190);
    r->f56 = (r->f56 + 0x14) & 0xFFF;
    r->vel_x -= 5;
    if (r->vel_x < 0) {
        r->vel_x = 0;
    }
    Position_add_rotated_offset((s16 *)&((StgMove *)r)->pos, (s32 *)&((StgMove *)r)->fix, r->f66, r->vel_x, 0, 0);
    if (Contact_move_actor((u8 *)r) == 0) {
        h = Record_height_probe((u8 *)r);
        d = h - r->fDE;
        if (d >= 0 ? d >= 0xB : -d >= 0xB) {
            if ((s32)((u32)(s32)d << 16) >= 0) {
                sub->f12 += 0xA;
            } else {
                sub->f12 -= 0xA;
            }
        } else {
            sub->f12 = h;
        }
        r->f20 = ((u32)(sub->f12 + sub->f14) << 16) + (u32)(rsin(sub->f10) * 0x190);
        Math_round_fixed_to_s16(((StgMotionArr *)r)->fix.values, ((StgMotionArr *)r)->pos.values);
    }
}

s32 Map_reflect_collision_heading(u16 *angle, s32 flags);
/* Updates vertical oscillation and speed, turns toward the player and
 * advances position. Ground-height checks adjust the base height; collisions
 * adjust heading through Map_reflect_collision_heading. The object identity is unknown. */
/* The same function in st03 (func_801125F8), st05 (func_8012478C), st0e (func_8010714C), st14 (func_801115E0) is in other files (refused as a frame sibling 2026-11-07). */
/* FAKEMATCH(frame-pad): an unused s32 pad[4] gives the original 0x10 bytes at sp+0x20..0x2F (unused pad locals, refused 2026-11-03; no same-file frame sibling covers the gap, refused 2026-11-07) */
void Stg_hoverer_chase_player(StgRec *rec) {
    StgSubCC *sub = (StgSubCC *)((u8 *)rec + 0xCC); /* PS1-layout: the sub-record starts at +0xCC */
    u16 ground_height; /* the floor height as a halfword: the asm compares and stores its low 16 bits */
    s16 height_delta; /* the height difference narrowed to 16 bits, as the asm tests it */
    s32 hit;
    s32 vertical_step;
    s16 limit;
    PL_WORK *pl = (PL_WORK *)Player_work;
    SVECTOR here; /* written, never read: the original stores the position words' high halves at sp+0x18 */
    s32 pad[4]; /* never read or written: the frame bytes sp+0x20..0x2F */

    if (Stg_hoverer_chase_step_zero((u8 *)rec) != 0) {
        rec->f09 = 0;
    }
    rec->fDC += 0x22;
    rec->f20 = (u32)(rec->fDE + rec->fE0) << 16;
    vertical_step = 5;
    if ((s32)((u32)pl->fix.y - rec->f20) < 0) {
        vertical_step = -5;
    }
    rec->vel_y = rec->vel_y + vertical_step;
    if (rec->vel_y >= 0 ? rec->vel_y > 0xA0 : -rec->vel_y > 0xA0) {
        if (rec->vel_y > 0) {
            rec->vel_y = 0xA0;
        } else {
            rec->vel_y = -0xA0;
        }
    }
    sub->f14 += rec->vel_y >> 4;
    limit = sub->f16;
    if (sub->f14 > limit) {
        sub->f14 = limit;
        rec->vel_y = 0;
    }
    rec->f20 = ((u32)(sub->f12 + sub->f14) << 16);
    rec->f20 += (u32)(rsin(sub->f10) * 0x190);
    rec->f56 = (rec->f56 + 0x14) & 0xFFF;
    here.vx = ((StgMove *)rec)->fix.x >> 16;
    here.vy = ((StgMove *)rec)->fix.y >> 16;
    here.vz = ((StgMove *)rec)->fix.z >> 16;
    rec->f66 = (rec->f66 + Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f66, 0x20)) & 0xFFF;
    rec->vel_x += 5;
    if (rec->vel_x > 0xA0) {
        rec->vel_x = 0xA0;
    }
    Position_add_rotated_offset((s16 *)&((StgMove *)rec)->pos, (s32 *)&((StgMove *)rec)->fix, rec->f66, rec->vel_x, 0, 0);
    hit = Contact_move_actor((u8 *)rec);
    if (hit == 0) {
        ground_height = Record_height_probe((u8 *)rec);
        if ((s16)ground_height != sub->f12) {
            height_delta = ground_height - sub->f12;
            if (height_delta >= 0 ? height_delta >= 0xB : -height_delta >= 0xB) {
                if (height_delta >= 0) {
                    sub->f12 += 0xA;
                } else {
                    sub->f12 -= 0xA;
                }
            } else {
                sub->f12 = ground_height;
            }
            rec->f20 = ((u32)(sub->f12 + sub->f14) << 16);
            rec->f20 += (u32)(rsin(sub->f10) * 0x190);
            Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
        }
    } else {
        Map_reflect_collision_heading((u16 *)&rec->f66, hit);
    }
}

/* Per-frame step of a thrown/flying stage record (r): while f0C is 1 it spins (f54, f56 += 0x190) and advances its fixed-point position along heading
 * f66 at speed 0x200 (Position_add_rotated_offset). The word fE4 counts up by 0x330000; once it passes 0x2FFFFFF an effect record of kind 5 (f2 0x80, f3 0x42) is
 * spawned at r's position, r's mode f08 becomes 2 and Stage_pickup_drop_first is told of r and its position. Contact_move_actor runs on r every frame.
 * The same function as st03's Stg_hoverer_spin_then_release (identical asm: tools/families.py). */
void Stg_hoverer_spin_then_release(StgRec *r) {
    StgFx *fx;
    s32 timer;

    if (r->f0C == 1) {
        r->f56 = r->f56 + 0x190;
        r->rot_x = r->rot_x + 0x190;
        Position_add_rotated_offset((s16 *)&r->pos, (s32 *)((u8 *)r + 0x1C) /* PS1-layout: three fixed-point words */, r->f66, 0x200, 0, 0);
    }
    timer = r->fE4 + 0x330000;
    r->fE4 = timer;
    if (timer > 0x2FFFFFF) {
        fx = (StgFx *)Pool_take_small_effect();
        if (fx != NULL) {
            fx->flag = 5;
            fx->kind = 0x80;
            fx->f3 = 0x42;
            fx->pos = r->pos;
        }
        r->f08 = 2;
        Stage_pickup_drop_first(r, &r->pos);
    }
    Contact_move_actor((u8 *)r);
}

/* When fE8 is nonzero: mask 0x20000000 sets f0C to 1, f09 to 2 and f66 to Math_heading_xz(0, 0,
 * the halfwords at fF0 and fF4); mask 0x02000000 sets f09 to 2; mask 0x08000000 together with a
 * nonzero low 24 bits sets f09 to 2. Then calls the handler St1a_hoverer_mode_handlers[f09] and
 * Nearobj_append_single(&pos, 0x20, 0, 0x8000, f01, the word at offset 0xE8, 0x04080000, 0x800000, 0),
 * and clears that word at 0xE8. */
void Stg_hoverer_step(StgRec *record) {
    u32 hit_flags;
    StgSubCC *sub;

    hit_flags = record->fE8;
    sub = (StgSubCC *)((u8 *)record + 0xCC); /* PS1-layout: the sub-record at +0xCC, viewed as StgSubCC */
    if (hit_flags != 0) {
        if (hit_flags & 0x20000000) {
            record->f0C = 1;
            record->f09 = 2;
            record->f66 = Math_heading_xz(0, 0, *(s16 *)&record->fF0, *(s16 *)&record->fF4); /* PS1-layout */
        }
        if (record->fE8 & 0x02000000) {
            record->f09 = 2;
        }
        hit_flags = record->fE8;
        if ((hit_flags & 0x08000000) && (hit_flags & (~0U >> 8))) {
            record->f09 = 2;
        }
    }
    PS1_FN(StgFn, St1a_hoverer_mode_handlers[record->f09])(record);
    Nearobj_append_single((u8 *)record + 0x14 /* PS1-layout: the address of pos (+0x14) passed to Nearobj_append_single as a byte pointer */, 0x20, 0, 0x8000, record->f01, (u8 *)sub + 0x1C /* PS1-layout: the address of +0x1C of the sub-record at +0xCC (fE8) passed to Nearobj_append_single as a byte pointer */, 0x04080000, 0x800000, 0);
    sub->f1C = 0;
}

/* Hands the record `rec` back to the 32-slot actor pool at Pool_class60_records (0x10C bytes a slot): one call of Pool_defer_class60_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St1a_defer_record_10C_free_0E50(StgRec *rec) {
    Pool_defer_class60_free((u8 *)rec);
}

/* Copies the 8 bytes at 0x14 to 0x2C, f1C to f28 to f34 to f40 and the 8 bytes at 0x54 to 0x5C,
 * calls the handler St1a_hoverer_handlers[f08], copies the 8 bytes at 0x14 to 0xAC, then builds the matrix
 * at 0x8C: diagonal entries 0x1000, scaled by the vector at 0xF8 (all three words set from the
 * halfword at 0xE6) and multiplied by a RotMatrix of the rotation at 0x54. When mask 0x02 of f00
 * is set it calls Shadow_queue_at_ground(the copy at 0xAC, 0x30, 0x200, f56). */
void Stg_hoverer_run(ObjHdr *h) {
    StgRec *record = (StgRec *)h;
    s32 rotation_words[8];
    MATRIX *matrix;
    s32 fixed_x;
    s32 fixed_y;
    s32 fixed_z;
    s32 fixed_w;
    s32 scale;

    ((StgMove *)record)->pos2 = ((StgMove *)record)->pos;
    fixed_x = record->f1C;
    fixed_y = (s32)record->f20;
    fixed_z = (s32)record->f24;
    fixed_w = (s32)record->f28;
    record->f34 = fixed_x;
    ((StgMove *)record)->fix2.y = fixed_y;
    ((StgMove *)record)->fix2.z = fixed_z;
    record->f40 = fixed_w;
    ((StgMove *)record)->rot2 = ((StgMove *)record)->rot;
    PS1_FN(StgFn, St1a_hoverer_handlers[record->f08])(record);
    *(Bytes8 *)((u8 *)record + 0xAC) = *(Bytes8 *)((u8 *)record + 0x14); /* PS1-layout */
    matrix = (MATRIX *)((u8 *)record + 0x8C); /* PS1-layout */
    scale = ((StgRecPosHalves *)record)->fE4_hi; /* PS1-layout */
    record->f8C = 0x1000;
    record->f90 = 0;
    record->f94 = 0x1000;
    record->f98 = 0;
    record->f9C = 0x1000;
    record->fA0 = 0;
    *(s32 *)((u8 *)record + 0xA4) = 0; /* PS1-layout */
    record->fA8 = 0;
    *(s32 *)((u8 *)record + 0x100) = scale; /* PS1-layout */
    *(s32 *)((u8 *)record + 0xFC) = scale; /* PS1-layout */
    record->fF8 = scale;
    ScaleMatrix(matrix, (VECTOR *)((u8 *)record + 0xF8)); /* PS1-layout */
    rotation_words[0] = 0x1000;
    rotation_words[1] = 0;
    rotation_words[2] = 0x1000;
    rotation_words[3] = 0;
    rotation_words[4] = 0x1000;
    rotation_words[5] = 0;
    rotation_words[6] = 0;
    rotation_words[7] = 0;
    RotMatrix((SVECTOR *)((u8 *)record + 0x54), (MATRIX *)rotation_words); /* PS1-layout */
    MulMatrix(matrix, (MATRIX *)rotation_words);
    if (*(u8 *)record & 2) {
        PC_HOOK(key_part, 0);
        Shadow_queue_at_ground((u8 *)record + 0xAC, 0x30, 0x200, record->f56); /* PS1-layout */
    }
}

/* Runs the state handler of a stage record: calls the function that the table St1a_owner_aimed_mover_states holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St1a_dispatch_owner_aimed_mover(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St1a_owner_aimed_mover_states[obj->f08])(obj);
}

/* Sets f08 to 1, clears f09, state, f0B and f0F, sets mask 0x46 of f00, calls
 * MainGate_place_along_owner_matrix(rec), sets fB4 to 0x02202020, calls Table_lookup_entry_stage(rec, NULL), clears the 16
 * words from record offset 0xCC, sets f78 to the address of D_801330D0 and calls
 * St1a_register_motion_segments(rec). */
void MainGate_init_owner_aimed_mover(StgRec *record) {
    s32 i;

    record->f08 = 1;
    record->f09 = 0;
    record->state = 0;
    record->f0B = 0;
    record->f0F = 0;
    record->f00 |= 0x46;
    MainGate_place_along_owner_matrix(record);
    record->fB4 = 0x02202020;
    Table_lookup_entry_stage((u8 *)record, NULL);
    for (i = 15; i >= 0; i--) {
        *(u32 *)((u8 *)record + 0xCC + 4 * i) = 0; /* PS1-layout */
    }
    *(u32 *)&record->f78 = PS1_A(D_801330D0);
    St1a_register_motion_segments(record);
}

/* Sets f0F (an s8) to 0x40 when it is 0x40 or more, else adds 8. When the s8 f0E is nonzero it
 * calls Pool_defer_class60_free(rec) and returns. Otherwise: MainGate_mover_find_blocked_step(rec) nonzero becomes the new
 * f0F; fB4 is 0x02404040 when MainGate_any_cc_slot_tag_length_set(rec) is nonzero, else 0x02202020; then
 * MainGate_place_along_owner_matrix(rec) and St1a_register_motion_segments(rec). */
void MainGate_step_owner_aimed_mover(StgRec *record) {
    s8 speed; /* narrow copy of the speed byte: keeps the original's register copy */
    s32 ret;

    speed = *(s8 *)&record->f0F;
    record->f0F = (speed >= 0x40) ? 0x40 : speed + 8;
    if (*(s8 *)&record->f0E != 0) {
        Pool_defer_class60_free((u8 *)record);
        return;
    }
    ret = MainGate_mover_find_blocked_step(record);
    if (ret != 0) {
        record->f0F = ret;
    }
    if (MainGate_any_cc_slot_tag_length_set(record) != 0) {
        record->fB4 = 0x02404040;
    } else {
        record->fB4 = 0x02202020;
    }
    MainGate_place_along_owner_matrix(record);
    St1a_register_motion_segments(record);
}

/* Gets the record Nearobj_lookup_id(f0C) and copies its matrix at 0x8C and its position. Builds the
 * matrix at 0x8C (diagonal 0x1000, zero translation), applies a RotMatrixYXZ of (0x400, 0,
 * (scratchpad halfword 0x2 & 0xF) << 8), ScaleMatrix by 0x1000 and MulMatrix2 with the copy.
 * Sets f44, f46, f48 from ApplyMatrix of (0, 0, -0x1000) times 15, sets fix from that position
 * << 16 plus f44, f46, f48 << 8, and pos from the halfwords at 0x1E, 0x22, 0x26 (also stored at
 * 0xAC, fAE, fB0). Then copies fix and pos to fix2 and pos2, resets f44, f46, f48 to the vector
 * times 0x2F >> 1, and ScaleMatrix by (0x1400, 0x1400, the s8 f0F << 6). */
void MainGate_place_along_owner_matrix(StgRec *rec) {
    StgMove *m = (StgMove *)rec;
    MATRIX *mat = (MATRIX *)((u8 *)rec + 0x8C); /* PS1-layout */
    u8 *obj;
    MATRIX base;
    VECTOR vec;
    SVECTOR rot;
    StgPos opos;
    s32 hx;
    s32 hy;
    s32 hz;

    obj = Nearobj_lookup_id(rec->f0C);
    base = *(MATRIX *)(obj + 0x8C); /* PS1-layout */
    opos = *(StgPos *)(obj + 0x14); /* PS1-layout */
    STG_SET_HALF_PAIR(mat->m[0][0], mat->m[0][1], 0x1000, 0);
    rec->f90 = 0;
    rec->f94 = 0x1000;
    rec->f98 = 0;
    rec->f9C = 0x1000;
    mat->t[0] = 0;
    mat->t[1] = 0;
    mat->t[2] = 0;
    rot.vx = 0x400;
    rot.vy = 0;
    rot.vz = (*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 0xF) << 8;
    RotMatrixYXZ(&rot, mat);
    vec.vz = 0x1000;
    vec.vy = 0x1000;
    vec.vx = 0x1000;
    ScaleMatrix(mat, &vec);
    MulMatrix2(&base, mat);
    rot.vx = 0;
    rot.vy = 0;
    rot.vz = -0x1000;
    ApplyMatrix(mat, &rot, &vec);
    rec->vel_x = vec.vx * 15;
    rec->vel_y = vec.vy * 15;
    rec->vel_z = vec.vz * 15;
    m->fix.x = ((u32)(s32)opos.x << 16) + ((u32)(s32)rec->vel_x << 8);
    m->fix.y = ((u32)(s32)opos.y << 16) + ((u32)(s32)rec->vel_y << 8);
    m->fix.z = ((u32)(s32)opos.z << 16) + ((u32)(s32)rec->vel_z << 8);
    hx = ((StgRecPosHalves *)rec)->f1C_hi; /* PS1-layout */
    hy = ((StgRecPosHalves *)rec)->f20_hi; /* PS1-layout */
    hz = ((StgRecPosHalves *)rec)->f24_hi; /* PS1-layout */
    m->pos.x = hx;
    *(u16 *)((u8 *)rec + 0xAC) = hx; /* PS1-layout */
    m->pos.y = hy;
    rec->fAE = hy;
    m->pos.z = hz;
    rec->fB0 = hz;
    m->fix2 = m->fix;
    m->pos2 = m->pos;
    /* vec is read again here, not cached in a local: caching vec.vx/vy/vz changes 10 to 16 lines and shrinks the function from 692 to 680-684 bytes */
    rec->vel_x = (u32)(vec.vx * 0x2F) >> 1;
    rec->vel_y = (u32)(vec.vy * 0x2F) >> 1;
    rec->vel_z = (u32)(vec.vz * 0x2F) >> 1; /* vec.vz read again: a cached local changes 16 lines, 692 -> 680 bytes */
    vec.vy = 0x1400;
    vec.vx = 0x1400;
    vec.vz = (u32)(s32)*(s8 *)&rec->f0F << 6; /* a signed byte (lb) of the unsigned field */
    ScaleMatrix(mat, &vec);
}

/* Registers eight-step endpoint pairs along the actor velocity, plus a remainder.
 * Reads signed speed and fixed position, submits each pair to Nearobj_append_pair,
 * then clears its two link words; speed and position are reloaded after calls. */
void St1a_register_motion_segments(StgRec *rec) {
    s32 step[3];
    s16 end[4];
    s16 start[4];
    u8 i; /* NEEDED: asm andi at 2146c/215b0 masks iteration to 8 bits; widening: 88 lines, 760 -> 756 B. */
    u8 distance; /* NEEDED: asm andi at 2148c/214bc/215e8 masks distance to 8 bits; widening: 94 lines, 760 -> 768 B. */

    step[0] = rec->vel_x * 256;
    step[1] = rec->vel_y * 256;
    step[2] = rec->vel_z * 256;
    /* The callee copies eight bytes; only xyz are defined by this handler. */
    PS1_RESIDUE(end[3]);
    PS1_RESIDUE(start[3]);
    /* NEEDED: asm masks iteration/distance to eight bits; reuse the distance
     * after each endpoint. 760/760 B, 0 lines; separate distances change two registers. */
    for (i = 0; i < (s8)rec->f0F / 8; i++) { /* NEEDED: signed speed; removing cast is 48 lines, 772/760 B. */
        distance = (i * 8) | 6;
        end[0] = (s32)((u32)rec->f1C + (u32)step[0] * distance) >> 16;
        end[1] = (s32)((u32)rec->f20 + (u32)step[1] * distance) >> 16;
        end[2] = (s32)((u32)rec->f24 + (u32)step[2] * distance) >> 16;
        distance = (i * 8) | 1;
        start[0] = (s32)((u32)rec->f1C + (u32)step[0] * distance) >> 16;
        start[1] = (s32)((u32)rec->f20 + (u32)step[1] * distance) >> 16;
        start[2] = (s32)((u32)rec->f24 + (u32)step[2] * distance) >> 16;
        Nearobj_append_pair((u8 *)end, 0x48, (u8 *)start, 0x48, 0x200, 0xA000,
            rec->f01, (u8 *)rec + 0xCC + i * 4, 0x09000030, 0, 0x80); /* PS1-layout */
        /* PS1-layout: clear two words at +cc + i*8 after the callee. */
        *(u32 *)((u8 *)rec + 0xCC + i * 8) = 0;
        *(u32 *)((u8 *)rec + 0xD0 + i * 8) = 0; /* PS1-layout: second word of pair */
    }
    if ((rec->f0F & 7) && i < 8) {
        distance = i * 8 + (s8)rec->f0F % 8; /* NEEDED: signed remainder; removing cast is 13 lines, 732/760 B. */
        end[0] = (s32)((u32)rec->f1C + (u32)step[0] * distance) >> 16;
        end[1] = (s32)((u32)rec->f20 + (u32)step[1] * distance) >> 16;
        end[2] = (s32)((u32)rec->f24 + (u32)step[2] * distance) >> 16;
        distance = i * 8;
        start[0] = (s32)((u32)rec->f1C + (u32)step[0] * distance) >> 16;
        start[1] = (s32)((u32)rec->f20 + (u32)step[1] * distance) >> 16;
        start[2] = (s32)((u32)rec->f24 + (u32)step[2] * distance) >> 16;
        Nearobj_append_pair((u8 *)end, 0x48, (u8 *)start, 0x48, 0x200, 0xA000,
            rec->f01, (u8 *)rec + 0xCC + i * 4, 0x09000030, 0, 0x80); /* PS1-layout */
        /* PS1-layout: partial segment uses the same pair at +cc + i*8. */
        *(u32 *)((u8 *)rec + 0xCC + i * 8) = 0;
        *(u32 *)((u8 *)rec + 0xD0 + i * 8) = 0; /* PS1-layout: second word of pair */
    }
}

/* Sweeps the record along its velocity (f44, f46, f48, 8 fractional bits per axis) in f0F one-step segments from its position (f1C, f20, f24, 16.16),
 * asking Map_probe_move_blocked whether the segment is blocked; on the first blocked one it spawns an effect record (kind 1) at the segment's start and returns the
 * number of steps that are free plus one, else 0. The caller (MainGate_step_owner_aimed_mover) clamps the speed byte f0F to that count. */
s32 MainGate_mover_find_blocked_step(StgRec *record) {
    s32 step[3];
    s16 end[4]; /* Map_probe_move_blocked copies 8 bytes from each position: a fourth halfword keeps the copy inside the object */
    u16 start[4];
    StgFx *fx; /* the effect spawned where the sweep is blocked */
    u8 i; /* narrow counter: the asm masks it (andi 0xFF) at the compare and at each use, a wider i changes 34+ lines */

    step[0] = (s32)((u32)(s32)record->vel_x << 8);
    step[1] = (s32)((u32)(s32)record->vel_y << 8);
    step[2] = (s32)((u32)(s32)record->vel_z << 8);
    for (i = 0; i < (s8)record->f0F; i++) {
        /* the position words are reloaded for the end and the start of the segment, as in the asm */
        end[0] = (s32)((u32)record->f1C + (u32)step[0] * (u8)(i + 1)) >> 16; /* the X sum wraps like the PS1's addu: summed in u32 */
        end[1] = (s32)(record->f20 + step[1] * (u8)(i + 1)) >> 16;
        end[2] = (s32)(record->f24 + step[2] * (u8)(i + 1)) >> 16; /* f24 is read again for the start below, as in the asm */
        start[0] = (s32)((u32)record->f1C + (u32)step[0] * i) >> 16;
        start[1] = (s32)(record->f20 + step[1] * i) >> 16;
        start[2] = (s32)(record->f24 + step[2] * i) >> 16;
        if (Map_probe_move_blocked((u8 *)end, (u8 *)start, D_801330D0, 0xFFFF) != 0) {
            fx = (StgFx *)Pool_take_small_effect();
            if (fx != NULL) {
                fx->flag = 1;
                fx->kind = 0x1E;
                fx->f3 = 1;
                fx->f1C = start[0];
                fx->f1E = start[1];
                fx->f20 = start[2];
            }
            return i + 1;
        }
    }
    return 0;
}

/* Returns 1 when, for any index i below f0F / 8 (f0F is an s8), the word at 0xCC + i * 8 has a
 * nonzero byte at PSX_TAG_LEN_SHIFT; else 0. */
s32 MainGate_any_cc_slot_tag_length_set(StgRec *record) {
    s8 n = record->f0F;
    u8 i; /* matching: a byte index (an s32 i changes 13 lines and the size, though the bound is below 0x100); asm: `andi v1,a1,0xff` narrows the counter (a1) that an addiu steps */

    for (i = 0; i < n / 8; i++) {
        if (*(u32 *)((u8 *)record + 0xCC + i * 8) /* PS1-layout */ & ((u32)0xFF << PSX_TAG_LEN_SHIFT)) {
            return 1;
        }
    }
    return 0;
}

/* Runs the state handler of a stage record: calls the function that the table St1a_velocity_trail_states holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St1a_dispatch_velocity_trail(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St1a_velocity_trail_states[obj->f08])(obj);
}

extern u8 D_801330E4[], D_80133108[];
extern s16 D_801330F0[], D_801330F4[], D_801330F8[];
typedef struct {
    u8 pad0[0x88];
    St1aSpinDraw draw;
} St1aScaledDrawRec;
PS1_LAYOUT(St1aScaledDrawRec, 0xB8);
STATIC_ASSERT(STG_OFF(St1aScaledDrawRec, draw) == 0x88, st1ascaled_draw);
/* Initializes motion from the kind and position, clearing saved velocities.
 * Sets up the normal asset or its alternate launch velocity and scale.
 * Randomizes rotation, then builds the matrix for the initial frame.
 * Runs when the scaled-motion state begins. */
/* FAKEMATCH(ps1-split, D12, edited body): PS1_SET_MATRIX_ROT_WORDS writes the rotation pairs and padding (R1, 2026-11-19). Identical if/else arms keep draw and mat separate across the matrix stores (F2, 2026-11-18). */
void Stg_init_scaled_motion(StgRec *record) {
    StgMove *motion = (StgMove *)record;
    VECTOR scale;
    if (record->f03 < 2) {
        St1aSpinDraw *draw;
        MATRIX *mat;
        record->f78 = PS1_A(D_801330E4);
        PS1_SET_HALF_PAIR(record->fBC, record->fBE, 0, 0);
        record->fC0 = 0;
        record->fC4 = 0;
        PS1_SET_HALF_BYTE_BYTE(record->fC8, record->fCA, record->fCB, 0, 0, 0);
        record->f02 = 0x30;
        record->f00 |= 6;
        Table_lookup_entry_stage((u8 *)record, D_80133108);
        record->f02 = 0x32;
        record->f6E = 0;
        record->vel_x = 0;
        record->vel_y = D_801330F0[record->f03];
        record->vel_z = 0;
        record->accel_x = 0;
        record->accel_y = D_801330F8[record->f03];
        record->f50 = 0;
        ((StgChaseShot *)record)->carry_pos.x = motion->pos.x;
        ((StgChaseShot *)record)->carry_pos.y = motion->pos.y;
        ((StgChaseShot *)record)->carry_pos.z = motion->pos.z;
        motion->fix.x = motion->pos.x * 65536;
        motion->fix.y = motion->pos.y * 65536;
        motion->fix.z = motion->pos.z * 65536;
        motion->fix2 = motion->fix;
        motion->pos2 = motion->pos;
        record->fB4 = 0x02808080;
        record->f08++;
        record->f09 = rand() & 15;
        draw = &((St1aScaledDrawRec *)record)->draw;
        if (record->f03 != 0) {
            PS1_SET_MATRIX_ROT_WORDS(draw->transform.matrix, 0x200, 0, 0x200, 0, 0x200);
        } else {
            PS1_SET_MATRIX_ROT_WORDS(draw->transform.matrix, 0x200, 0, 0x200, 0, 0x200);
        }
        mat = &draw->transform.matrix;
        RotMatrixY((u32)record->f09 << 8, mat);
        scale.vx = scale.vy = scale.vz = record->f6E;
        ScaleMatrix(mat, &scale);
        MainGate_queue_scaled_motion_near_object(record);
    } else {
        record->vel_x = (record->vel_x * D_801330F4[0]) >> 8;
        record->vel_y = 0;
        record->vel_z = (record->vel_z * D_801330F4[0]) >> 8;
        record->f78 = PS1_A(D_801330E4);
        record->accel_x = 0;
        record->accel_y = 0;
        record->f50 = 0;
        PS1_SET_HALF_PAIR(record->fBC, record->fBE, 0, 0);
        record->fC0 = 0;
        record->fC4 = 0;
        PS1_SET_HALF_BYTE_BYTE(record->fC8, record->fCA, record->fCB, 0, 0, 0);
        ((StgChaseShot *)record)->carry_pos.x = motion->pos.x;
        ((StgChaseShot *)record)->carry_pos.y = motion->pos.y;
        ((StgChaseShot *)record)->carry_pos.z = motion->pos.z;
        motion->fix.x = motion->pos.x * 65536;
        motion->fix.y = motion->pos.y * 65536;
        motion->fix.z = motion->pos.z * 65536;
        motion->fix2 = motion->fix;
        motion->pos2 = motion->pos;
        record->f08 = 3;
    }
}

extern s16 D_80133100[];
/* Advances kind-dependent vertical motion, saving both position forms.
 * Changes state at the height boundary and may allocate an impact effect.
 * Clamps velocity and scale, follows the player during the opening frames,
 * then rotates and scales the matrix before the common motion update. */
void Stg_step_scaled_motion(StgRec *record) {
    StgFx *effect;
    VECTOR scale;
    u32 follow_limit;
    St1aSpinDraw *draw;
    MATRIX *mat;

    if (record->f03 == 0) {
        if (((StgMove *)record)->pos.y < -2001) { record->state = 8; record->f08++; }
    } else if (((StgMove *)record)->pos.y >= 0) {
        Sound_queue_command_at(0x1F9, &((StgMove *)record)->pos);
        record->state = 8; record->f08++;
        effect = (StgFx *)Pool_take_small_effect();
        if (effect != NULL) {
            effect->flag = 5; effect->kind = 0x1D; effect->f0D = 1; effect->f0E = 1; effect->f3 = 2;
            effect->pos.x = ((StgMove *)record)->pos.x;
            effect->pos.y = ((StgMove *)record)->pos.y;
            effect->pos.z = ((StgMove *)record)->pos.z;
        }
    }
    ((StgMove *)record)->fix2 = ((StgMove *)record)->fix;
    ((StgMove *)record)->pos2 = ((StgMove *)record)->pos;

    record->vel_y = (u16)record->vel_y + (u16)record->accel_y;
    /* Kind 0 keeps the velocity at or above its table bound, the other kinds at or below theirs. Each arm has its own
     * s16 bound widened for the compare, as the target does (lh, then a register copy; m7-halfpair227). */
    if (record->f03 == 0) {
        s16 limit;
        s32 lower;
        s32 upper;
        limit = D_80133100[0];
        lower = record->vel_y;
        upper = limit;
        if (lower < upper) record->vel_y = limit;
    } else {
        /* limit stays s16 here too: as s32 the function differs in 17 lines (14 in the arm above; formlint). */
        s16 limit;
        s32 lower;
        s32 upper;
        limit = D_80133100[record->f03];
        upper = record->vel_y;
        lower = limit;
        if (lower < upper) record->vel_y = limit;
    }
    ((StgMove *)record)->fix.y = (u32)((StgMove *)record)->fix.y + (u32)(record->vel_y * 1024);
    /* The target stores pos.y twice: the low half of the new 16.16 y here, then its integer part with x and z below
     * (lhu at record bytes 30, 38, 34). */
    ((StgMove *)record)->pos.y = ((StgMove *)record)->fix.y;
    draw = &((St1aScaledDrawRec *)record)->draw;
    ((StgChaseShot *)record)->carry_pos.x = ((StgMove *)record)->pos.x = ((StgRecPosHalves *)record)->f1C_hi; /* PS1-layout */
    ((StgChaseShot *)record)->carry_pos.z = ((StgMove *)record)->pos.z = ((StgRecPosHalves *)record)->f24_hi; /* PS1-layout */
    ((StgChaseShot *)record)->carry_pos.y = ((StgMove *)record)->pos.y = ((StgRecPosHalves *)record)->f20_hi; /* PS1-layout */
    record->f6E = (u16)record->f6E + 0x100;
    if (record->f6E < 0) record->f6E = 0;
    if (record->f03 != 0) {
        follow_limit = Game_stage_mode[0] >= 2 ? 0x900u : 0x800u;
        if ((u32)record->f6E <= follow_limit) {
            ((StgMove *)record)->fix.y = (u32)((StgMove *)record)->fix.y + 0x400000;
            ((StgMove *)record)->fix.x = (u32)(s32)Player_work_pos[0] << 16;
            ((StgMove *)record)->fix.z = (u32)(s32)D_800B51C8[0] << 16;
        }
    }
    record->f09++;
    if (record->f6E > 0x1000) record->f6E = 0x1000;
    PS1_SET_MATRIX_ROT_WORDS(draw->transform.matrix, 0x200, 0, 0x200, 0, 0x200);
    mat = &draw->transform.matrix;
    RotMatrixY((u32)record->f09 << 8, mat);
    scale.vx = scale.vy = scale.vz = record->f6E;
    ScaleMatrix(mat, &scale);
    MainGate_queue_scaled_motion_near_object(record);
}

/* PS1-layout: the spinning fade shares the stage header and motion fields.
 * state counts down to release, f09 supplies yaw and f03 selects the depth update. */
typedef struct {
    STG_REC_HEAD_PREFIX
    u8 f0F;
    STG_REC_010_A
    STG_REC_048_GENERIC
    s16 accel_x;
    STG_REC_04E_TO_064
    s16 f64, f66;
    u8 pad68[6];
    s16 f6E;             /* ScaleMatrix's Y scale and the source of the final shade. */
    u8 f70, f71, f72, f73, f74, f75, f76, f77;
    s32 f78;
    s16 f7C;
    u8 pad7E[2];
    s32 f80;
    u8 pad84[4];
    St1aSpinDraw draw;    /* RotMatrixY and ScaleMatrix both take its matrix. */
} St1aFadeRecord;
PS1_LAYOUT(St1aFadeRecord, 0xB8);
STATIC_ASSERT(STG_OFF(St1aFadeRecord, f6E) == 0x6E, st1afade_size);
STATIC_ASSERT(STG_OFF(St1aFadeRecord, draw) == 0x88, st1afade_draw);

/* Releases the effect when its countdown expires, then rotates its matrix.
 * Shrinks and clamps the signed size, updates depth for mode zero, and scales.
 * Packs the size reloaded after the matrix calls into the draw color. */
/* FAKEMATCH(ps1-split, carry-temp, edited body): PS1_SET_MATRIX_ROT_WORDS writes the rotation pairs and padding (R1, 2026-11-19). nextYaw spans the size store (refused 2026-11-02). */
void St1a_step_spinning_fade(StgRec *rec) {
    St1aSpinDraw *draw;
    VECTOR scale;
    u32 shade;
    s16 nextSize;  /* Widening to s32 changes one linked line at the same 300-byte size. */
    u32 nextYaw;

    if (--rec->state == 0) {
        Pool_defer_class60_free((u8 *)rec);
        nextYaw = rec->f09 + 1;
        nextSize = rec->f6E - 0x200;
        rec->f6E = nextSize;
        rec->f09 = nextYaw;
        draw = &((St1aFadeRecord *)rec)->draw;
    } else {
        nextYaw = rec->f09 + 1;
        nextSize = rec->f6E - 0x200;
        rec->f6E = nextSize;
        rec->f09 = nextYaw;
        draw = &((St1aFadeRecord *)rec)->draw;
    }
    if (rec->f6E > 0x1000) rec->f6E = 0x1000;
    if (rec->f6E < 0) {
        rec->f6E = 0;
        PS1_SET_MATRIX_ROT_WORDS(((St1aFadeRecord *)rec)->draw.transform.matrix, 0x200, 0, 0x200, 0, 0x200);
    } else {
        PS1_SET_MATRIX_ROT_WORDS(((St1aFadeRecord *)rec)->draw.transform.matrix, 0x200, 0, 0x200, 0, 0x200);
    }
    RotMatrixY(rec->f09 * 256, &draw->transform.matrix);
    scale.vx = scale.vz = 0x1000;
    scale.vy = rec->f6E;
    if (rec->f03 == 0) draw->depth -= 0x80;
    ScaleMatrix(&draw->transform.matrix, &scale);
    shade = (rec->f6E * 0x80) >> 12;
    ((St1aFadeRecord *)rec)->draw.color = 0x02000000u | shade | (shade << 8) | (shade << 16);
}

/* Calls Nearobj_append_single(&pos, 0x40, 0, 0xA000, f01, the address 0xC4 in the record, 0x04000040, 0,
 * 0x80) and clears fC4. */
void MainGate_queue_scaled_motion_near_object(StgRec *record) {
    Nearobj_append_single((u8 *)&record->pos, 0x40, 0, 0xA000, record->f01, (u8 *)record + 0xC4 /* PS1-layout */, 0x04000040, 0, 0x80);
    record->fC4 = 0;
}

/* Takes a free effect record (Pool_take_small_effect) and, when there is one, makes it a kind-5 effect (f2 = 0x80, f3 = 2) at the
 * record's position (f38). Like Stg_fx_spawn_kind5_at_pos, which sets f3 = 0x42. No call or table entry in st1a refers to it. */
void St1a_fx_spawn_kind5_f3_2_at_pos(StgRec *record) {
    StgFx *fx;

    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        fx->flag = 5;
        fx->kind = 0x80;
        fx->f3 = 2;
        fx->pos.x = record->pos.x;
        fx->pos.y = record->pos.y;
        fx->pos.z = record->pos.z;
    }
}

/* When Map_probe_floor(&pos, 0, 0, 0xFFFF) is below -0x11 it calls Pool_defer_class60_free(rec) and returns.
 * Otherwise it copies fix and pos to fix2 and pos2, adds (f44, f46, f48) << 12 to fix, sets pos
 * from the halfwords at 0x1E, 0x22, 0x26 (also stored at 0xAC, fAE, fB0), and spawns a
 * Pool_take_small_effect effect (when non-NULL: kind 5, f2 0x1D, f0D 0, f0E 0 when f03 is 2 else 1, f3 2,
 * f38 = pos). */
void MainGate_step_velocity_trail_until_probe(StgRec *rec) {
    StgMove *m = (StgMove *)rec;
    StgFx *fx;
    u32 z;
    u32 x;
    u32 y;

    if (Map_probe_floor((u8 *)&m->pos, 0, 0, 0xFFFF) < -0x11) {
        Pool_defer_class60_free((u8 *)rec);
        return;
    }
    m->fix2 = m->fix;
    m->pos2 = m->pos;
    m->fix.x = m->fix.x + (s32)((u32)rec->vel_x << 0xC);
    m->fix.y = m->fix.y + (s32)((u32)rec->vel_y << 0xC);
    m->fix.z = m->fix.z + (s32)((u32)rec->vel_z << 0xC);
    x = ((StgRecPosHalves *)rec)->f1C_hi; /* PS1-layout */
    y = ((StgRecPosHalves *)rec)->f20_hi; /* PS1-layout */
    z = ((StgRecPosHalves *)rec)->f24_hi; /* PS1-layout */
    m->pos.x = x;
    *(s16 *)((u8 *)rec + 0xAC) = x; /* PS1-layout */
    m->pos.y = y;
    rec->fAE = y;
    m->pos.z = z;
    rec->fB0 = z;
    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        fx->flag = 5;
        fx->kind = 0x1D;
        fx->f0D = 0;
        if (rec->f03 == 2) {
            fx->f0E = 0;
        } else {
            fx->f0E = 1;
        }
        fx->f3 = 2;
        fx->pos.x = m->pos.x;
        fx->pos.y = m->pos.y;
        fx->pos.z = m->pos.z;
    }
}

/* Calls St1a_carried_shot_effect_states[f08](rec). */
void St1a_dispatch_carried_shot_effect(ObjHdr *h) {
    StgRec *record = (StgRec *)h;
    PS1_FN(StgFn, St1a_carried_shot_effect_states[record->f08])(record);
}

/* The 8-byte record Fog_get_far_color_and_near (src/main/fog_chase.c) fills: four halfwords, the same type as its definition. */
typedef struct {
    s16 w0;
    s16 w2;
    s16 w4;
    u16 w6;
} CopyRec;
void Fog_get_far_color_and_near(CopyRec *out);

/* The carried shot owns its fog endpoint and a saved copy of its direction. */
typedef struct {
    STG_REC_HEAD_PREFIX
    u8 f0F;
    STG_REC_010_B
    CopyRec fog;
    u32 f34;
    StgPos f38;
    u32 f40;
    StgPos direction;
    STG_REC_04C
    STG_REC_0C4_GENERIC
    StgPos saved_direction;
    s32 carrier;
} St1aCarriedShot;
PS1_LAYOUT(St1aCarriedShot, 0xD8);
STATIC_ASSERT(STG_OFF(St1aCarriedShot, fog) == 0x2C, st1a_carried_shot_fog);
STATIC_ASSERT(STG_OFF(St1aCarriedShot, direction) == 0x44, st1a_carried_shot_direction);
STATIC_ASSERT(STG_OFF(St1aCarriedShot, saved_direction) == 0xCC, st1a_carried_shot_saved_direction);

extern u8 D_8013311C[];
void MainGate_set_matrix_from_velocity(StgRec *record);

/* Kind 0xFC saves the far color and near distance before selecting state 0xA.
 * The normal path saves the carried shot's direction, copies the carrier's
 * attachment point, initializes fixed coordinates, then steps the shot and plays 0x1F4. */
/* FAKEMATCH(frame-pad, edited body): the unused words reserve sp+0x10..0x37 in the 0x40-byte frame. No same-file sibling with this unused slot was verified (refused 2026-11-07). */
void St1a_init_carrier_attachment(StgRec *rec) {
    StgMove *motion;
    St1aCarriedShot *shot = (St1aCarriedShot *)rec;
    u32 entry_kind;
    s32 frame_words[10];

    entry_kind = rec->f03;
    if (entry_kind == 0xFF) {
        rec->f08 = 7;
        rec->f0B = 0x80;
        rec->fB4 = 0x02808080;
        rec->f00 |= 0x26;
    } else if (entry_kind == 0xFE) {
        rec->f08 = 8;
        rec->state = 0;
        rec->f0B = 0x10;
    } else if (entry_kind == 0xFD) {
        rec->f08 = 9;
    } else if (entry_kind == 0xFC) {
        Fog_get_far_color_and_near(&shot->fog);
        rec->f08 = 0xA;
    } else {
        motion = (StgMove *)rec;
        STG_SET_HALF_PAIR(rec->fBC, rec->fBE, 0, 0);
        rec->fC0 = 0;
        rec->fC4 = 0;
        STG_SET_HALF_BYTE_BYTE(rec->fC8, rec->fCA, rec->fCB, 0, 0, 0);
        rec->f78 = PS1_A(D_8013311C);
        rec->f00 |= 6;
        shot->saved_direction = shot->direction;
        Table_lookup_entry_stage((u8 *)rec, &rec->f03);
        /* Copy the carrier attachment point into the actor position. */
        motion->pos = PS1_P(St1aCarrier, shot->carrier)->attachment;
        STG_SET_BYTE_PAIR_HALF(rec->anim_id, rec->prev_anim_id, motion->pos.x); /* caching x changes 17 lines, 480 -> 476 B */
        rec->fAE = motion->pos.y; /* caching y changes 18 lines, 480 -> 472 B */
        rec->fB0 = motion->pos.z; /* caching z changes 24 lines, 480 -> 476 B */
        motion->fix.x = motion->pos.x * 65536;
        motion->fix.y = motion->pos.y * 65536;
        motion->fix.z = motion->pos.z * 65536;
        motion->fix2 = motion->fix;
        motion->pos2 = motion->pos;
        rec->fB4 = 0x02808080;
        rec->fB2 = 0;
        rec->f08++;
        rec->f0B++;
        MainGate_set_matrix_from_velocity(rec);
        Sound_queue_command_at(0x1F4, &motion->pos);
    }
}

extern u16 St1a_carried_shot_initial_speed;
/* The dlabel is 4 bytes (two halfwords); element 0 is read. Declared as one s16, cc1 moves its read above the f48 store
 * (6 differing lines). */
extern s16 St1a_shot_speed_step[2];

/* The step of an object that rides on the record at fD4: saves the motion block (fix2 = fix, pos2 = pos), counts `state` (fB2 grows by 0x10
 * while it is below 0x1E) and f0B up, takes its position from the carrier's point at +0x1F8 (also to fAC..fB0 and, as 16.16, to fix).
 * When f0C is set it lets go: sound 0x1F5, f08 = 5, and a launch along the unit vector towards the player's point at +0x3A8 (kept at
 * 0x44 and copied to 0xCC): velocity f44..f48 = unit * St1a_carried_shot_initial_speed >> 4, f4C..f50 = unit * St1a_shot_speed_step >> 4. Then MainGate_set_matrix_from_velocity. */
void St1a_step_carried_shot(StgRec *record) {
    StgMove *m = (StgMove *)record;
    PL_WORK *pl = (PL_WORK *)Player_work;
    StgPos *target;
    VECTOR dir;
    SVECTOR unit;
    s32 speed; /* one variable for both speeds: a second variable for St1a_shot_speed_step changes 36 lines */

    m->fix2 = m->fix;
    m->pos2 = m->pos;
    if (++record->state < 0x1E) {
        record->fB2 += 0x10;
    }
    record->f0B++;
    m->pos = PS1_P(St1aCarrier, record->fD4)->attachment;
    *(s16 *)((u8 *)record + 0xAC) = m->pos.x; /* PS1-layout */
    record->fAE = m->pos.y;
    record->fB0 = m->pos.z;
    m->fix.x = (u32)m->pos.x << 16;
    m->fix.y = (u32)m->pos.y << 16;
    m->fix.z = (u32)m->pos.z << 16;
    if (record->f0C != 0) {
        Sound_queue_command_at(0x1F5, &m->pos);
        record->f0C = 0;
        record->state = 0;
        record->f08 = 5;
        target = (StgPos *)((u8 *)pl + 0x3A8); /* PS1-layout */
        dir.vx = target->x - m->pos.x;
        dir.vy = target->y - m->pos.y;
        dir.vz = target->z - m->pos.z;
        VectorNormalS(&dir, (SVECTOR *)((u8 *)record + 0x44)); /* PS1-layout */
        ((St1aCarriedShot *)record)->saved_direction = ((St1aCarriedShot *)record)->direction;
        unit = *(SVECTOR *)((u8 *)record + 0xCC); /* PS1-layout */
        record->f6E = St1a_carried_shot_initial_speed;
        speed = (s16)St1a_carried_shot_initial_speed; /* kept as written: cast `(s16)` removed changes 19 lines (608 -> 604 B) */
        record->vel_x = (unit.vx * speed) >> 4; /* kept as written: reread `unit.vx` x2 cached in a local changes 3 lines (608 -> 604 B) */
        record->vel_y = (unit.vy * speed) >> 4; /* kept as written: reread `unit.vy` x2 cached in a local: 18 differing lines */
        record->vel_z = (unit.vz * speed) >> 4; /* kept as written: reread `unit.vz` x2 cached in a local: 23 differing lines */
        speed = St1a_shot_speed_step[0];
        record->accel_x = (unit.vx * speed) >> 4;
        record->accel_y = (unit.vy * speed) >> 4;
        record->f50 = (unit.vz * speed) >> 4;
    }
    MainGate_set_matrix_from_velocity(record);
}

/* f08 += 1: steps the record's state byte at +0x08 on. The Stg_advance_record_state family: eleven
 * copies of this body in st00, st02, st05, st06, st16 and st1a (tools/families.py --extent). */
void Stg_advance_record_state(StgRec *h) {
    h->f08++;
}

/* f08 += 1: steps the record's state byte at +0x08 on. The Stg_advance_record_state family (its b copy in st1a by the suffix rule): eleven
 * copies of this body in st00, st02, st05, st06, st16 and st1a (tools/families.py --extent). */
void Stg_advance_record_state_b(StgRec *h) {
    h->f08++;
}

/* f08 += 1: steps the record's state byte at +0x08 on. The Stg_advance_record_state family (its c copy in st1a by the suffix rule): eleven
 * copies of this body in st00, st02, st05, st06, st16 and st1a (tools/families.py --extent). */
void Stg_advance_record_state_c(StgRec *h) {
    h->f08++;
}
extern s16 St1a_homing_speed_limit;
void MainGate_queue_homing_trail_near_object(StgRec *record);

/* The homing shot's view of its stage record (form 2): the motion block (the 16.16 position at 0x1C, saved each tick with the
 * position to 0x2C/0x34), the position mirrored to 0xAC (the trail record it spawns gets the shot's position there too, as its
 * origin) and the flight direction at 0xCC that Math_steer_direction turns. Built from StgRec's regions: the kind's own
 * fields replace STG_REC_010_A (0x10..0x47) and STG_REC_090_GENERIC (0x90..0xC3), and the direction follows 0xC4..0xCB
 * (PS1-layout). */
typedef struct {
    STG_REC_HEAD_PREFIX
    u8 f0F;
    s32 f10;        /* 0x10 */
    StgPos pos;     /* 0x14 */
    StgPos32 fix;   /* 0x1C */
    StgPos pos2;    /* 0x2C */
    StgPos32 fix2;  /* 0x34 */
    s16 f44;        /* 0x44 */
    s16 f46;        /* 0x46 */
    STG_REC_048_GENERIC
    s16 f4C;        /* 0x4C */
    STG_REC_04E_TO_090
    s32 f90;        /* 0x90 */
    s32 f94;        /* 0x94 */
    u32 f98;        /* 0x98 */
    u32 f9C;        /* 0x9C */
    u32 fA0;        /* 0xA0 */
    u8 fA4;         /* 0xA4 */
    u8 fA5;         /* 0xA5 */
    s8 fA6;         /* 0xA6 */
    s8 fA7;         /* 0xA7 */
    u32 fA8;        /* 0xA8 */
    StgPos origin;  /* 0xAC */
    s32 fB4;        /* 0xB4 */
    u32 fB8;        /* 0xB8 */
    s16 fBC;        /* 0xBC */
    s16 fBE;        /* 0xBE */
    s32 fC0;        /* 0xC0 */
    STG_REC_0C4_GENERIC
    SVECTOR dir;    /* 0xCC */
} St1aHomingRec;
PS1_LAYOUT(St1aHomingRec, 0xD4);
STATIC_ASSERT(STG_OFF(St1aHomingRec, fix) == 0x1C, st1a_homing_fix_off);
STATIC_ASSERT(STG_OFF(St1aHomingRec, fix2) == 0x34, st1a_homing_fix2_off);
STATIC_ASSERT(STG_OFF(St1aHomingRec, origin) == 0xAC, st1a_homing_origin_off);
STATIC_ASSERT(STG_OFF(St1aHomingRec, dir) == 0xCC, st1a_homing_dir_off);

/* Handles a hit and saves motion history,
 * periodically spawning a trail record. It steers toward the linked target
 * during the first ten ticks, integrates fixed-point motion until tick 60,
 * then advances the actor state and calls the two trailing update helpers.
 * The steering arm moves the shot itself, so it skips the tick-60 test (cc1 merges the two moves). */
/* FAKEMATCH(ps1-split, edited body): the pad halfwords of normal and turned are never set (the original keeps their stack residue), PS1_RESIDUE on both (R2, user 2026-11-19). */
void Stg_homing_trail_step(StgRec *shot) {
    SVECTOR turned;
    SVECTOR normal;
    VECTOR delta;
    StgRec *trail;
    u32 age;
    s32 hit;
    s32 speed;

    hit = Contact_probe_and_damage((u8 *)shot, 0);
    if (hit != 0 && (hit != 0x7FFF || (shot->fC4 & 0xFF000000) != 0)) {
        shot->f09 = 0;
        shot->state = 0;
        shot->f0B = 0;
        shot->f08++;
    }
    ((St1aHomingRec *)shot)->fix2 = ((St1aHomingRec *)shot)->fix;
    ((St1aHomingRec *)shot)->pos2 = shot->pos;
    if ((shot->state & 7) == 0) {
        trail = (StgRec *)Pool_take_class60_actor();
        if (trail != NULL) {
            trail->f00 = 1;
            trail->f02 = 0x33;
            trail->f03 = 0xFE;
            ((St1aHomingRec *)trail)->origin = shot->pos;
        }
    }
    shot->state++;
    age = shot->state;
    if (age < 10) {
        /* NEEDED: the target re-reads fB8 per axis (a local changes 24 lines, 832 -> 812 B) */
        delta.vx = PS1_P(StgPos, shot->fB8)->x - shot->pos.x;
        delta.vy = PS1_P(StgPos, shot->fB8)->y - shot->pos.y;
        delta.vz = PS1_P(StgPos, shot->fB8)->z - shot->pos.z;
        /* NEEDED: delta.vx and delta.vy are re-read after the range test (locals: 14 and 24 lines, 832 -> 820 B) */
        if ((u32)(delta.vx + 0x687E) > 0xD0FC || (u32)(delta.vy + 0x687E) > 0xD0FC || (u32)(delta.vz + 0x687E) > 0xD0FC) {
            delta.vx >>= 2;
            delta.vy >>= 2;
            delta.vz >>= 2;
        }
        PS1_RESIDUE(normal.pad); /* VectorNormalS sets three halfwords; Math_steer_direction copies all four */
        PS1_RESIDUE(turned.pad);
        VectorNormalS(&delta, &normal);
        Math_steer_direction(&turned, &normal, &((St1aHomingRec *)shot)->dir, 0x165, 0x0FF069DA);
        ((St1aHomingRec *)shot)->dir = turned;
        speed = shot->f6E; /* NEEDED: f6E is re-read for the clamp (caching it changes 7 lines, 832 -> 828 B) */
        shot->vel_x = (turned.vx * speed) >> 4;
        shot->vel_y = (turned.vy * speed) >> 4;
        shot->vel_z = (turned.vz * speed) >> 4;
        speed = shot->f6E + St1a_shot_speed_step[0];
        if (speed >= St1a_homing_speed_limit) {
            shot->f6E = St1a_homing_speed_limit;
        } else {
            shot->f6E = speed;
        }
        shot->f1C = (u32)shot->f1C + (u32)(s32)shot->vel_x * 256u;
        shot->f20 = (u32)shot->f20 + (u32)(s32)shot->vel_y * 256u; /* NEEDED: f44/f46/f48 re-read (a local: 13 lines, 840 B) */
        shot->f24 = (u32)shot->f24 + (u32)(s32)shot->vel_z * 256u;
        shot->pos.x = (u32)shot->f1C >> 16;
        ((St1aHomingRec *)shot)->origin.x = shot->pos.x;
        shot->pos.y = (u32)shot->f20 >> 16;
        ((St1aHomingRec *)shot)->origin.y = shot->pos.y;
        shot->pos.z = (u32)shot->f24 >> 16;
        ((St1aHomingRec *)shot)->origin.z = shot->pos.z;
    } else if (age < 60) {
        shot->f1C = (u32)shot->f1C + (u32)(s32)shot->vel_x * 256u;
        shot->f20 = (u32)shot->f20 + (u32)(s32)shot->vel_y * 256u;
        shot->f24 = (u32)shot->f24 + (u32)(s32)shot->vel_z * 256u;
        shot->pos.x = (u32)shot->f1C >> 16;
        ((St1aHomingRec *)shot)->origin.x = shot->pos.x;
        shot->pos.y = (u32)shot->f20 >> 16;
        ((St1aHomingRec *)shot)->origin.y = shot->pos.y;
        shot->pos.z = (u32)shot->f24 >> 16;
        ((St1aHomingRec *)shot)->origin.z = shot->pos.z;
    } else {
        shot->f09 = 0;
        shot->state = 0;
        shot->f0B = 0;
        shot->f08++;
    }
    shot->f0B++;
    MainGate_set_matrix_from_velocity(shot);
    MainGate_queue_homing_trail_near_object(shot);
}

extern s16 D_80133160[5];


/* Class-40 kind 0x32 effects use 0x10C-byte pool slots. */
typedef struct {
    STG_REC_HEAD_PREFIX u8 f0F; STG_REC_010_B STG_REC_02C_GENERIC
    StgPos f38; u32 f40; SVECTOR dir;
} StgHeadingEffect;
PS1_LAYOUT(StgHeadingEffect, 0x4C);
STATIC_ASSERT(STG_OFF(StgHeadingEffect, dir) == 0x44, heading_direction);

/* Starts a 16-tick fade and emits three or five effects aimed toward the player
 * at height -30 or above. Later calls count down to release. The countdown
 * supplies the packed color channels. The stage object kind is unknown. */
/* FAKEMATCH(frame-pad, edited body): the unused words reserve sp+0x18..0x27 in the 0x48-byte frame. No same-file sibling with this unused slot was verified (refused 2026-11-07). */
void St1a_spawn_heading_effects_and_fade(StgRec *rec) {
    s32 heading;
    s32 effect_count;
    s32 effect_index;
    StgHeadingEffect *effect;
    s32 frame_words[4];

    if (rec->f09 == 0) {
        rec->state = 0x10;
        rec->f09++;
        if (rec->pos.y >= -30) {
            Sound_queue_command_at(0x1F6, &rec->pos);
            effect_count = 3;
            heading = ratan2(*Player_work_pos - rec->pos.x, *D_800B51C8 - rec->pos.z);
            if (Game_stage_mode[0] >= 2) effect_count = 5;
            for (effect_index = 0; effect_index < effect_count; effect_index++) {
                effect = (StgHeadingEffect *)Pool_take_class60_actor();
                if (effect != NULL) {
                    effect->f00 = 1;
                    effect->f02 = 0x32;
                    effect->f03 = 3;
                    effect->dir.vx = rsin(heading + D_80133160[effect_index]);
                    effect->dir.vy = 0;
                    effect->dir.vz = rcos(heading + D_80133160[effect_index]);
                    effect->pos = rec->pos;
                }
            }
        }
    } else {
        rec->state--;
        if (rec->state == 0) Pool_defer_class60_free((u8 *)rec);
    }
    rec->fB4 = 0x02000000 | (rec->state << 3) | (rec->state << 11) | (rec->state << 19);
}

/* Calls Nearobj_append_single(&pos, fB2 / 2, 0, 0xA000, f01, the address 0xC4 in the record, flags, 0,
 * 0x80) with flags 0x040A0060 when Game_stage_mode is 2 or more, else 0x040A0040, then clears fC4. */
void MainGate_queue_homing_trail_near_object(StgRec *record) {
    /* One call per arm (a shared flags local is the other spelling). */
    if (Game_stage_mode[0] >= 2) {
        Nearobj_append_single((u8 *)&record->pos, record->fB2 / 2, 0, 0xA000, record->f01, (u8 *)record + 0xC4 /* PS1-layout */, 0x040A0060, 0, 0x80);
    } else {
        Nearobj_append_single((u8 *)&record->pos, record->fB2 / 2, 0, 0xA000, record->f01, (u8 *)record + 0xC4 /* PS1-layout */, 0x040A0040, 0, 0x80);
    }
    record->fC4 = 0;
}

/* The second copy of St1a_fx_spawn_kind5_f3_2_at_pos (suffix rule), the same code: a kind-5 effect (f2 = 0x80, f3 = 2) at the
 * record's position. No call or table entry in st1a refers to it either. */
void St1a_fx_spawn_kind5_f3_2_at_pos_b(StgRec *record) {
    StgFx *fx;

    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        fx->flag = 5;
        fx->kind = 0x80;
        fx->f3 = 2;
        fx->pos.x = record->pos.x;
        fx->pos.y = record->pos.y;
        fx->pos.z = record->pos.z;
    }
}

/* Builds the matrix at 0x8C with RotMatrixYXZ of (f0B << 7, ratan2(f44, f48) + 0x800, 0), then
 * ScaleMatrix by fB2 on all three axes. */
void MainGate_set_matrix_from_velocity(StgRec *record) {
    SVECTOR sv;
    VECTOR v;
    MATRIX *m;
    s32 scale;
    s32 x;
    s32 z;

    m = (MATRIX *)((u8 *)record + 0x8C); /* PS1-layout */
    x = record->vel_x; /* both operands loaded into locals first: schedules the loads ahead of the f0B load */
    z = record->vel_z;
    sv.vx = (u32)record->f0B << 7;
    sv.vy = ratan2(x, z) + 0x800;
    sv.vz = 0;
    RotMatrixYXZ(&sv, m);
    scale = record->fB2; /* one load shared by the three components, as a local */
    v.vz = scale;
    v.vy = scale;
    v.vx = scale;
    ScaleMatrix(m, &v);
}

/* Subtracts 0x20 from the byte f0B. When the result is 0 it calls Pool_defer_class60_free(rec) and
 * returns; otherwise sets fB4 to 0x02000000 with the value in each of the three low bytes. */
void St1a_step_flash_fade_out(StgRec *rec) {
    s32 t;
    u32 v;

    v = rec->f0B - 0x20;
    t = v & 0xFF; /* kept as written (formlint: mask `& 0xFF` removed gives 2 differing lines) */
    rec->f0B = v;
    if (t <= 0) {
        Pool_defer_class60_free((u8 *)rec);
        return;
    }
    rec->fB4 = 0x02000000 | ((u32)t << 16) | ((u32)t << 8) | t;
}

/* Adds 8 to the bytes f0B and state; when f0B is 0xF0 or more it calls Pool_defer_class60_free(rec). */
void St1a_step_kind_FE_count_up(StgRec *rec) {
    rec->f0B = rec->f0B + 8;
    rec->state = rec->state + 8;
    if (rec->f0B >= 0xF0) {
        Pool_defer_class60_free((u8 *)rec);
    }
}

/* The record Stg_colour_fade_step steps: a step counter and its end (0x0A, 0x0B), a start colour at 0x14 and an end colour at 0x2C, four halfwords each (PS1-layout: offsets in the comments). */
typedef struct {
    u8 pad00[0x0A];
    u8 step;         /* 0x0A */
    u8 steps;        /* 0x0B */
    u8 pad0C[0x08];
    StgPos from;     /* 0x14 */
    u8 pad1C[0x10];
    StgPos to;       /* 0x2C */
} StgFade;
PS1_LAYOUT(StgFade, 0x34);

void Fog_set_far_color_and_near(s32 r, s32 g, s32 b, s32 near);

#ifdef NON_MATCHING
/* Blends the colour at 0x14 towards the one at 0x2C over f0B steps and hands it to Fog_set_far_color_and_near; frees the record after the last step. */
void Stg_colour_fade_step(StgRec *rec) {
    StgFade *fade = (StgFade *)rec; /* PS1-layout: the fade view of the record */
    s32 step = fade->step;
    s32 left;

    if (fade->steps != 0) {
        left = fade->steps - step;
        Fog_set_far_color_and_near((fade->to.x * left + fade->from.x * step) / fade->steps,
                       (fade->to.y * left + fade->from.y * step) / fade->steps,
                       (fade->to.z * left + fade->from.z * step) / fade->steps,
                       (fade->to.w * left + fade->from.w * step) / fade->steps);
        fade->step++;
        if (fade->steps < fade->step) {
            Pool_defer_class60_free((u8 *)fade);
        }
    } else {
        Pool_defer_class60_free((u8 *)fade);
    }
}
#else
extern int free_result(u8 *) __asm__("Pool_defer_class60_free");
/* PS1EXACT(M11/P5): Declare the void pool release as returning int and discard the result. */
void Stg_colour_fade_step(StgRec *rec) {
    StgFade *fade = (StgFade *)rec; /* PS1-layout: the fade view of the record */
    s32 step = fade->step;
    s32 left;

    if (fade->steps != 0) {
        left = fade->steps - step;
        Fog_set_far_color_and_near((fade->to.x * left + fade->from.x * step) / fade->steps,
                       (fade->to.y * left + fade->from.y * step) / fade->steps,
                       (fade->to.z * left + fade->from.z * step) / fade->steps,
                       (fade->to.w * left + fade->from.w * step) / fade->steps);
        fade->step++;
        if (fade->steps < fade->step) {
            free_result((u8 *)fade);
        }
    } else {
        free_result((u8 *)fade);
    }
}
#endif

#ifdef NON_MATCHING
/* Identical to Stg_colour_fade_step (family of two). Blends the colour at 0x14 towards the one at 0x2C over f0B steps and hands it to Fog_set_far_color_and_near; frees the record after the last step. */
void Stg_colour_fade_step_alt(StgRec *rec) {
    StgFade *fade = (StgFade *)rec; /* PS1-layout: the fade view of the record */
    s32 step = fade->step;
    s32 left;

    if (fade->steps != 0) {
        left = fade->steps - step;
        Fog_set_far_color_and_near((fade->to.x * left + fade->from.x * step) / fade->steps,
                       (fade->to.y * left + fade->from.y * step) / fade->steps,
                       (fade->to.z * left + fade->from.z * step) / fade->steps,
                       (fade->to.w * left + fade->from.w * step) / fade->steps);
        fade->step++;
        if (fade->steps < fade->step) {
            Pool_defer_class60_free((u8 *)fade);
        }
    } else {
        Pool_defer_class60_free((u8 *)fade);
    }
}
#else
/* PS1EXACT(M11/P5): Declare the void pool release as returning int and discard the result. */
void Stg_colour_fade_step_alt(StgRec *rec) {
    StgFade *fade = (StgFade *)rec; /* PS1-layout: the fade view of the record */
    s32 step = fade->step;
    s32 left;

    if (fade->steps != 0) {
        left = fade->steps - step;
        Fog_set_far_color_and_near((fade->to.x * left + fade->from.x * step) / fade->steps,
                       (fade->to.y * left + fade->from.y * step) / fade->steps,
                       (fade->to.z * left + fade->from.z * step) / fade->steps,
                       (fade->to.w * left + fade->from.w * step) / fade->steps);
        fade->step++;
        if (fade->steps < fade->step) {
            free_result((u8 *)fade);
        }
    } else {
        free_result((u8 *)fade);
    }
}
#endif

extern u32 St1a_owner_driven_part_states[];

/* Calls St1a_owner_driven_part_states[f08](rec), then clears fD0. */
void Stg_child_actor_run(ObjHdr *h) {
    StgRec *record = (StgRec *)h;

    PS1_FN(StgFn, St1a_owner_driven_part_states[record->f08])(record);
    record->fD0 = 0;
}

extern u8 D_8013318C[];

void Stg_step_owner_driven_part(StgRec *part);
/* Init of a stage object (caller not visible in C): looks up the owner record with Nearobj_lookup_id(f0C) and keeps it in fF0, sets flags 0x26, clears the +0x54, +0x58, +0x64 words, copies the owner's f88, sets the scale fields to 0x1000 and f78 = D_8013318C, then Stg_step_owner_driven_part. */
void Stg_init_owner_driven_part(StgRec *obj) {
    StgRec *p = obj;
    u8 *own;

    own = Nearobj_lookup_id(obj->f0C);
    p->fF0 = PS1_A(own);
    p->f00 |= 0x26;
    STG_SET_HALF_PAIR(p->rot_x, p->f56, 0, 0);
    STG_SET_HALF_PAIR(p->rot_z, p->f5A, 0, 0);
    STG_SET_HALF_PAIR(p->f64, p->f66, 0, 0);
    p->f88 = PS1_P(StgRec, p->fF0)->f88;
    p->fB2 = p->f0D;
    p->fBC = 0x50;
    p->fF4 = 0x1000;
    p->fF8 = 0x1000;
    *(u32 *)((u8 *)p + 0xFC) = 0x1000; /* PS1-layout: a word store over the byte at 0xFC */
    p->f6E = 0x400;
    p->f78 = PS1_A(D_8013318C);
    p->fC0 = 0;
    p->fC4 = 0;
    p->fD0 = 0;
    p->f08 = 1;
    p->f09 = 0;
    p->fB4 = 0x808080;
    Stg_step_owner_driven_part(p);
}

extern u32 St1a_owner_driven_part_phases[];

/* The block at 0xBC of the record (flags, a counter at +0xA) up to the angle at +0x48; the owner record's address sits at +0x34 (0xF0). */
typedef struct {
    u16 flags;      /* 0x00 */
    u8 pad02[8];
    s16 cnt;        /* 0x0A */
    u8 pad0C[0x28];
    u32 owner;      /* 0x34 */
    u8 pad38[0x10];
    s16 angle;      /* 0x48 */
} StgBlockBC;
PS1_LAYOUT(StgBlockBC, 0x4C);

/* Per-frame step of a part of a multi-part stage object (the owner's address is in the block at +0xBC, `blk->owner`; the part's index in the owner's tables is f0D).
 * It saves last frame's position, fixed position and rotation, rolls a random value into fBE and, while block flag 0x40 is set, copies the owner's entry f0D of
 * the table at +0x180 into the part's position (with flag 0x10 all three coordinates and the colour: a 5-5-5 halfword widened to 8 bits per channel, tagged 0x2E in
 * the top byte when the owner's f0F bit 1 and the colour's top bit are set; without it only x and z). Owner flags then pick the state f09: f0F bit 4 gives 1 (and drops the
 * part by 0x400 with a turn angle from the owner's entry 6), f0F bit 0x40 gives 2, and f0E bit 1 (parts below 7) or bit 0 (parts from 8 up) gives 3; each resets the state
 * counter. It runs the state handler St1a_owner_driven_part_phases[f09], with flag 0x40 copies two 16-byte entries of the owner's row (f0D << 5) + 0x240 to +0x8C and +0x9C, mirrors the position to
 * +0xAC, returns to state 0 when flag bit 0 is set and counts the block counter down. The object is unidentified. */
/* The owner of the parts Stg_step_owner_driven_part steps: its +0x180 table has one 8-byte vector per part, and this owner kind has more parts
 * than StgRec's f180[11] declares (part 11 in Main Gate area 2, m7-sanstory1). The view reads those entries with no out-of-bounds
 * index (the same bytes; per-kind record types are post-1.0 work). */
typedef struct StgPartOwner {
    u8 head[0x180];
    SVECTOR vec[0]; /* 0x180, one per part (f0D) */
} StgPartOwner;
PS1_LAYOUT(StgPartOwner, 0x180);
/* Update the linked part from the owner's per-part pose and colour.
 * Run its state handler and copy two per-part entries when enabled. */
void Stg_step_owner_driven_part(StgRec *part) {
    StgBlockBC *part_state;
    StgRec *owner;
    u8 *owner_row;
    u16 packed_color; /* NEEDED: widening to u32 or s32 changes one line. */
    u32 rgb;
    s16 joint_angle; /* NEEDED: widening to s32 changes 14 lines and shrinks 1052 to 1048 bytes. */

    ((StgMove *)part)->pos2 = ((StgMove *)part)->pos;
    ((StgMove *)part)->fix2 = ((StgMove *)part)->fix;
    ((StgMove *)part)->rot2 = ((StgMove *)part)->rot;
    part_state = (StgBlockBC *)((u8 *)part + 0xBC); /* PS1-layout */
    part->fBE = rand();
    if (part_state->flags & 0x40) {
        if (part_state->flags & 0x10) {
            part->pos = *(StgPos *)&PS1_P(StgPartOwner, part->fF0)->vec[part->f0D];
            ((StgMove *)part)->fix.x = (u32)part->pos.x << 16;
            ((StgMove *)part)->fix.y = (u32)part->pos.y << 16;
            ((StgMove *)part)->fix.z = (u32)part->pos.z << 16;
            if (!(PS1_P(StgRec, part->fF0)->f00 & 2)) {
                part->f00 = part->f00 & 0xFD;
            } else {
                part->f00 = part->f00 | 2;
                owner = PS1_P(StgRec, part->fF0);
                packed_color = owner->f180[0].pad;
                rgb = (u32)(packed_color & 0x1F) << 3; /* built up in steps: one expression allocates the first term differently */
                rgb |= (u32)(packed_color & 0x3E0) << 6;
                rgb |= (u32)(packed_color & 0x7C00) << 9;
                if ((owner->f0F & 2) && (packed_color & 0x8000)) {
                    part->fB4 = rgb | 0x2E000000;
                } else {
                    part->fB4 = rgb;
                }
            }
        } else {
            part->pos.x = PS1_P(StgPartOwner, part->fF0)->vec[part->f0D].vx;
            part->pos.z = PS1_P(StgPartOwner, part->fF0)->vec[part->f0D].vz;
            ((StgMove *)part)->fix.x = (u32)part->pos.x << 16;
            ((StgMove *)part)->fix.z = (u32)part->pos.z << 16;
        }
    }
    if (PS1_P(StgRec, part_state->owner)->f0F & 4) {
        part->f09 = 1;
        ((StgStateHw *)part)->state_f0B = 0;
        part_state->flags = part_state->flags & 0xFFEF;
        part->pos.y = *(u16 *)&part->pos.y - 0x400; /* read unsigned (lhu), as the original does */
        ((StgMove *)part)->fix.y = (u32)part->pos.y << 16;
        joint_angle = PS1_P(StgRec, part_state->owner)->f180[6].vy;
        part_state->angle = (joint_angle - 0x400 < 0) ? 0x400 - joint_angle : joint_angle - 0x400;
    }
    if (PS1_P(StgRec, part_state->owner)->f0F & 0x40) {
        part->f09 = 2;
        ((StgStateHw *)part)->state_f0B = 0;
        part_state->flags = part_state->flags & 0xFFEF;
    }
    if ((PS1_P(StgRec, part_state->owner)->f0E & 2) && (part->f0D < 7)) {
        part->f09 = 3;
        ((StgStateHw *)part)->state_f0B = 0;
        part_state->flags = part_state->flags & 0xFFAF;
    }
    if ((PS1_P(StgRec, part_state->owner)->f0E & 1) && (part->f0D >= 8)) {
        part->f09 = 3;
        ((StgStateHw *)part)->state_f0B = 0;
        part_state->flags = part_state->flags & 0xFFAF;
    }
    PS1_FN(StgFn, St1a_owner_driven_part_phases[part->f09])(part);
    if (part_state->flags & 0x40) {
        owner_row = PS1_P(u8, ((u32)(s32)part->f0D << 5) + part_state->owner) + 0x240; /* PS1-layout */
        *(StgPos32 *)((u8 *)part + 0x8C) = *(StgPos32 *)owner_row; /* PS1-layout */
        *(StgPos32 *)((u8 *)part + 0x9C) = *(StgPos32 *)(owner_row + 0x10); /* PS1-layout */
    }
    ((St1aHomingRec *)part)->origin = part->pos;
    part->fB2 = (s8)(u8)part->f0D; /* the original reads the byte unsigned (lbu) and sign-extends it again */
    if (part_state->flags & 1) {
        part->f09 = 0;
        ((StgStateHw *)part)->state_f0B = 0;
        part_state->flags = part_state->flags & 0xFFFE;
    }
    if (part_state->cnt != 0) {
        part_state->cnt = part_state->cnt - 1;
    }
}

/* Hands the record `rec` back to the 32-slot actor pool at Pool_class60_records (0x10C bytes a slot): one call of Pool_defer_class60_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St1a_defer_record_10C_free_367C(StgRec *rec) {
    Pool_defer_class60_free((u8 *)rec);
}

/* The foe part table selects this empty callback.
 * St1a_owner_driven_part_phases word 0. */
void MainGate_step_foe_part_idle(StgRec *unused) {}

/* State handler of a part of the multi-part stage object (the owner's address in the block at +0xBC, see Stg_step_owner_driven_part). State 0 waits for the owner's
 * f0F bit 3 (until then it clears f00 bit 1), then sets the colour word fB4 to 0x2E000000, the fall step f4E to 8, f46 and the counter at 0xC0 to 0, shows the
 * part and moves on. State 1 lowers the block angle by f46, brightens fB4 by 0x80808 a frame up to 0x2E80807F (then 0x808080), spawns a spark StgFx (kind 5, 0x1D/0x42)
 * at the part's position with a random scatter of -0x80..0x7F and counts the counter up; while the angle is not negative the part falls (pos.y += f46, f46 += f4E);
 * once it is, the first part to land sets the owner's f0F bit 5, shakes the screen (Camera_set_shake_from_distance) and, for part 5, spawns a dust StgFx at the owner's position on the
 * ground (Record_height_probe) and plays sound 0x1E0; then the counter is set to 16. State 2 counts the counter at 0xC0 down, then sets the rise step f46 to a 60th of the
 * way back to the owner's joint f0D, the counter to 60 and the owner's f0F bit 4. State 3 rises by f46 until the counter runs out, then snaps to the joint and sets the
 * block flags 0x11. */
/* Drop the linked part when its owner signals and scatter sparks as it falls.
 * Cue the first impact and wait on the ground, then rise back to the
 * owner's attachment point and signal completion. */
void Stg_step_part_drop_and_rise(StgRec *part) {
    StgBlockBC *part_state;
    StgFx *effect;
    u16 joint_y; /* stays u16: a u32 or s32 local changes 1 line (formlint) */

    part_state = (StgBlockBC *)((u8 *)part + 0xBC); /* PS1-layout */
    switch (part->state) {
    case 0:
        if (!(PS1_P(StgRec, part->fF0)->f0F & 8)) {
            part->f00 &= 0xFD;
            return;
        }
        part->fB4 = 0x2E000000;
        part->accel_y = 8;
        part->vel_y = 0;
        *(s16 *)((u8 *)part + 0xC0) = 0; /* PS1-layout: the halfword counter at 0xC0 */
        part->f00 |= 2;
        part->state++;
    case 1:
        part_state->angle -= part->vel_y;
        if ((u32)part->fB4 < 0x2E808080) {
            part->fB4 += 0x80808;
        } else {
            part->fB4 = 0x808080;
        }
        effect = (StgFx *)Pool_take_small_effect();
        if (effect != NULL) {
            effect->flag = 5;
            effect->kind = 0x1D;
            effect->f3 = 0x42;
            effect->f0D = 3;
            effect->f0E = 0;
            effect->pos = part->pos;
            effect->pos.x = (u16)(effect->pos.x - 0x80 + (rand() & 0xFF)); /* (u16): without it 3 lines change; & 0xFF: the random byte (1 line without it) */
            effect->pos.y = (u16)(effect->pos.y - 0x80 + (rand() & 0xFF)); /* (u16): without it 3 lines change; & 0xFF: the random byte (1 line without it) */
            effect->pos.z = (u16)(effect->pos.z - 0x80 + (rand() & 0xFF)); /* (u16): without it 3 lines change; & 0xFF: the random byte (1 line without it) */
        }
        *(s16 *)((u8 *)part_state + 4) += 1; /* PS1-layout: the halfword counter at 0xC0 */
        if (part_state->angle < 0) {
            if (!(PS1_P(StgRec, part_state->owner)->f0F & 0x20)) {
                PS1_P(StgRec, part_state->owner)->f0F |= 0x20;
                Camera_set_shake_from_distance(0x10, 0x400, 0x2000, (s16 *)&part->pos);
                if (part->f0D == 5) {
                    effect = (StgFx *)Pool_take_small_effect();
                    if (effect != NULL) {
                        effect->flag = 5;
                        effect->kind = 0x80;
                        effect->f3 = 6;
                        effect->f0F = 2;
                        effect->pos = PS1_P(StgRec, part_state->owner)->pos;
                        effect->pos.y = Record_height_probe((u8 *)part);
                        Sound_queue_command_at(0x1E0, &part->pos);
                    }
                }
            }
            part->state++;
            *(s16 *)((u8 *)part_state + 4) = 0x10; /* PS1-layout: the halfword counter at 0xC0 */
            return;
        }
        part->pos.y += part->vel_y;
        part->f20 = (u32)part->pos.y << 16;
        part->vel_y += part->accel_y;
        return;
    case 2:
        if (--*(s16 *)((u8 *)part + 0xC0) < 0) { /* PS1-layout: the halfword counter at 0xC0 */
            part->state++;
            part->vel_y = (PS1_P(StgJointRec, part->fF0)->pos[part->f0D].vy - part->pos.y) / 60; /* PS1-layout: the owner's joint positions (up to 16) */
            *(s16 *)((u8 *)part + 0xC0) = 60; /* PS1-layout */
            PS1_P(StgRec, part->fF0)->f0F |= 0x10;
        }
        return;
    case 3:
        if (--*(s16 *)((u8 *)part + 0xC0) < 0) { /* PS1-layout: the halfword counter at 0xC0 */
            joint_y = PS1_P(StgJointRec, part->fF0)->pos[part->f0D].vy; /* PS1-layout */
            part->pos.y = joint_y;
            part->fBC |= 0x11;
            part->f20 = (u32)joint_y << 16;
            return;
        }
        part->pos.y += part->vel_y;
        part->f20 = (u32)part->pos.y << 16;
        break;
    }
}

/* Switch on state. Case 0: advances state, sets f4E to (the owner's pos.y minus
 * Record_height_probe(owner) plus 0x20) / 8, where the owner is the record at fF0, sets the halfword
 * at 0xC0 to 8 and falls into case 1. Case 1: while the halfword at 0xC0 is nonzero it subtracts
 * f4E from pos.y, syncs f20 to pos.y << 16, decrements that halfword and returns; else when mask
 * 0x80 of the owner's f0F is set it advances state and resets the halfword to 8.
 * Case 2: while the halfword at 0xC0 is nonzero it adds f4E to pos.y, syncs f20 and decrements
 * it and returns; else it sets pos.y from the halfword at the owner + f0D * 8 + 0x182, ORs 0x11
 * into fBC, syncs f20 and ORs 0x10 into the owner's f0F. */
void MainGate_step_foe_part_drop_and_return(StgRec *part) {
    StgSubBC *s1 = (StgSubBC *)((u8 *)part + 0xBC); /* PS1-layout */
    u32 y;
    s32 idx; /* the row offset is a local so the pointer and the offset load into the original's registers */
    s32 floor;

    switch (part->state) {
    case 0:
        part->state++;
        floor = Record_height_probe((u8 *)PS1_P(StgRec, part->fF0)) + 0x20; /* the +0x20 is added before the subtraction; the u8 * is the callee's record argument, not a layout view (PS1-layout) */
        /* fF0 is read from the record at each use: caching it in a local shrinks the function from 412 to 408 bytes and changes 38 lines */
        part->accel_y = (PS1_P(StgRec, part->fF0)->pos.y - floor) / 8;
        *(s16 *)&part->fC0 = 8;
        /* fallthrough */
    case 1:
        if ((s16)s1->countdown != 0) {
            part->pos.y -= part->accel_y;
            part->f20 = (u32)(s32)part->pos.y << 16;
            s1->countdown = s1->countdown - 1;
            return;
        }
        if (*(s8 *)&PS1_P(StgRec, s1->parent)->f0F & 0x80) {
            part->state++;
            s1->countdown = 8;
            return;
        }
        return;
    case 2:
        if (*(s16 *)&part->fC0 != 0) {
            /* f4E is read again here (a local would shrink the function from 412 to 404 bytes and change 11 lines) */
            part->pos.y += part->accel_y;
            part->f20 = (u32)(s32)part->pos.y << 16;
            /* decremented in place: a cached local would grow the function from 412 to 420 bytes and change 24 lines */
            (*(s16 *)&part->fC0)--;
            return;
        }
        idx = part->f0D * 8;
        y = *(u16 *)((u8 *)PS1_P(StgRec, part->fF0) + idx + 0x182); /* PS1-layout */
        part->pos.y = y;
        part->fBC = part->fBC | 0x11;
        part->f20 = y << 16;
        PS1_P(StgRec, part->fF0)->f0F = PS1_P(StgRec, part->fF0)->f0F | 0x10;
        break;
    }
}
