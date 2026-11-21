#include "common.h"
#include "gamehelpers.h"
#include "ps1ptr.h"
#include "actorhelpers.h"
#include "actoranim.h"
#include "nearobj.h"
#include "stgqueue.h"
#include "plwork.h"

typedef void ObjFn(u8 *rec);

extern u32 Weapon_special_handlers[]; /* per signed record byte +0x170: PS1 code address of its handler */

/* Dispatches the equipped special weapon's per-frame handler by the index at +0x170.
 * Actor_action_step takes this path when the special request bit in +0x174 is set. */
void Weapon_dispatch_special(u8 *actor) {
    PS1_FN(ObjFn, Weapon_special_handlers[*(s8 *)(actor + 0x170)])(actor); /* PS1-layout: byte 0x170 of the record */
}

extern u32 Weapon_normal_handlers[]; /* per signed record byte +0x171, PS1 code address of its handler */

/* Dispatches the equipped normal weapon's per-frame handler by the index at +0x171.
 * Actor_action_step takes this path for weapon request bits 0x80 in +0x174. */
void Weapon_dispatch_normal(u8 *actor) {
    PS1_FN(ObjFn, Weapon_normal_handlers[*(s8 *)(actor + 0x171)])(actor); /* PS1-layout: byte 0x171 of the record */
}

extern u8 D_80089A84[], D_80089A85[], D_80089A86[], D_80089A87[]; /* 12-byte rows by the record byte +0x170 / +0x171: the bytes +0..+3 */
extern u8 D_800C1B93[]; /* inside Game_work (+0x83): a flag byte (outside the gp window) */

/* One per-frame step of a timed action on a player record, the sibling of func_80042F78 (that one is keyed on the signed byte +0x171, this on +0x170, and the
 * two differ in the flag bit they raise, the pad mask and the result code; see Weapon_special_handlers / Weapon_dispatch_special for how this byte is used). PS1-layout: the phase is the signed
 * byte +0x178, the row the signed byte +0x170 into the 12-byte rows of D_80089A84 (bytes +0..+3 are animation-frame thresholds compared with the animation byte +0x100;
 * +3 is a flag). Phase 0: the animation reaches row byte +0; the phase goes up by 2 and bit 4 of +0x174 is set. Phase 1: Actor_anim_start unless +0x174 has bit 2, then
 * func_80042458 gives the animation +0x104 and Actor_anim_select starts it; the phase goes up by 1 and bit 4 is set. Phase 2: bits 4 and 5 of +0x174 are cleared; with row byte +3 set
 * and the slot halfword at +0x4FA + 8 * row above 0 the phase goes up by 1 once the animation reaches row byte +1 plus func_80037664 and phase 3's test runs, else it goes up
 * by 2. Phase 3: the animation reaches row byte +2, the phase goes up by 1; otherwise, if the pad word +0x13C meets the held word +0x11C and +0x175 has bits 0 and 1,
 * +0x174 = 0 and +0x177 = 2. Phase 4: +0x103 = -1 clears +0x174 and +0x177 (row other than 0 ends there, row 0 sets the turn +0x44 = 0). For row 0 every step ends with the turn +0x44:
 * D_800C1B93 set clears it; otherwise -0x300 when +0x198 is set (it is not cleared), else +0x80 up to at most 0; Actor_move_local gets it. What the action is is not known
 * (the row table holds no names), so the name stays. */
void func_80042770(u8 *rec) {
    s32 phase = *(s8 *)(rec + 0x178);
    s32 row = *(s8 *)(rec + 0x170);
    u16 held = *(u16 *)(rec + 0x11C);
    s32 anim;
    u8 *slots; /* only steers the register choice */

    switch (phase) {
    case 0:
        if (rec[0x100] == D_80089A84[row * 12]) {
            rec[0x178] += 2;
            rec[0x174] |= 0x10;
        }
        break;
    case 1:
        if (!(rec[0x174] & 4)) {
            Actor_anim_start(rec, rec[0xAC], D_80089A84[row * 12]);
        }
        anim = func_80042458(rec);
        rec[0x104] = anim;
        Actor_anim_select(rec, rec[0x174] & 3, (u8)anim, D_80089A84[row * 12]);
        rec[0x178] += 1;
        rec[0x174] |= 0x10;
        break;
    case 2:
        rec[0x174] &= 0xCF;
        if (D_80089A87[row * 12] != 0 && *(s16 *)((slots = rec + 0x4FA) + row * 8) > 0) {
            u32 cur = rec[0x100]; /* PS1-layout */

            if (cur != D_80089A85[row * 12] + func_80037664(rec, row)) {
                break;
            }
            rec[0x178] += 1;
            goto case3;
        } else {
            rec[0x178] += 2;
        }
        break;
    case 3:
case3:
        if (rec[0x100] == D_80089A86[row * 12]) {
            rec[0x178] += 1;
        } else if ((*(u16 *)(rec + 0x13C) & held) && (rec[0x175] & 3) == 3) {
            rec[0x174] = 0;
            rec[0x177] = 2;
        }
        break;
    case 4:
        if (*(s8 *)(rec + 0x103) == -1) {
            rec[0x174] = 0;
            rec[0x177] = 0;
            if (row != 0) {
                return;
            }
            *(s16 *)(rec + 0x44) = 0;
        }
        break;
    }
    if (row == 0) {
        if (D_800C1B93[0] == 0) {
            if (*(s32 *)(rec + 0x198) != 0) {
                *(s16 *)(rec + 0x44) = -0x300;
            } else {
                *(s16 *)(rec + 0x44) += 0x80;
                if (*(s16 *)(rec + 0x44) > 0) {
                    *(s16 *)(rec + 0x44) = 0;
                }
            }
            Actor_move_local(rec, *(s16 *)(rec + 0x44), 0, 0); /* PS1-layout */
        } else {
            *(s16 *)(rec + 0x44) = 0;
        }
    }
}


/* Steps weapon row 3 when the special-weapon action is active.
 * At the table's attack frame, starts backward movement unless inhibited.
 * Eases that movement to zero and clears the request at animation end. */
void Weapon_step_special_recoil(u8 *actor) {
    /* PS1-layout: phase +0x178, weapon_row +0x170, animation +0x100, +0x103, flags +0x174, +0x177, speed +0x44 */
    s32 phase = *(s8 *)(actor + 0x178);
    s32 weapon_row = *(s8 *)(actor + 0x170);
    s32 recoil_speed;

    switch (phase) {
    case 0:
        if (actor[0x100] == D_80089A84[weapon_row * 12]) { /* PS1-layout */
            actor[0x178] += 2; /* PS1-layout */
            actor[0x174] |= 0x10; /* PS1-layout */
            if (D_800C1B93[0] == 1) {
                *(s16 *)(actor + 0x44) = 0; /* PS1-layout */
            } else {
                *(s16 *)(actor + 0x44) = -0x300; /* PS1-layout */
            }
        } else {
            *(s16 *)(actor + 0x44) = 0; /* PS1-layout */
        }
        break;
    case 1:
    case 2:
        actor[0x174] &= 0xCF; /* PS1-layout */
        actor[0x178]++; /* PS1-layout */
        break;
    case 3:
        if (*(s8 *)(actor + 0x103) == -1) { /* PS1-layout */
            actor[0x174] = 0; /* PS1-layout */
            actor[0x177] = 0; /* PS1-layout */
        }
        break;
    }
    *(s16 *)(actor + 0x44) += 0xE0; /* PS1-layout */
    recoil_speed = *(s16 *)(actor + 0x44); /* PS1-layout */
    if (recoil_speed < 0) {
        Actor_move_local(actor, recoil_speed, 0, 0);
    } else {
        *(s16 *)(actor + 0x44) = 0; /* PS1-layout */
    }
}

/* Special-weapon handler for the sustained modes in Weapon_special_handlers. Selects animations and
 * maintains the action while the trigger is held and the weapon has charge. Handles reactive
 * movement for mode 12 and clears the action request at release, animation end or interruption. */
void Weapon_step_sustained_special(u8 *rec) {
    s32 phase = *(s8 *)(rec + 0x178); /* PS1-layout */
    s32 row = *(s8 *)(rec + 0x170); /* PS1-layout */
    /* held_buttons is u16: as u32 or s32, 1 differing line, same size (formlint) */
    u16 held_buttons = *(u16 *)(rec + 0x11C); /* PS1-layout */

    switch (phase) {
    case 0:
        if (rec[0x100] == D_80089A84[row * 12]) { /* PS1-layout */
            rec[0x178] += 2; /* PS1-layout */
            rec[0x174] |= 0x10; /* PS1-layout */
        }
        break;
    case 1:
    case 2: {
        s32 weapon_row_offset;

        rec[0x174] &= 0xCF; /* PS1-layout */
        weapon_row_offset = row * 12;
        if (rec[0x100] >= D_80089A86[weapon_row_offset]) { /* PS1-layout */
            Actor_anim_start(rec, rec[0xAC], D_80089A85[weapon_row_offset]); /* PS1-layout */
            /* PS1-layout: the bytes +0x174 and +0x104 */
            Actor_anim_select(rec, rec[0x174] & 3, rec[0x104], D_80089A85[weapon_row_offset]);
        }
        if (!(held_buttons & *(u16 *)(rec + 0x13C)) || *(s16 *)(rec + ((u32)row << 3) + 0x4FA) <= 0) { /* PS1-layout */
            rec[0x110] = 0; /* PS1-layout */
            rec[0x178] += 1; /* PS1-layout */
        }
        break;
    }
    case 3: {
        s32 weapon_row_offset = row * 12;

        Actor_anim_start(rec, rec[0xAC], D_80089A86[weapon_row_offset]); /* PS1-layout */
        /* PS1-layout: the bytes +0x174 and +0x104 */
        Actor_anim_select(rec, rec[0x174] & 3, rec[0x104], D_80089A86[weapon_row_offset]);
        rec[0x110] = 0; /* PS1-layout */
        rec[0x178] += 1; /* PS1-layout */
        break;
    }
    case 4:
        if (*(s8 *)(rec + 0x103) == -1) { /* PS1-layout */
            rec[0x174] = 0; /* PS1-layout */
            rec[0x177] = 0; /* PS1-layout */
            rec[0x110] = 0; /* PS1-layout */
        }
        break;
    }
    if (row == 12) {
        if (D_800C1B93[0] == 0) {
            if (*(s8 *)(rec + 0x44C) != 0) { /* PS1-layout */
                if (*(s8 *)(rec + 0x44C) & 2) { /* PS1-layout */
                    *(s16 *)(rec + 0x44) = -0x280; /* PS1-layout */
                }
                if (rec[0x44C] & 1) { /* PS1-layout */
                    *(s8 *)(rec + 0x110) = -1; /* PS1-layout */
                }
                rec[0x44C] = 0; /* PS1-layout */
            }
            if (rec[9] == 0 || rec[9] == 4 || rec[9] == 0xE) { /* PS1-layout */
                *(s16 *)(rec + 0x44) += 0x80; /* PS1-layout */
                if (*(s16 *)(rec + 0x44) > 0) { /* PS1-layout */
                    *(s16 *)(rec + 0x44) = 0; /* PS1-layout */
                    rec[0x110] = 0; /* PS1-layout */
                }
            }
            Actor_move_local(rec, *(s16 *)(rec + 0x44), 0, 0); /* PS1-layout */
        } else {
            *(s16 *)(rec + 0x44) = 0; /* PS1-layout */
        }
    }
    if (*(s8 *)(rec + 0x74) != 0) { /* PS1-layout */
        Actor_action_flags_reset(rec);
        rec[0x110] = 0; /* PS1-layout */
    }
}

/* Advances the animation phases of special weapon slot 9. Applies two bursts of
 * forward movement through Actor_move_local unless D_800C1B93 is set.
 * The final phase clears the weapon request when the animation ends. */
void Weapon_step_special_lunge(u8 *rec) {
    /* PS1-layout: the record's bytes +0x100, +0x103, +0x170, +0x174, +0x177, +0x178 and the halfword +0x44 */
    s8 phase = rec[0x178]; /* codegen: a signed byte; as s32 it is 26 differing lines, 384 -> 380 B */
    s32 weapon_index = (s8)rec[0x170]; /* codegen: the cast reads the signed byte; without it 1 differing line */

    switch (phase) {
    case 0:
        if (rec[0x100] == D_80089A84[weapon_index * 12]) { /* PS1-layout */
            rec[0x178] = phase + 1; /* PS1-layout */
            rec[0x174] |= 0x10; /* PS1-layout */
        }
        if (D_800C1B93[0] == 1) {
            *(s16 *)&rec[0x44] = 0; /* PS1-layout */
        } else {
            *(s16 *)&rec[0x44] = 0x90; /* PS1-layout */
        }
        break;
    case 1:
        rec[0x174] &= 0xCF; /* PS1-layout */
        if (rec[0x100] == D_80089A85[weapon_index * 12]) { /* PS1-layout */
            *(s16 *)&rec[0x44] = 0; /* PS1-layout */
            rec[0x178]++; /* PS1-layout */
        }
        break;
    case 2:
        if (rec[0x100] >= D_80089A86[weapon_index * 12]) { /* PS1-layout */
            if (D_800C1B93[0] == 1) {
                *(s16 *)&rec[0x44] = 0; /* PS1-layout */
            } else {
                *(s16 *)&rec[0x44] = 0x60; /* PS1-layout */
            }
            rec[0x178]++; /* PS1-layout */
        }
        break;
    case 3:
        if ((s8)rec[0x103] == -1) { /* PS1-layout */
            rec[0x174] = 0; /* PS1-layout */
            rec[0x177] = 0; /* PS1-layout */
            *(s16 *)&rec[0x44] = 0; /* PS1-layout */
        }
        break;
    }
    Actor_move_local(rec, *(s16 *)&rec[0x44], 0, 0); /* PS1-layout */
}

/* A phase machine on a player record (PS1-layout; the phase is the signed byte +0x178, the row the signed byte +0x171 into the 12-byte rows of D_80089A84,
 * and the animation byte +0x100 is compared with the row's bytes +0..+2). Phase 0: at row byte +0 the phase goes up by 2 and bit 5 of +0x174 is set. Phase 1:
 * Actor_anim_start unless +0x174 has bit 2, then func_800423DC gives +0x104 and Actor_anim_select starts it; the phase goes up by 1 and bit 5 is set. Phase 2: bits 4 and 5
 * of +0x174 are cleared; with row byte +3 set and the slot halfword at +0x4FA + 8 * row above 0, the phase goes up by 1 and runs phase 3's test at row byte +1
 * plus func_80037664, else up by 2. Phase 3: at row byte +2 the phase goes up by 1; else, if the edge word +0x13A meets the held word +0x11C and +0x175 has bits 0
 * and 2, +0x174 = 0 and +0x177 = 1. Phase 4: +0x103 = -1 clears +0x174 and +0x177 (row other than 0 stops there, row 0 sets +0x44 = 0). For row 0 every step ends
 * with the turn +0x44: D_800C1B93 set clears it; else -0x300 when +0x198 was set (which it clears), or +0x80 up to at most 0; Actor_move_local gets it. */

void func_80042F78(u8 *rec) {
    s32 phase = *(s8 *)(rec + 0x178);
    s32 idx = *(s8 *)(rec + 0x171);
    /* PS1-layout */
    u16 held = *(u16 *)(rec + 0x11C); /* u16: as u32 or s32, 1 differing line */
    s32 r;
    u8 *slots;

    switch (phase) {
    case 0:
        if (rec[0x100] == D_80089A84[idx * 12]) {
            rec[0x178] += 2;
            rec[0x174] |= 0x20;
        }
        break;
    case 1:
        if (!(rec[0x174] & 4)) {
            Actor_anim_start(rec, rec[0xAC], D_80089A84[idx * 12]);
        }
        r = func_800423DC(rec);
        rec[0x104] = r;
        Actor_anim_select(rec, rec[0x174] & 3, (u8)r, D_80089A84[idx * 12]);
        rec[0x178] += 1;
        rec[0x174] |= 0x20;
        break;
    case 2:
        rec[0x174] &= 0xCF;
        if (D_80089A87[idx * 12] != 0 && *(s16 *)((slots = rec + 0x4FA) + idx * 8) > 0 /* the assignment only steers the register choice */) {
            u32 cur = rec[0x100]; /* PS1-layout */

            if (cur != D_80089A85[idx * 12] + func_80037664(rec, idx)) {
                break;
            }
            rec[0x178] += 1;
            goto case3;
        } else {
            rec[0x178] += 2;
        }
        break;
    case 3:
case3:
        if (rec[0x100] == D_80089A86[idx * 12]) {
            rec[0x178] += 1;
        } else if ((held & *(u16 *)(rec + 0x13A)) && (rec[0x175] & 5) == 5) {
            rec[0x174] = 0;
            rec[0x177] = 1;
        }
        break;
    case 4:
        if (*(s8 *)(rec + 0x103) == -1) {
            rec[0x174] = 0;
            rec[0x177] = 0;
            if (idx != 0) {
                return;
            }
            *(s16 *)(rec + 0x44) = 0;
        }
        break;
    }
    if (idx == 0) {
        if (D_800C1B93[0] == 0) {
            if (*(s32 *)(rec + 0x198) != 0) {
                *(s32 *)(rec + 0x198) = 0;
                *(s16 *)(rec + 0x44) = -0x300;
            } else {
                *(s16 *)(rec + 0x44) += 0x80;
                if (*(s16 *)(rec + 0x44) > 0) {
                    *(s16 *)(rec + 0x44) = 0;
                }
            }
            Actor_move_local(rec, *(s16 *)(rec + 0x44), 0, 0); /* PS1-layout */
        } else {
            *(s16 *)(rec + 0x44) = 0;
        }
    }
}


/* Returns 1 when the record has any of the top two bits of its byte 0x174 set or a non-zero byte 0x177, else 0. */
s32 func_8004324C(s8 *rec) {
    if ((rec[0x174] & 0xC0) || rec[0x177]) { /* PS1-layout: byte view of a player record */
        return 1;
    }
    return 0;
}

extern u32 D_800C1B2C[]; /* inside Game_work (+0x1C) */ /* extent unknown; incomplete array preserves absolute addressing */
/* Returns -1 when the Zenny (Game_work + 0x1C) are fewer than the amount -`delta` (`delta` is a negative change), else 0: whether that payment cannot be made. */
s32 func_8004327C(s32 delta) {
    return -(D_800C1B2C[0] < (u32)-delta);
}

extern s32 D_800C1B30[], D_800C1B34[]; /* inside Game_work (+0x20, +0x24) */
/* Adds amount to the Zenny (Game_work + 0x1C) when mode is 0 and nothing else is done for any other mode. A gain (amount above 0) caps the Zenny at 999,999. A cost (amount 0 or below) wraps the unsigned
 * Zenny, and one that came out above 999,999 (a payment of more than the Zenny held) sets them to 0; the cost is also added up in the spend counter Game_work + 0x20 (which 0) or + 0x24 (which not 0): the counters
 * count the Zenny spent. The result is a scratch value (the declaration in gamehelpers.h says why it is s32). */
s32 Game_zenny_add(s32 amount, s32 mode, s32 which) {
    if (mode == 0) {
        if (amount > 0) {
            D_800C1B2C[0] += amount;
            if (D_800C1B2C[0] > 999999) {
                D_800C1B2C[0] = 999999;
            }
        } else {
            D_800C1B2C[0] += amount;
            if (D_800C1B2C[0] > 999999) {
                D_800C1B2C[0] = 0;
            }
            if (which != 0) {
                D_800C1B34[0] = Zenny_spent_sub(D_800C1B34[0], amount);
            } else {
                D_800C1B30[0] = Zenny_spent_sub(D_800C1B30[0], amount);
            }
        }
    }
}

extern s32 D_800C1B5C[]; /* inside Game_work (+0x4C) */

/* Adds `amount` (the amount of a picked-up item, Stage_effect_pickup_test; also negative) to the halfword +0x6E of the player record `mode` (0 or 1, Player_work + mode * 0x5F4) and caps it at the
 * halfword +0xB0 (PL_WORK fB0, signed). A negative amount for the first record also adds its magnitude to the Game_work word D_800C1B5C, a running total of what was taken off. The gauge is
 * probably the life but that is not confirmed, so the name stays. */
void func_80043340(s32 amount, s32 mode) {
    u8 *rec = D_800B51B0 + mode * 0x5F4; /* PS1-layout: the player records are 0x5F4 apart */
    u16 v = *(u16 *)(rec + 0x6E) + amount; /* PS1-layout: the player record's halfword +0x6E (not a PL_WORK field) */

    *(u16 *)(rec + 0x6E) = v; /* PS1-layout: the player record's halfword +0x6E (not a PL_WORK field) */
    if ((s16)v > ((PL_WORK *)rec)->fB0) {
        *(u16 *)(rec + 0x6E) = ((PL_WORK *)rec)->fB0; /* PS1-layout: the same halfword */
    }
    if (amount < 0 && mode == 0) {
        D_800C1B5C[0] -= amount;
    }
}

extern u32 D_8008A0CC[]; /* per record byte, PS1 code address of its handler */

/* Runs the handler D_8008A0CC[byte 8] on the record. */
void func_800433C0(u8 *rec) {
    PS1_FN(ObjFn, D_8008A0CC[rec[8]])(rec); /* PS1-layout: byte 8 of the record */
}

/* Starts a stage-effect record: clears its near-object flag, chooses the side position,
 * adds the effect to the near-object queue and queues sound/effect 0x96.
 * Called as state 0 by func_800433C0; the effect's identity is unknown, so func_ stays.
 * Record and object fields use PS1-layout byte offsets. */
/* FAKEMATCH(frame-pad): frame_gap[6] reserves sp+0x10..0x27; the only sibling with that slot, func_8003EEC0, is in another file (refused 2026-11-07) */
void func_800433FC(u8 *rec) {
    u8 *near_obj;
    s32 frame_gap[6]; /* unused: the original's sp+0x10..0x27 slot */

    /* PS1-layout: rec bytes +8/+B/+C/+D/+E, halfword +1A, words +78/+C4/+C8,
     * positions +14/+2C; near_obj word +198 and positions +400/+418. */
    rec[0xE] = *(u16 *)(rec + 0x1A);
    near_obj = func_80036294(rec[0xC]);
    *(s32 *)(near_obj + 0x198) = 0;
    Nearobj_mask_clear(*(s8 *)(rec + 0xD));
    rec[0xB] = 0xB;
    *(s32 *)(rec + 0xC4) = 0;
    *(s32 *)(rec + 0xC8) = 0;
    *(s32 *)(rec + 0x78) = 0;
    rec[8] += 1;
    if (*(s8 *)(rec + 0xE) != 0) {
        *(StgPos *)(rec + 0x2C) = *(StgPos *)(near_obj + 0x400); /* PS1-layout */
    } else {
        *(StgPos *)(rec + 0x2C) = *(StgPos *)(near_obj + 0x418); /* PS1-layout */
    }
    *(StgPos *)(rec + 0x14) = *(StgPos *)(rec + 0x2C);
    Weapon_kick_queue_contact(rec);
    func_8001A050(0x96, (StgPos *)(rec + 0x14));
}

/* Tracks the target during the kick and expires when the countdown reaches zero.
 * A hit spawns the hit effect, marks the target and advances to cleanup.
 * On frames without a hit, queues the current contact. The original looks up the target twice. */
void Weapon_kick_step(u8 *kick) {
    u8 *target = func_80036294(kick[0xC]); /* PS1-layout */
    u8 *position_source = func_80036294(kick[0xC]); /* PS1-layout */

    *(StgPos *)(kick + 0x2C) = *(StgPos *)(position_source + 0x14); /* PS1-layout */
    kick[0xB] -= 1; /* PS1-layout */
    if (kick[0xB] == 0) { /* PS1-layout */
        func_80031930(kick);
        return;
    }
    if (func_80037694(kick, 0) != 0) {
        Weapon_kick_spawn_hit_effect(kick);
        kick[8] += 1; /* PS1-layout */
        *(s32 *)(target + 0x198) = 1; /* PS1-layout */
        return;
    }
    Weapon_kick_queue_contact(kick);
}

/* Kick state 2 clears the target's hit marker and releases the kick record. */
void Weapon_kick_finish(u8 *kick) {
    u8 *target = func_80036294(kick[0xC]); /* PS1-layout */

    *(s32 *)(target + 0x198) = 0; /* PS1-layout */
    func_80031930(kick);
}

/* Queues the ground kick's contact at setup and on frames without a hit.
 * Passes the target's selected position (+0x400 or +0x418) and the previous position
 * to the queue, then saves the current position. Class 0x4000 is used for target ID zero. */
/* Codegen: keep the calls in both position branches so cc1 duplicates the ID test. */
/* PS1-layout: effect positions +0x14/+0x2C, tag at +1 and contact words at +0xC4. */
#define QUEUE_CALL(d) func_8003430C((u8 *)(effect + 0x14), 0x20, effect + 0x2C, 0x20, 0x200, d, effect[1], effect + 0xC4, 0x28000008, 0, 0x80)
void Weapon_kick_queue_contact(u8 *effect) {
    /* PS1-layout: effect ID +0xC, side +0xE and positions +0x14/+0x2C, target positions +0x400/+0x418. */
    s32 target_id = *(s8 *)(effect + 0xC);
    u8 *target = func_80036294(target_id & 0xFF);

    /* PS1-layout: selected side +0xE and current contact position +0x14. */
    if (*(s8 *)(effect + 0xE) != 0) {
        *(StgPos *)(effect + 0x14) = *(StgPos *)(target + 0x400); /* PS1-layout */
        if (target_id != 0) {
            QUEUE_CALL(0x6000);
        } else {
            QUEUE_CALL(0x4000);
        }
    } else {
        /* PS1-layout: current contact position +0x14, target's alternate position +0x418. */
        *(StgPos *)(effect + 0x14) = *(StgPos *)(target + 0x418);
        if (target_id != 0) {
            QUEUE_CALL(0x6000);
        } else {
            QUEUE_CALL(0x4000);
        }
    }
    /* PS1-layout: retain the current contact position +0x14 at +0x2C. */
    *(StgPos *)(effect + 0x2C) = *(StgPos *)(effect + 0x14);
}
#undef QUEUE_CALL

u8 *func_80031618(void);

/* Allocates a live kind 0x84 effect at the kick's position.
 * Leaves the pool unchanged when it has no free slot. */
void Weapon_kick_spawn_hit_effect(u8 *kick) {
    u8 *effect = func_80031618();

    if (effect != NULL) {
        effect[0] = 1; /* PS1-layout */
        effect[2] = 0x84; /* PS1-layout */
        effect[3] = 0; /* PS1-layout */
        *(u16 *)(effect + 0x1C) = *(u16 *)(kick + 0x14); /* PS1-layout */
        *(u16 *)(effect + 0x1E) = *(u16 *)(kick + 0x16); /* PS1-layout */
        *(u16 *)(effect + 0x20) = *(u16 *)(kick + 0x18); /* PS1-layout */
    }
}

extern u32 D_8008A0D8[]; /* per record byte 8, PS1 code address of its handler */
void func_80051BAC(u8 *rec);

/* Runs the handler D_8008A0D8[byte 8] on the record, then func_80051BAC on it. */
void func_800437A8(u8 *rec) {
    PS1_FN(ObjFn, D_8008A0D8[rec[8]])(rec); /* PS1-layout: byte 8 of the record */
    func_80051BAC(rec);
}

extern u8 D_80097DCC[], D_80097DD4[];
extern u32 D_80097DAC[];
extern u8 D_80097DA0[];
void func_80043DF8(u8 *rec, MATRIX *m);
void func_80043E78(u8 *);

/* Initialises a 0x2E-code (textured quad) effect record, PS1-layout (byte offsets): flag bits |= 0x2A / 0x20, the unit vector (0, 0, -0x1000) turned by the yaw
 * (func_80039B80, the record's +0x64 & 0xFFF) scaled by D_80097DD4[player +0x4FE] / 16 into the velocity +0x44..+0x48, the colour words +0x88 / +0x8C
 * (+0x88 then replaced by D_80097DAC[player +0x4FC]), the position +0x14 (halfwords of +0x1C..+0x26) and its copies, the frame (+0x1A / +0x32 = 0x6208 when +0xA
 * is set, else 0x4208), then func_80043E78 and the sound 0x9A at +0x14. The copy of the 8-byte vector `sv` to +0xA4 takes the stack residue of its pad
 * halfword to +0xAA (as the original does). */
void func_800437F8(u8 *rec) {
    SVECTOR sv;
    VECTOR v;
    MATRIX m;
    s32 k;
    u32 a;
    u32 t22, t26, t1e;

    rec[0] |= 0x2A;
    rec[6] |= 0x20;
    func_8005D97C();
    *(s32 *)(rec + 0xC4) = 0;
    *(s32 *)(rec + 0xC8) = 0;
    *(u32 *)(rec + 0x78) = PS1_A(D_80097DA0);
    sv.vx = func_80039B80();
    sv.vy = *(u16 *)(rec + 0x64) & 0xFFF;
    sv.vz = 0;
    RotMatrixYXZ(&sv, &m);
    sv.vx = 0;
    sv.vy = 0;
    sv.vz = -0x1000;
    ApplyMatrix(&m, &sv, &v);
    sv.vy = v.vy;
    sv.vx = v.vx;
    sv.vz = v.vz;
    k = D_80097DD4[((PL_WORK *)D_800B51B0)->f4F4.f4FE];
    *(s16 *)(rec + 0x44) = (sv.vx * k) >> 4;
    *(s16 *)(rec + 0x46) = (sv.vy * k) >> 4;
    *(s16 *)(rec + 0x48) = (sv.vz * k) >> 4;
    *(StgPos *)(rec + 0xA4) = *(StgPos *)&sv;
    *(s16 *)(rec + 0x4C) = 0;
    *(s16 *)(rec + 0x4E) = 0;
    *(s16 *)(rec + 0x50) = 0;
    *(u32 *)(rec + 0x88) = 0x3D48002E;
    t22 = *(u16 *)(rec + 0x22);
    t26 = *(u16 *)(rec + 0x26);
    a = D_80097DAC[((PL_WORK *)D_800B51B0)->f4F4.f4FC];
    t1e = *(u16 *)(rec + 0x1E);
    *(u32 *)(rec + 0x8C) = 0x2E808080;
    *(u16 *)(rec + 0x16) = t22;
    *(u16 *)(rec + 0x92) = t22;
    *(u16 *)(rec + 0x18) = t26;
    *(u16 *)(rec + 0x94) = t26;
    *(u16 *)(rec + 0x14) = t1e;
    *(u16 *)(rec + 0x90) = t1e;
    *(u32 *)(rec + 0x88) = a;
    *(StgPos32 *)(rec + 0x34) = *(StgPos32 *)(rec + 0x1C);
    *(StgPos *)(rec + 0x2C) = *(StgPos *)(rec + 0x14);
    rec[0x96] = 0xC0;
    rec[0x97] = 0x60;
    *(s16 *)(rec + 0x98) = D_80097DCC[((PL_WORK *)D_800B51B0)->f4F4.f4FC]; /* PS1-layout: halfword 0x98 of the record */
    *(s16 *)(rec + 0x7C) = 0;
    rec[0xB] = 0;
    func_80043DF8(rec, &m);
    rec[9] = 0;
    rec[8] += 1;
    if (rec[0xA] != 0) {
        *(u16 *)(rec + 0x1A) = 0x6208;
        *(u16 *)(rec + 0x32) = 0x6208;
    } else {
        *(u16 *)(rec + 0x1A) = 0x4208;
        *(u16 *)(rec + 0x32) = 0x4208;
    }
    if (rec[3] >= 0x80 && (*(s32 *)(rec + 0xBC) | *(s32 *)(rec + 0xC0)) == 0) {
        Nearobj_mask_clear(*(s8 *)(rec + 0xD));
        rec[3] = 0;
    }
    func_80043E78(rec);
    func_8001A050(0x9A, (StgPos *)(rec + 0x14));
}

extern s8 D_800B56AE[]; /* not $gp in the asm: size over 32 or unsized */
void func_80043E00(u8 *rec, s32 flag);

/* Step 1 of D_8008A0D8. Retires on collision or when the frame limit expires.
 * Steers toward the tracked target with Math_steer_direction, integrates the velocity into the
 * fixed-point position and refreshes the collision probes. */
void Projectile_step_homing(u8 *rec) {
    SVECTOR a;
    SVECTOR b;
    VECTOR d;
    s32 r;
    s32 k;

    r = func_80037694(rec, 0);
    if (r != 0 || *(s16 *)(rec + 0x7C) != 0) {
        if (r == 0x7FFF) {
            func_80043E00(rec, 0);
        } else {
            func_80043E00(rec, 1);
        }
        func_80031930(rec);
        if (rec[3] >= 0x80) {
            Nearobj_mask_clear(*(s8 *)(rec + 0xD));
        }
        return;
    }
    *(StgPos32 *)(rec + 0x34) = *(StgPos32 *)(rec + 0x1C);
    *(StgPos *)(rec + 0x2C) = *(StgPos *)(rec + 0x14);
    if (rec[0xB]++ < func_80037634(D_800B51B0, 1)) {
        if (rec[3] >= 0x80) {
            if ((*(s32 *)(rec + 0xBC) | *(s32 *)(rec + 0xC0)) != 0) {
                d.vx = *(s16 *)(rec + 0xBC) - *(s16 *)(rec + 0x14);
                d.vy = *(s16 *)(rec + 0xBE) - *(s16 *)(rec + 0x16);
                d.vz = *(s16 *)(rec + 0xC0) - *(s16 *)(rec + 0x18);
                /* Reread d.vx, d.vy and d.vz here. Caching them separately changes 17, 27 and 27 linked lines
                 * respectively, with the first two trials shrinking the function from 876 to 864 bytes. */
                if ((u32)(d.vx + 0x687E) > 0xD0FC || (u32)(d.vy + 0x687E) > 0xD0FC || (u32)(d.vz + 0x687E) > 0xD0FC) {
                    d.vx >>= 2;
                    d.vy >>= 2;
                    d.vz >>= 2;
                }
                VectorNormalS(&d, &b);
                if (rec[0xB] < 4) {
                    Math_steer_direction(&a, &b, (SVECTOR *)(rec + 0xA4), 0x424, 0x0F746EA4); /* PS1-layout */
                } else if (rec[0xB] < 9) {
                    Math_steer_direction(&a, &b, (SVECTOR *)(rec + 0xA4), 0x8F, 0x0FFD813C); /* PS1-layout */
                } else {
                    Math_steer_direction(&a, &b, (SVECTOR *)(rec + 0xA4), 0x47, 0x0FFF604C); /* PS1-layout */
                    Nearobj_mask_clear(*(s8 *)(rec + 0xD));
                    rec[3] = 0;
                }
                /* PS1-layout: copy the full steering vector from Math_steer_direction to +0xA4.
                 * Its pad goes to +0xAA, which no steering, motion or collision consumer reads. */
                *(SVECTOR *)(rec + 0xA4) = a;
                k = D_80097DD4[D_800B56AE[0]];
                *(s16 *)(rec + 0x44) = (a.vx * k) >> 4;
                *(s16 *)(rec + 0x46) = (a.vy * k) >> 4;
                *(s16 *)(rec + 0x48) = (a.vz * k) >> 4;
            } else {
                Nearobj_mask_clear(*(s8 *)(rec + 0xD));
                rec[3] = 0;
            }
        }
        /* PS1-layout: 32-bit position at +0x1C/+0x20/+0x24 wraps when adding the
         * scaled velocity halfwords from +0x44/+0x46/+0x48. */
        *(s32 *)(rec + 0x1C) = (u32)*(s32 *)(rec + 0x1C) + 256 * (s32)*(s16 *)(rec + 0x44);
        *(s32 *)(rec + 0x20) = (u32)*(s32 *)(rec + 0x20) + 256 * (s32)*(s16 *)(rec + 0x46);
        *(s32 *)(rec + 0x24) = (u32)*(s32 *)(rec + 0x24) + 256 * (s32)*(s16 *)(rec + 0x48);
        *(u16 *)(rec + 0x90) = *(u16 *)(rec + 0x14) = *(u16 *)(rec + 0x1E);
        *(u16 *)(rec + 0x92) = *(u16 *)(rec + 0x16) = *(u16 *)(rec + 0x22);
        *(u16 *)(rec + 0x94) = *(u16 *)(rec + 0x18) = *(u16 *)(rec + 0x26);
        *(u16 *)(rec + 0x9A) += 5;
    } else {
        func_80031930(rec);
        if (rec[3] >= 0x80) {
            Nearobj_mask_clear(*(s8 *)(rec + 0xD));
        }
        return;
    }
    func_80043E78(rec);
}

/* Empty body: takes (rec, m) and does nothing. */
void func_80043DF8(u8 *rec, MATRIX *m) {
}

/* Starts the kind-0x82 effect in a 0x48-byte slot at the homing
 * projectile's position when it hits or receives a stop flag.
 * The caller selects variant 0 for hit result 0x7FFF, or 1 otherwise. */
void func_80043E00(u8 *projectile, s32 variant) {
    u8 *effect = func_80031618();

    if (effect != 0) {
        /* PS1-layout: effect kind/type/phase +0/+2/+3, variant +0xC and position +0x1C..+0x20 from projectile +0x14..+0x18. */
        effect[0] = 9;
        effect[2] = 0x82;
        *(u16 *)(effect + 0x1C) = *(u16 *)(projectile + 0x14);
        *(u16 *)(effect + 0x1E) = *(u16 *)(projectile + 0x16);
        *(u16 *)(effect + 0x20) = *(u16 *)(projectile + 0x18);
        effect[3] = 1;
        effect[0xC] = variant;
    }
}

/* Queues contact between the homing projectile's current and
 * previous position. Uses the player's slot-1 hit value and selects
 * contact flags 0x4000 or 0x6000 from projectile byte +0x0C. */
void func_80043E78(u8 *projectile) {
    /* PS1-layout: projectile radius at +0x98. */
    s32 radius = *(u16 *)(projectile + 0x98);
    s32 hit_value = func_800375D4(D_800B51B0, 1);

    if (*(s8 *)(projectile + 0xC) != 0) { /* PS1-layout: variant byte. */
        /* PS1-layout: projectile kind +1, positions +0x14/+0x2C and hit result area +0xC4. */
        func_8003430C(projectile + 0x14, radius, projectile + 0x2C, radius, 0x200, 0x6000, projectile[1], projectile + 0xC4, hit_value | 0x08000000, 0, 0x80);
    } else {
        /* PS1-layout: projectile kind +1, positions +0x14/+0x2C and hit result area +0xC4. */
        func_8003430C(projectile + 0x14, radius, projectile + 0x2C, radius, 0x200, 0x4000, projectile[1], projectile + 0xC4, hit_value | 0x08000000, 0, 0x80);
    }
}
