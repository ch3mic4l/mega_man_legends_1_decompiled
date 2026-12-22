#include "common.h"
#include "gamehelpers.h"
#include "ps1ptr.h"
#include "actorhelpers.h"
#include "actoranim.h"
#include "nearobj.h"
#include "stgqueue.h"
#include "plwork.h"
#include "objhdr.h"

typedef void ObjFn(u8 *rec);

extern u32 Weapon_special_handlers[]; /* per signed record byte +0x170: PS1 code address of its handler */

/* Dispatches the equipped special weapon's per-frame handler by the index at +0x170.
 * Actor_action_step takes this path when the special request bit in +0x174 is set. */
void Weapon_dispatch_special(u8 *actor) {
    PS1_FN(ObjFn, Weapon_special_handlers[((PL_WORK *)actor)->f170])(actor);
}

extern u32 Weapon_normal_handlers[]; /* per signed record byte +0x171, PS1 code address of its handler */

/* Dispatches the equipped normal weapon's per-frame handler by the index at +0x171.
 * Actor_action_step takes this path for weapon request bits 0x80 in +0x174. */
void Weapon_dispatch_normal(u8 *actor) {
    PS1_FN(ObjFn, Weapon_normal_handlers[((PL_WORK *)actor)->f171])(actor);
}

extern u8 Weapon_attack_start_frames[], Weapon_attack_base_frames[], Weapon_attack_end_frames[], Weapon_attack_charge_flags[]; /* 12-byte rows by the record byte +0x170 / +0x171: the bytes +0..+3 */
extern u8 D_800C1B93[]; /* inside Game_work (+0x83): a flag byte (outside the gp window) */

/* Advances a special attack using the equipped weapon's animation thresholds.
 * A positive slot counter can extend phase 2, and a held input can end phase 3 early.
 * Row 0 also applies recoil and eases the movement back to zero.
 * PS1-layout: player record fields are addressed by their byte offsets. */
void Weapon_step_special_attack(u8 *actor) {
    s32 phase = ((PL_WORK *)actor)->attack_phase;
    s32 weapon_row = ((PL_WORK *)actor)->f170;
    /* Keep the held-input halfword narrow. An s32 or u32 local differs by one instruction. */
    u16 held_buttons = *(u16 *)(actor + 0x11C); /* PS1-layout */
    s32 animation;
    u8 *slot_base; /* only steers the register choice */

    switch (phase) {
    case 0:
        if (actor[0x100] == Weapon_attack_start_frames[weapon_row * 12]) { /* PS1-layout */
            actor[0x178] += 2; /* PS1-layout */
            actor[0x174] |= 0x10; /* PS1-layout */
        }
        break;
    case 1:
        if (!(actor[0x174] & 4)) { /* PS1-layout */
            Actor_anim_start(actor, actor[0xAC] /* PS1-layout */, Weapon_attack_start_frames[weapon_row * 12]);
        }
        animation = Weapon_select_special_attack_animation(actor);
        actor[0x104] = animation; /* PS1-layout */
        Actor_anim_select(actor, actor[0x174] & 3, (u8)animation, Weapon_attack_start_frames[weapon_row * 12]); /* PS1-layout */
        actor[0x178] += 1; /* PS1-layout */
        actor[0x174] |= 0x10; /* PS1-layout */
        break;
    case 2:
        actor[0x174] &= 0xCF; /* PS1-layout */
        if (Weapon_attack_charge_flags[weapon_row * 12] != 0 && *(s16 *)((slot_base = actor + 0x4FA) + weapon_row * 8) > 0) { /* PS1-layout */
            u32 frame = actor[0x100]; /* PS1-layout */

            if (frame != Weapon_attack_base_frames[weapon_row * 12] + Weapon_get_attack_frame_offset(actor, weapon_row)) {
                break;
            }
            actor[0x178] += 1; /* PS1-layout */
            goto case3;
        } else {
            actor[0x178] += 2; /* PS1-layout */
        }
        break;
    case 3:
case3:
        if (actor[0x100] == Weapon_attack_end_frames[weapon_row * 12]) { /* PS1-layout */
            actor[0x178] += 1; /* PS1-layout */
        } else if ((((PL_WORK *)actor)->btn_special_attack & held_buttons) && (actor[0x175] & 3) == 3) { /* PS1-layout */
            actor[0x174] = 0; /* PS1-layout */
            actor[0x177] = 2; /* PS1-layout */
        }
        break;
    case 4:
        if (*(s8 *)(actor + 0x103) == -1) { /* PS1-layout */
            actor[0x174] = 0; /* PS1-layout */
            actor[0x177] = 0; /* PS1-layout */
            if (weapon_row != 0) {
                return;
            }
            *(s16 *)(actor + 0x44) = 0; /* PS1-layout */
        }
        break;
    }
    if (weapon_row == 0) {
        if (D_800C1B93[0] == 0) {
            if (*(s32 *)(actor + 0x198) != 0) { /* PS1-layout */
                *(s16 *)(actor + 0x44) = -0x300; /* PS1-layout */
            } else {
                *(s16 *)(actor + 0x44) += 0x80; /* PS1-layout */
                if (*(s16 *)(actor + 0x44) > 0) { /* PS1-layout */
                    *(s16 *)(actor + 0x44) = 0; /* PS1-layout */
                }
            }
            Actor_move_local(actor, *(s16 *)(actor + 0x44), 0, 0); /* PS1-layout */
        } else {
            *(s16 *)(actor + 0x44) = 0; /* PS1-layout */
        }
    }
}


/* Steps weapon row 3 when the special-weapon action is active.
 * At the table's attack frame, starts backward movement unless inhibited.
 * Eases that movement to zero and clears the request at animation end. */
void Weapon_step_special_recoil(u8 *actor) {
    /* PS1-layout: phase +0x178, weapon_row +0x170, animation +0x100, +0x103, flags +0x174, +0x177, speed +0x44 */
    s32 phase = ((PL_WORK *)actor)->attack_phase;
    s32 weapon_row = ((PL_WORK *)actor)->f170;
    s32 recoil_speed;

    switch (phase) {
    case 0:
        if (actor[0x100] == Weapon_attack_start_frames[weapon_row * 12]) { /* PS1-layout */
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
    s32 phase = ((PL_WORK *)rec)->attack_phase;
    s32 row = ((PL_WORK *)rec)->f170;
    /* held_buttons is u16: as u32 or s32, 1 differing line, same size (formlint) */
    u16 held_buttons = *(u16 *)(rec + 0x11C); /* PS1-layout */

    switch (phase) {
    case 0:
        if (rec[0x100] == Weapon_attack_start_frames[row * 12]) { /* PS1-layout */
            rec[0x178] += 2; /* PS1-layout */
            rec[0x174] |= 0x10; /* PS1-layout */
        }
        break;
    case 1:
    case 2: {
        s32 weapon_row_offset;

        rec[0x174] &= 0xCF; /* PS1-layout */
        weapon_row_offset = row * 12;
        if (rec[0x100] >= Weapon_attack_end_frames[weapon_row_offset]) { /* PS1-layout */
            Actor_anim_start(rec, rec[0xAC], Weapon_attack_base_frames[weapon_row_offset]); /* PS1-layout */
            /* PS1-layout: the bytes +0x174 and +0x104 */
            Actor_anim_select(rec, rec[0x174] & 3, rec[0x104], Weapon_attack_base_frames[weapon_row_offset]);
        }
        if (!(held_buttons & ((PL_WORK *)rec)->btn_special_attack) || *(s16 *)(rec + ((u32)row << 3) + 0x4FA) <= 0) { /* PS1-layout */
            ((PL_WORK *)rec)->f110 = 0;
            rec[0x178] += 1; /* PS1-layout */
        }
        break;
    }
    case 3: {
        s32 weapon_row_offset = row * 12;

        Actor_anim_start(rec, rec[0xAC], Weapon_attack_end_frames[weapon_row_offset]); /* PS1-layout */
        /* PS1-layout: the bytes +0x174 and +0x104 */
        Actor_anim_select(rec, rec[0x174] & 3, rec[0x104], Weapon_attack_end_frames[weapon_row_offset]);
        ((PL_WORK *)rec)->f110 = 0;
        rec[0x178] += 1; /* PS1-layout */
        break;
    }
    case 4:
        if (*(s8 *)(rec + 0x103) == -1) { /* PS1-layout */
            rec[0x174] = 0; /* PS1-layout */
            rec[0x177] = 0; /* PS1-layout */
            ((PL_WORK *)rec)->f110 = 0;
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
            if (((PL_WORK *)rec)->f09 == 0 || ((PL_WORK *)rec)->f09 == 4 || ((PL_WORK *)rec)->f09 == 0xE) {
                *(s16 *)(rec + 0x44) += 0x80; /* PS1-layout */
                if (*(s16 *)(rec + 0x44) > 0) { /* PS1-layout */
                    *(s16 *)(rec + 0x44) = 0; /* PS1-layout */
                    ((PL_WORK *)rec)->f110 = 0;
                }
            }
            Actor_move_local(rec, *(s16 *)(rec + 0x44), 0, 0); /* PS1-layout */
        } else {
            *(s16 *)(rec + 0x44) = 0; /* PS1-layout */
        }
    }
    if (*(s8 *)(rec + 0x74) != 0) { /* PS1-layout */
        Actor_action_flags_reset(rec);
        ((PL_WORK *)rec)->f110 = 0;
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
        if (rec[0x100] == Weapon_attack_start_frames[weapon_index * 12]) { /* PS1-layout */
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
        if (rec[0x100] == Weapon_attack_base_frames[weapon_index * 12]) { /* PS1-layout */
            *(s16 *)&rec[0x44] = 0; /* PS1-layout */
            rec[0x178]++; /* PS1-layout */
        }
        break;
    case 2:
        if (rec[0x100] >= Weapon_attack_end_frames[weapon_index * 12]) { /* PS1-layout */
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

/* Advances a normal attack using the equipped weapon's animation thresholds.
 * A positive slot counter can extend phase 2, and a matching input edge can end
 * phase 3 early. Row 0 consumes the recoil request and eases movement to zero.
 * PS1-layout: player record fields are addressed by their byte offsets. */
void Weapon_step_normal_attack(u8 *actor) {
    s32 phase = ((PL_WORK *)actor)->attack_phase;
    s32 weapon_row = ((PL_WORK *)actor)->f171;
    /* PS1-layout */
    u16 held_buttons = *(u16 *)(actor + 0x11C); /* u16: as u32 or s32, 1 differing line */
    s32 animation;
    u8 *slot_base;

    switch (phase) {
    case 0:
        if (actor[0x100] == Weapon_attack_start_frames[weapon_row * 12]) { /* PS1-layout */
            actor[0x178] += 2; /* PS1-layout */
            actor[0x174] |= 0x20; /* PS1-layout */
        }
        break;
    case 1:
        if (!(actor[0x174] & 4)) { /* PS1-layout */
            Actor_anim_start(actor, actor[0xAC] /* PS1-layout */, Weapon_attack_start_frames[weapon_row * 12]);
        }
        animation = Weapon_select_normal_attack_animation(actor);
        actor[0x104] = animation; /* PS1-layout */
        Actor_anim_select(actor, actor[0x174] & 3, (u8)animation, Weapon_attack_start_frames[weapon_row * 12]); /* PS1-layout */
        actor[0x178] += 1; /* PS1-layout */
        actor[0x174] |= 0x20; /* PS1-layout */
        break;
    case 2:
        actor[0x174] &= 0xCF; /* PS1-layout */
        if (Weapon_attack_charge_flags[weapon_row * 12] != 0 && *(s16 *)((slot_base = actor + 0x4FA) + weapon_row * 8) > 0 /* the assignment only steers the register choice */) { /* PS1-layout */
            u32 frame = actor[0x100]; /* PS1-layout */

            if (frame != Weapon_attack_base_frames[weapon_row * 12] + Weapon_get_attack_frame_offset(actor, weapon_row)) {
                break;
            }
            actor[0x178] += 1; /* PS1-layout */
            goto case3;
        } else {
            actor[0x178] += 2; /* PS1-layout */
        }
        break;
    case 3:
case3:
        if (actor[0x100] == Weapon_attack_end_frames[weapon_row * 12]) { /* PS1-layout */
            actor[0x178] += 1; /* PS1-layout */
        } else if ((held_buttons & ((PL_WORK *)actor)->btn_normal_attack) && (actor[0x175] & 5) == 5) { /* PS1-layout */
            actor[0x174] = 0; /* PS1-layout */
            actor[0x177] = 1; /* PS1-layout */
        }
        break;
    case 4:
        if (*(s8 *)(actor + 0x103) == -1) { /* PS1-layout */
            actor[0x174] = 0; /* PS1-layout */
            actor[0x177] = 0; /* PS1-layout */
            if (weapon_row != 0) {
                return;
            }
            PC_HOOK(shot_moves, actor);
            *(s16 *)(actor + 0x44) = 0; /* PS1-layout */
        }
        break;
    }
    if (weapon_row == 0) {
        PC_HOOK(shot_moves, actor);
        if (D_800C1B93[0] == 0) {
            if (*(s32 *)(actor + 0x198) != 0) { /* PS1-layout */
                *(s32 *)(actor + 0x198) = 0; /* PS1-layout */
                *(s16 *)(actor + 0x44) = -0x300; /* PS1-layout */
            } else {
                *(s16 *)(actor + 0x44) += 0x80; /* PS1-layout */
                if (*(s16 *)(actor + 0x44) > 0) { /* PS1-layout */
                    *(s16 *)(actor + 0x44) = 0; /* PS1-layout */
                }
            }
            Actor_move_local(actor, *(s16 *)(actor + 0x44), 0, 0); /* PS1-layout */
        } else {
            *(s16 *)(actor + 0x44) = 0; /* PS1-layout */
        }
    }
}


/* Tests the normal or special weapon mode bits at +0x174 and the
 * weapon action latch at +0x177. The actor mode step waits for both
 * to clear before replacing a secondary animation with a primary one. */
s32 Actor_has_weapon_action(s8 *actor) {
    if ((((PL_WORK *)actor)->f174 & 0xC0) || actor[0x177]) { /* PS1-layout: byte view of a player record (+0x177) */
        return 1;
    }
    return 0;
}

extern u32 Game_zenny[]; /* inside Game_work (+0x1C) */ /* extent unknown; incomplete array preserves absolute addressing */
/* Returns -1 when the Zenny (Game_work + 0x1C) are fewer than the amount -`delta` (`delta` is a negative change), else 0: whether that payment cannot be made. */
s32 Game_zenny_cannot_pay(s32 delta) {
    return -(Game_zenny[0] < (u32)-delta);
}

extern s32 Game_zenny_spent_0[], Game_zenny_spent_1[]; /* inside Game_work (+0x20, +0x24) */
/* Adds amount to the Zenny (Game_work + 0x1C) when mode is 0 and nothing else is done for any other mode. A gain (amount above 0) caps the Zenny at 999,999. A cost (amount 0 or below) wraps the unsigned
 * Zenny, and one that came out above 999,999 (a payment of more than the Zenny held) sets them to 0; the cost is also added up in the spend counter Game_work + 0x20 (which 0) or + 0x24 (which not 0): the counters
 * count the Zenny spent. The result is a scratch value (the declaration in gamehelpers.h says why it is s32). */
s32 Game_zenny_add(s32 amount, s32 mode, s32 which) {
    if (mode == 0) {
        if (amount > 0) {
            Game_zenny[0] += amount;
            if (Game_zenny[0] > 999999) {
                Game_zenny[0] = 999999;
            }
        } else {
            Game_zenny[0] += amount;
            if (Game_zenny[0] > 999999) {
                Game_zenny[0] = 0;
            }
            if (which != 0) {
                Game_zenny_spent_1[0] = Zenny_spent_sub(Game_zenny_spent_1[0], amount);
            } else {
                Game_zenny_spent_0[0] = Zenny_spent_sub(Game_zenny_spent_0[0], amount);
            }
        }
    }
}

extern s32 Game_life_lost_total[]; /* inside Game_work (+0x4C) */

/* Adds an amount to the selected player's life and caps the signed result
 * at that player's maximum. The HUD reads slot 0's life at the same offset.
 * A negative amount in slot 0 also increases the running loss total. */
void Player_change_life(s32 amount, s32 player_slot) {
    PL_WORK *player = (PL_WORK *)(Player_work + player_slot * 0x5F4); /* PS1-layout: the player records are 0x5F4 apart */
    u32 life = (u16)player->life + amount;
    s16 max_life; /* Keep the signed cap for the halfword store. Widening changes 13 linked lines. */

    player->life = life;
    max_life = player->life_max;
    if ((s16)life > max_life) {
        player->life = max_life;
    }
    if (amount < 0 && player_slot == 0) {
        Game_life_lost_total[0] -= amount;
    }
}

/* The head of a weapon-object slot (the ground kick and the homing projectile), as this file's handlers read it. Readers:
 * f03 Projectile_init_homing, Projectile_step_homing; f08 Weapon_kick_dispatch, Weapon_kick_step, Projectile_dispatch_homing,
 * Projectile_init_homing; f0B Weapon_kick_step, Projectile_step_homing; f0C Weapon_kick_step, Weapon_kick_finish; f0D
 * Projectile_init_homing, Projectile_step_homing; pos Weapon_kick_queue_contact, Projectile_init_homing, Projectile_step_homing;
 * pos32 Projectile_init_homing, Projectile_step_homing; fBC and fC0 Projectile_init_homing, Projectile_step_homing. */
typedef struct {
    u8 pad00[3];
    u8 f03;         /* 0x03, the tracked target's kind: 0x80 and above while a target is tracked */
    u8 pad04[4];
    u8 phase;         /* 0x08, the phase: the index into the handler table */
    u8 pad09[2];
    u8 frame_count;         /* 0x0B, a frame counter (the kick counts it down, the projectile up) */
    u8 target_id;         /* 0x0C, a near-object ID (Nearobj_lookup_id's argument) */
    s8 near_slot;         /* 0x0D, the near-object mask slot (lb) */
    u8 pad0E[6];
    StgPos pos;     /* 0x14, the position */
    StgPos32 pos32; /* 0x1C, the position as words */
    u8 pad2C[0x90];
    s32 fBC;        /* 0xBC, the tracked target's position as two words (both zero: no position) */
    s32 fC0;        /* 0xC0 */
} WeaponObj;
PS1_LAYOUT(WeaponObj, 0xC4);

extern u32 Weapon_kick_phase_handlers[]; /* PS1 code addresses */

/* The first entry in the linked weapon-object table dispatches the kick.
 * Byte 8 selects setup, contact tracking or cleanup. */
void Weapon_kick_dispatch(u8 *kick) {
    PS1_FN(ObjFn, Weapon_kick_phase_handlers[((WeaponObj *)kick)->phase])(kick);
}

/* Starts the ground kick in dispatch state 0. Clears the near-object flags
 * and hit fields, starts an 11-frame countdown and selects the owner's side
 * position. Advances to Weapon_kick_step, queues contact and starts sound 0x96. */
/* FAKEMATCH(frame-pad, edited body): frame_gap[6] reserves sp+0x10..0x27; the only sibling with that slot, Actor_action_aim_target, is in another file (refused 2026-11-07) */
void Weapon_kick_init(u8 *rec) {
    u8 *near_obj;
    s32 frame_gap[6]; /* unused: the original's sp+0x10..0x27 slot */

    /* PS1-layout: rec bytes +8/+B/+C/+D/+E, halfword +1A, words +78/+C4/+C8,
     * positions +14/+2C; near_obj word +198 and positions +400/+418. */
    rec[0xE] = *(u16 *)(rec + 0x1A);
    near_obj = Nearobj_lookup_id(rec[0xC]);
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
    Sound_queue_command_at(0x96, (StgPos *)(rec + 0x14));
}

/* Tracks the target during the kick and expires when the countdown reaches zero.
 * A hit spawns the hit effect, marks the target and advances to cleanup.
 * On frames without a hit, queues the current contact. The original looks up the target twice. */
void Weapon_kick_step(u8 *kick) {
    u8 *target = Nearobj_lookup_id(((WeaponObj *)kick)->target_id);
    u8 *position_source = Nearobj_lookup_id(((WeaponObj *)kick)->target_id);

    *(StgPos *)(kick + 0x2C) = *(StgPos *)(position_source + 0x14); /* PS1-layout */
    ((WeaponObj *)kick)->frame_count -= 1;
    if (((WeaponObj *)kick)->frame_count == 0) {
        Pool_defer_child_effect_free(kick);
        return;
    }
    if (Contact_probe_and_damage(kick, 0) != 0) {
        Weapon_kick_spawn_hit_effect(kick);
        ((WeaponObj *)kick)->phase += 1;
        *(s32 *)(target + 0x198) = 1; /* PS1-layout */
        return;
    }
    Weapon_kick_queue_contact(kick);
}

/* Kick state 2 clears the target's hit marker and releases the kick record. */
void Weapon_kick_finish(u8 *kick) {
    u8 *target = Nearobj_lookup_id(((WeaponObj *)kick)->target_id);

    *(s32 *)(target + 0x198) = 0; /* PS1-layout */
    Pool_defer_child_effect_free(kick);
}

/* Queues the ground kick's contact at setup and on frames without a hit.
 * Passes the target's selected position (+0x400 or +0x418) and the previous position
 * to the queue, then saves the current position. Class 0x4000 is used for target ID zero. */
/* Codegen: keep the calls in both position branches so cc1 duplicates the ID test. */
/* PS1-layout: effect positions +0x14/+0x2C, tag at +1 and contact words at +0xC4. */
#define QUEUE_CALL(d) Nearobj_append_pair((u8 *)(kick + 0x14), 0x20, kick + 0x2C, 0x20, 0x200, d, kick[1], kick + 0xC4, 0x28000008, 0, 0x80)
void Weapon_kick_queue_contact(u8 *kick) {
    /* PS1-layout: effect ID +0xC, side +0xE and positions +0x14/+0x2C, target positions +0x400/+0x418. */
    s32 target_id = *(s8 *)(kick + 0xC);
    u8 *target = Nearobj_lookup_id(target_id & 0xFF);

    /* PS1-layout: selected side +0xE and current contact position +0x14. */
    if (*(s8 *)(kick + 0xE) != 0) {
        ((WeaponObj *)kick)->pos = *(StgPos *)(target + 0x400); /* PS1-layout */
        if (target_id != 0) {
            QUEUE_CALL(0x6000);
        } else {
            QUEUE_CALL(0x4000);
        }
    } else {
        /* PS1-layout: current contact position +0x14, target's alternate position +0x418. */
        ((WeaponObj *)kick)->pos = *(StgPos *)(target + 0x418);
        if (target_id != 0) {
            QUEUE_CALL(0x6000);
        } else {
            QUEUE_CALL(0x4000);
        }
    }
    /* PS1-layout: retain the current contact position +0x14 at +0x2C. */
    *(StgPos *)(kick + 0x2C) = ((WeaponObj *)kick)->pos;
}
#undef QUEUE_CALL

u8 *Pool_take_small_effect(void);

/* Allocates a live kind 0x84 effect at the kick's position.
 * Leaves the pool unchanged when it has no free slot. */
void Weapon_kick_spawn_hit_effect(u8 *kick) {
    u8 *effect = Pool_take_small_effect();

    if (effect != NULL) {
        effect[0] = 1; /* PS1-layout */
        ((ObjHdr *)effect)->kind = 0x84;
        effect[3] = 0; /* PS1-layout */
        *(u16 *)(effect + 0x1C) = *(u16 *)(kick + 0x14); /* PS1-layout */
        *(u16 *)(effect + 0x1E) = *(u16 *)(kick + 0x16); /* PS1-layout */
        *(u16 *)(effect + 0x20) = *(u16 *)(kick + 0x18); /* PS1-layout */
    }
}

extern u32 Projectile_homing_handlers[]; /* PS1 code addresses */
void Hit_queue_target(u8 *rec);

/* Dispatch the homing projectile by phase. The phase table selects its
 * setup or moving collision step. Then update contact for the record. */
void Projectile_dispatch_homing(u8 *projectile) {
    PS1_FN(ObjFn, Projectile_homing_handlers[((WeaponObj *)projectile)->phase])(projectile);
    Hit_queue_target(projectile);
}

extern u8 Projectile_homing_radius_table[], Projectile_homing_speed_table[];
extern u32 Projectile_homing_texture_words[];
extern u8 Projectile_homing_contact_bounds[];
void Projectile_homing_setup_nop(u8 *projectile, MATRIX *launch_rotation);
void Projectile_queue_homing_contact(u8 *);

/* Set up the homing projectile before its first steering step.
 * Turn the forward vector by the launch angles and scale it by weapon speed.
 * Copy the spawn position and select the textured quad's color and frame.
 * Update near-object tracking, queue contact and play the launch sound. */
void Projectile_init_homing(u8 *projectile) {
    SVECTOR launch_vector;
    VECTOR rotated_axis;
    MATRIX launch_rotation;
    s32 speed;
    u32 spawn_y, spawn_z, spawn_x;

    /* PS1-layout: flags +0, contact results +0xC4/+0xC8, contact bounds address +0x78. */
    projectile[0] |= 0x2A;
    ((ObjHdr *)projectile)->mask |= 0x20;
    Hud_row1_reset_refill_counter();
    *(s32 *)(projectile + 0xC4) = 0;
    *(s32 *)(projectile + 0xC8) = 0;
    *(u32 *)(projectile + 0x78) = PS1_A(Projectile_homing_contact_bounds);
    launch_vector.vx = Camera_get_shot_pitch();
    launch_vector.vy = *(u16 *)(projectile + 0x64) & 0xFFF; /* PS1-layout: launch yaw. */
    launch_vector.vz = 0;
    RotMatrixYXZ(&launch_vector, &launch_rotation);
    launch_vector.vx = 0;
    launch_vector.vy = 0;
    launch_vector.vz = -0x1000;
    ApplyMatrix(&launch_rotation, &launch_vector, &rotated_axis);
    launch_vector.vy = rotated_axis.vy;
    launch_vector.vx = rotated_axis.vx;
    launch_vector.vz = rotated_axis.vz;
    speed = Projectile_homing_speed_table[((PL_WORK *)Player_work)->f4F4.f4FE];
    /* PS1-layout: the three launch velocity halfwords at +0x44/+0x46/+0x48. */
    *(s16 *)(projectile + 0x44) = (launch_vector.vx * speed) >> 4;
    *(s16 *)(projectile + 0x46) = (launch_vector.vy * speed) >> 4;
    *(s16 *)(projectile + 0x48) = (launch_vector.vz * speed) >> 4;
    /* PS1-layout: the full steering vector at +0xA4 includes its pad.
     * Math_steer_direction reads the three components of this vector.
     * The homing step may replace the full vector and nothing uses +0xAA. */
    PS1_RESIDUE(launch_vector.pad);
    *(SVECTOR *)(projectile + 0xA4) = launch_vector;
    *(s16 *)(projectile + 0x4C) = 0;
    *(s16 *)(projectile + 0x4E) = 0;
    *(s16 *)(projectile + 0x50) = 0;
    *(u32 *)(projectile + 0x88) = 0x3D48002E;
    spawn_y = *(u16 *)(projectile + 0x22);
    spawn_z = *(u16 *)(projectile + 0x26);
    /* Select the render word using the same level as the contact radius. */
    *(u32 *)(projectile + 0x88) = Projectile_homing_texture_words[((PL_WORK *)Player_work)->f4F4.f4FC];
    spawn_x = *(u16 *)(projectile + 0x1E);
    *(u32 *)(projectile + 0x8C) = 0x2E808080;
    *(u16 *)(projectile + 0x16) = spawn_y;
    *(u16 *)(projectile + 0x92) = spawn_y;
    *(u16 *)(projectile + 0x18) = spawn_z;
    *(u16 *)(projectile + 0x94) = spawn_z;
    *(u16 *)(projectile + 0x14) = spawn_x;
    *(u16 *)(projectile + 0x90) = spawn_x;
    *(StgPos32 *)(projectile + 0x34) = ((WeaponObj *)projectile)->pos32; /* PS1-layout */
    *(StgPos *)(projectile + 0x2C) = ((WeaponObj *)projectile)->pos; /* PS1-layout */
    projectile[0x96] = 0xC0;
    projectile[0x97] = 0x60;
    *(s16 *)(projectile + 0x98) = Projectile_homing_radius_table[((PL_WORK *)Player_work)->f4F4.f4FC]; /* PS1-layout: halfword 0x98 of the record */
    *(s16 *)(projectile + 0x7C) = 0;
    ((WeaponObj *)projectile)->frame_count = 0;
    Projectile_homing_setup_nop(projectile, &launch_rotation);
    projectile[9] = 0; /* PS1-layout */
    ((WeaponObj *)projectile)->phase += 1;
    /* PS1-layout: byte +0xA selects the current and previous render flags at +0x1A/+0x32. */
    if (projectile[0xA] != 0) {
        *(u16 *)(projectile + 0x1A) = 0x6208;
        *(u16 *)(projectile + 0x32) = 0x6208;
    } else {
        *(u16 *)(projectile + 0x1A) = 0x4208;
        *(u16 *)(projectile + 0x32) = 0x4208;
    }
    /* A tracked target without a position: release its mask slot and clear its kind. */
    if (((WeaponObj *)projectile)->f03 >= 0x80 && (((WeaponObj *)projectile)->fBC | ((WeaponObj *)projectile)->fC0) == 0) {
        Nearobj_mask_clear(((WeaponObj *)projectile)->near_slot);
        ((WeaponObj *)projectile)->f03 = 0;
    }
    Projectile_queue_homing_contact(projectile);
    Sound_queue_command_at(0x9A, (StgPos *)(projectile + 0x14)); /* PS1-layout: launch position. */
}

extern s8 Player_homing_speed_index[]; /* not $gp in the asm: size over 32 or unsized */
void Projectile_spawn_homing_end_effect(u8 *projectile, s32 variant);

/* Homing phase 1. Retires on collision or when the frame limit expires.
 * Steers toward the tracked target with Math_steer_direction, integrates the velocity into the
 * fixed-point position and refreshes the collision probes. */
void Projectile_step_homing(u8 *rec) {
    SVECTOR a;
    SVECTOR b;
    VECTOR d;
    s32 r;
    s32 k;

    r = Contact_probe_and_damage(rec, 0);
    if (r != 0 || *(s16 *)(rec + 0x7C) != 0) {
        if (r == 0x7FFF) {
            Projectile_spawn_homing_end_effect(rec, 0);
        } else {
            Projectile_spawn_homing_end_effect(rec, 1);
        }
        Pool_defer_child_effect_free(rec);
        if (((WeaponObj *)rec)->f03 >= 0x80) {
            Nearobj_mask_clear(((WeaponObj *)rec)->near_slot);
        }
        return;
    }
    *(StgPos32 *)(rec + 0x34) = ((WeaponObj *)rec)->pos32; /* PS1-layout */
    *(StgPos *)(rec + 0x2C) = ((WeaponObj *)rec)->pos; /* PS1-layout */
    if (((WeaponObj *)rec)->frame_count++ < Weapon_get_slot_range(Player_work, 1)) { /* the shot's frame count */
        if (((WeaponObj *)rec)->f03 >= 0x80) {
            if ((((WeaponObj *)rec)->fBC | ((WeaponObj *)rec)->fC0) != 0) {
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
                if (((WeaponObj *)rec)->frame_count < 4) {
                    Math_steer_direction(&a, &b, (SVECTOR *)(rec + 0xA4), 0x424, 0x0F746EA4); /* PS1-layout */
                } else if (((WeaponObj *)rec)->frame_count < 9) {
                    Math_steer_direction(&a, &b, (SVECTOR *)(rec + 0xA4), 0x8F, 0x0FFD813C); /* PS1-layout */
                } else {
                    Math_steer_direction(&a, &b, (SVECTOR *)(rec + 0xA4), 0x47, 0x0FFF604C); /* PS1-layout */
                    Nearobj_mask_clear(((WeaponObj *)rec)->near_slot);
                    ((WeaponObj *)rec)->f03 = 0;
                }
                /* PS1-layout: copy the full steering vector from Math_steer_direction to +0xA4.
                 * Its pad goes to +0xAA, which no steering, motion or collision consumer reads. */
                *(SVECTOR *)(rec + 0xA4) = a;
                k = Projectile_homing_speed_table[Player_homing_speed_index[0]];
                *(s16 *)(rec + 0x44) = (a.vx * k) >> 4;
                *(s16 *)(rec + 0x46) = (a.vy * k) >> 4;
                *(s16 *)(rec + 0x48) = (a.vz * k) >> 4;
            } else {
                Nearobj_mask_clear(((WeaponObj *)rec)->near_slot);
                ((WeaponObj *)rec)->f03 = 0;
            }
        }
        /* PS1-layout: the 32-bit position wraps when adding the
         * scaled velocity halfwords from +0x44/+0x46/+0x48. */
        *(s32 *)(rec + 0x1C) = (u32)*(s32 *)(rec + 0x1C) + 256 * (s32)*(s16 *)(rec + 0x44);
        *(s32 *)(rec + 0x20) = (u32)*(s32 *)(rec + 0x20) + 256 * (s32)*(s16 *)(rec + 0x46);
        *(s32 *)(rec + 0x24) = (u32)*(s32 *)(rec + 0x24) + 256 * (s32)*(s16 *)(rec + 0x48);
        *(u16 *)(rec + 0x90) = *(u16 *)(rec + 0x14) = *(u16 *)(rec + 0x1E);
        *(u16 *)(rec + 0x92) = *(u16 *)(rec + 0x16) = *(u16 *)(rec + 0x22);
        *(u16 *)(rec + 0x94) = *(u16 *)(rec + 0x18) = *(u16 *)(rec + 0x26);
        *(u16 *)(rec + 0x9A) += 5;
    } else {
        Pool_defer_child_effect_free(rec);
        if (((WeaponObj *)rec)->f03 >= 0x80) {
            Nearobj_mask_clear(((WeaponObj *)rec)->near_slot);
        }
        return;
    }
    Projectile_queue_homing_contact(rec);
}

/* Homing projectile setup passes the projectile and its launch rotation.
 * This hook returns immediately without using either argument. */
void Projectile_homing_setup_nop(u8 *projectile, MATRIX *launch_rotation) {
}

/* Starts the kind-0x82 effect in a 0x48-byte slot at the homing
 * projectile's position when it hits or receives a stop flag.
 * The caller selects variant 0 for hit result 0x7FFF, or 1 otherwise. */
void Projectile_spawn_homing_end_effect(u8 *projectile, s32 variant) {
    u8 *effect = Pool_take_small_effect();

    if (effect != 0) {
        /* PS1-layout: effect flag/phase +0/+3, variant +0xC and position +0x1C..+0x20 from projectile +0x14..+0x18. */
        effect[0] = 9;
        ((ObjHdr *)effect)->kind = 0x82;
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
void Projectile_queue_homing_contact(u8 *projectile) {
    /* PS1-layout: projectile radius at +0x98. */
    s32 radius = *(u16 *)(projectile + 0x98);
    s32 hit_value = Weapon_get_slot_hit_value(Player_work, 1);

    if (*(s8 *)(projectile + 0xC) != 0) { /* PS1-layout: variant byte. */
        /* PS1-layout: positions +0x14/+0x2C and hit result area +0xC4. */
        Nearobj_append_pair(projectile + 0x14, radius, projectile + 0x2C, radius, 0x200, 0x6000, ((ObjHdr *)projectile)->pool_id, projectile + 0xC4, hit_value | 0x08000000, 0, 0x80);
    } else {
        /* PS1-layout: positions +0x14/+0x2C and hit result area +0xC4. */
        Nearobj_append_pair(projectile + 0x14, radius, projectile + 0x2C, radius, 0x200, 0x4000, ((ObjHdr *)projectile)->pool_id, projectile + 0xC4, hit_value | 0x08000000, 0, 0x80);
    }
}
