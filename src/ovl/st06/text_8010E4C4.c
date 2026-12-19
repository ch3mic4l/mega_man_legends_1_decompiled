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
extern u8 Game_downtown_unit_count;
extern u8 Game_city_hall_unit_count;
extern s32 Moji_entered_number;
extern s32 Game_project_total_0[], Game_project_total_1[], Game_project_total_2[], Game_project_total_3[];
s32 Game_zenny_add(s32 amount, s32 mode, s32 which);
s32 Game_zenny_cannot_pay(s32 cost);
void Moji_set_price(s32 value);

/* Switch on f09; each case acts only when (s32)D_80098A58 >= 0, and its choice is the low byte of
 * D_80098A58. Every Moji_start_stage_message(0, n) call below is paired with f0E = 8 and f0D = 1. Case 0 -
 * choice 1 gives message 0x63, f09 = 0xFF; choice 0 gives 0x68 and f09 = 0xFF when
 * Game_zenny_cannot_pay(-1) is -1, else 0x58 and f09 = 1; choice 2 calls Moji_set_price(0x5DC), gives 0x67
 * and f09 = 9. Case 1 - choices 0-5 call Moji_set_price with a constant (for 4 and 5 a byte global
 * times 0xB4 / 0x96) minus one of the counters Game_project_total_0, 3C, 40, 44, 4C, 48; choice 6 sets f09 =
 * 0xFF and returns; otherwise message choice + 0x6C and f09 += 1 + D_80098A58. Cases 2-7 - when
 * Moji_entered_number is nonzero, add it to one of those six counters, Game_zenny_add(-amt, 0, 1) and
 * message 0x73; then f09 = 0xFF, f0E = 8, f0D = 1 regardless. Case 8 - choice 0 message 0x62, 1
 * message 0x63 (both f09 = 0xFF), 2 as case 0 choice 2. Case 9 - a nonzero choice gives message
 * 0x6A and f09 = 0xFF; else 0x68 and f09 = 0xFF when Game_zenny_cannot_pay(-0x5DC) is -1, else message
 * 0x69, Game_zenny_add(-0x5DC, 0, 1), Sce_flag_set(0x233) and f09 = 0xFF. Case 10 - choice 0 as
 * case 0 choice 0, choice 1 message 0x57 and f09 = 0xFF. Case 0xFF -
 * Camera_move_end_scene_restore(), f0E = 1, f0D = 1, f08 += 1. */
/* Handle contribution choices, payment amounts and dialogue exit.
 * Update the selected project's counter and deduct the payment in zenny. */
void Stg_city_hall_step_contribution_dialogue(StgRec *actor) {
    u32 choice;
    s32 amount;
    s32 project_total; /* the counter goes through a local: a plain `counter += amt` puts the pointer and the value in swapped registers (15 lines differ) */

    switch (actor->f09) {
    case 0:
        if ((s32)D_80098A58 >= 0) {
            choice = D_80098A58 & 0xFF; /* the mask is needed: without it 68 lines differ and the function shrinks from 1472 to 1468 bytes */
            if (choice == 1) {
                Moji_start_stage_message(0, 0x63);
                actor->f0E = 8;
                actor->f0D = 1;
                actor->f09 = 0xFF;
            } else if (choice == 0) {
                if (Game_zenny_cannot_pay(-1) == -1) {
                    Moji_start_stage_message(0, 0x68);
                    actor->f0E = 8;
                    actor->f0D = 1;
                    actor->f09 = 0xFF;
                } else {
                    Moji_start_stage_message(0, 0x58);
                    actor->f0E = 8;
                    actor->f0D = 1;
                    actor->f09 = 1;
                }
            } else if (choice == 2) {
                Moji_set_price(0x5DC);
                Moji_start_stage_message(0, 0x67);
                actor->f0E = 8;
                actor->f0D = 1;
                actor->f09 = 9;
            }
        }
        break;
    case 1:
        if ((s32)D_80098A58 >= 0) {
            switch (D_80098A58 & 0xFF) {
            case 0:
                Moji_set_price(0x1F4 - Game_project_total_0[0]);
                break;
            case 1:
                Moji_set_price(0xC8 - Game_project_total_1[0]);
                break;
            case 2:
                Moji_set_price(0xFA - Game_project_total_2[0]);
                break;
            case 3:
                Moji_set_price(0xC8 - Game_project_total_3[0]);
                break;
            case 4:
                Moji_set_price(Game_city_hall_unit_count * 0xB4 - Game_project_total_4[0]);
                break;
            case 5:
                Moji_set_price(Game_downtown_unit_count * 0x96 - Game_project_total_5[0]);
                break;
            case 6:
                actor->f09 = 0xFF;
                return;
            }
            Moji_start_stage_message(0, (u8)D_80098A58 + 0x6C);
            actor->f0E = 8;
            actor->f0D = 1;
            actor->f09 += 1 + D_80098A58;
        }
        break;
    case 2:
        if ((s32)D_80098A58 >= 0) {
            amount = Moji_entered_number;
            if (amount != 0) {
                project_total = Game_project_total_0[0];
                project_total += amount;
                Game_project_total_0[0] = project_total;
                Game_zenny_add(-amount, 0, 1);
                Moji_start_stage_message(0, 0x73);
            }
            actor->f09 = 0xFF;
            actor->f0E = 8;
            actor->f0D = 1;
        }
        break;
    case 3:
        if ((s32)D_80098A58 >= 0) {
            amount = Moji_entered_number;
            if (amount != 0) {
                project_total = Game_project_total_1[0];
                project_total += amount;
                Game_project_total_1[0] = project_total;
                Game_zenny_add(-amount, 0, 1);
                Moji_start_stage_message(0, 0x73);
            }
            actor->f09 = 0xFF;
            actor->f0E = 8;
            actor->f0D = 1;
        }
        break;
    case 4:
        if ((s32)D_80098A58 >= 0) {
            amount = Moji_entered_number;
            if (amount != 0) {
                project_total = Game_project_total_2[0];
                project_total += amount;
                Game_project_total_2[0] = project_total;
                Game_zenny_add(-amount, 0, 1);
                Moji_start_stage_message(0, 0x73);
            }
            actor->f09 = 0xFF;
            actor->f0E = 8;
            actor->f0D = 1;
        }
        break;
    case 5:
        if ((s32)D_80098A58 >= 0) {
            amount = Moji_entered_number;
            if (amount != 0) {
                project_total = Game_project_total_3[0];
                project_total += amount;
                Game_project_total_3[0] = project_total;
                Game_zenny_add(-amount, 0, 1);
                Moji_start_stage_message(0, 0x73);
            }
            actor->f09 = 0xFF;
            actor->f0E = 8;
            actor->f0D = 1;
        }
        break;
    case 6:
        if ((s32)D_80098A58 >= 0) {
            amount = Moji_entered_number;
            if (amount != 0) {
                project_total = Game_project_total_4[0];
                project_total += amount;
                Game_project_total_4[0] = project_total;
                Game_zenny_add(-amount, 0, 1);
                Moji_start_stage_message(0, 0x73);
            }
            actor->f09 = 0xFF;
            actor->f0E = 8;
            actor->f0D = 1;
        }
        break;
    case 7:
        if ((s32)D_80098A58 >= 0) {
            amount = Moji_entered_number;
            if (amount != 0) {
                project_total = Game_project_total_5[0];
                project_total += amount;
                Game_project_total_5[0] = project_total;
                Game_zenny_add(-amount, 0, 1);
                Moji_start_stage_message(0, 0x73);
            }
            actor->f09 = 0xFF;
            actor->f0E = 8;
            actor->f0D = 1;
        }
        break;
    case 8:
        if ((s32)D_80098A58 >= 0) {
            switch (D_80098A58 & 0xFF) {
            case 0:
                Moji_start_stage_message(0, 0x62);
                actor->f0E = 8;
                actor->f0D = 1;
                actor->f09 = 0xFF;
                break;
            case 1:
                Moji_start_stage_message(0, 0x63);
                actor->f0E = 8;
                actor->f0D = 1;
                actor->f09 = 0xFF;
                break;
            case 2:
                Moji_set_price(0x5DC);
                Moji_start_stage_message(0, 0x67);
                actor->f0E = 8;
                actor->f0D = 1;
                actor->f09 = 9;
                break;
            }
        }
        break;
    case 9:
        if ((s32)D_80098A58 >= 0) {
            if (D_80098A58 & 0xFF) {
                Moji_start_stage_message(0, 0x6A);
                actor->f0E = 8;
                actor->f0D = 1;
                actor->f09 = 0xFF;
            } else if (Game_zenny_cannot_pay(-0x5DC) == -1) {
                Moji_start_stage_message(0, 0x68);
                actor->f0E = 8;
                actor->f0D = 1;
                actor->f09 = 0xFF;
            } else {
                Moji_start_stage_message(0, 0x69);
                actor->f0E = 8;
                actor->f0D = 1;
                Game_zenny_add(-0x5DC, 0, 1);
                Sce_flag_set(0x233);
                actor->f09 = 0xFF;
            }
        }
        break;
    case 10:
        if ((s32)D_80098A58 >= 0) {
            switch (D_80098A58 & 0xFF) {
            case 0:
                if (Game_zenny_cannot_pay(-1) == -1) {
                    Moji_start_stage_message(0, 0x68);
                    actor->f0E = 8;
                    actor->f0D = 1;
                    actor->f09 = 0xFF;
                } else {
                    Moji_start_stage_message(0, 0x58);
                    actor->f0E = 8;
                    actor->f0D = 1;
                    actor->f09 = 1;
                }
                break;
            case 1:
                Moji_start_stage_message(0, 0x57);
                actor->f0E = 8;
                actor->f0D = 1;
                actor->f09 = 0xFF;
                break;
            }
        }
        break;
    case 0xFF:
        if ((s32)D_80098A58 >= 0) {
            Camera_move_end_scene_restore();
            actor->f0E = 1;
            actor->f0D = 1;
            actor->f08 = actor->f08 + 1;
        }
        break;
    }
    if (actor->f0D == 0) {
        Actor_anim_tick_b(actor);
        return;
    }
    Actor_anim_select_yaw_pose((u8 *)actor, (s8)actor->f0E, 0);
    actor->f0D = 0;
}

/* The last entry of the contribution talker's table St06_city_hall_contribution_dialogue_handlers (after St06_select_city_hall_contribution_dialogue and
 * Stg_city_hall_step_contribution_dialogue): ends the dialogue and gives control back.
 * Turns f56 (+0x56) by Bearing_step_toward_angle(f5E, f56, f64) (mask 0xFFF). When the turn is 0 and Camera_is_blending() is 0:
 * Actor_anim_select_yaw_pose(record, 0, 0), f0B = 0, clears mask 0x80 of D_800B526D, ORs 2 into the player's f00, Sce_flag_clear with 0x23D
 * to 0x242 and f08 = 1; otherwise Actor_anim_tick_b(record). */
void St06_end_city_hall_contribution_dialogue(StgRec *r) {
    PL_WORK *pl;
    s32 delta;

    delta = Bearing_step_toward_angle(r->prev_rot_y, r->f56, r->f64);
    r->f56 = ((u16)r->f56 + delta) & 0xFFF;
    pl = (PL_WORK *)Player_work;
    if ((((u32)delta << 0x10) == 0) && (Camera_is_blending() == 0)) {
        Actor_anim_select_yaw_pose((u8 *)r, 0, 0);
        r->f0B = 0;
        D_800B526D &= 0x7F;
        pl->f00 |= 2;
        Sce_flag_clear(0x23D);
        Sce_flag_clear(0x23E);
        Sce_flag_clear(0x23F);
        Sce_flag_clear(0x240);
        Sce_flag_clear(0x241);
        Sce_flag_clear(0x242);
        r->f08 = 1;
        return;
    }
    Actor_anim_tick_b(r);
}

s32 Stage_choice_get_for_stage(s32 arg0, s32 arg1);

/* Returns 1 when any of six checks fails, else 0. Each check that fails calls Sce_flag_set with its id: Stage_choice_get_for_stage(6, 0x205)
 * != 3 and Game_project_total_0[0] != 0x1F4 (0x23D); Stage_choice_get_for_stage(6, 0xFC) != 3 and Game_project_total_1[0] != 0xC8 (0x23E);
 * Stage_choice_get_for_stage(6, 0x120) != 3 and Game_project_total_2[0] != 0xFA (0x23F); Stage_choice_get_for_stage(5, 0x26) != 3 and Game_project_total_3[0] != 0xC8
 * (0x240); Game_project_total_4[0] != Game_city_hall_unit_count * 0xB4 (0x241); Game_project_total_5[0] != Game_downtown_unit_count * 0x96 (0x242). */
/* Flag projects still available for contributions.
 * Return 1 if a project can accept a contribution. */
s32 Stg_city_hall_flag_contribution_options(void) {
    s32 has_option = 0;

    if (Stage_choice_get_for_stage(6, 0x205) != 3) {
        if (Game_project_total_0[0] != 0x1F4) {
            has_option = 1;
            Sce_flag_set(0x23DU);
        }
    }
    if (Stage_choice_get_for_stage(6, 0xFC) != 3) {
        if (Game_project_total_1[0] != 0xC8) {
            has_option = 1;
            Sce_flag_set(0x23EU);
        }
    }
    if (Stage_choice_get_for_stage(6, 0x120) != 3) {
        if (Game_project_total_2[0] != 0xFA) {
            has_option = 1;
            Sce_flag_set(0x23FU);
        }
    }
    if ((Stage_choice_get_for_stage(5, 0x26) != 3) && (Game_project_total_3[0] != 0xC8)) {
        has_option = 1;
        Sce_flag_set(0x240U);
    }
    if (Game_project_total_4[0] != (Game_city_hall_unit_count * 0xB4)) {
        has_option = 1;
        Sce_flag_set(0x241U);
    }
    if (Game_project_total_5[0] != (Game_downtown_unit_count * 0x96)) {
        has_option = 1;
        Sce_flag_set(0x242U);
    }
    return has_option;
}

extern u32 St06_talk_npc_14_subtype_handlers[];

/* The per-frame handler of talk NPC 14: saves the position, the fixed-point position and the rotation (pos2, fix2, rot2), runs the
 * step the state byte f03 picks from St06_talk_npc_14_subtype_handlers (St06_talk_npc_14_init_mode, St06_step_talk_npc_message_14), then starts the
 * animation the byte fAC names when it changed from fAD, else steps it, and, when f00 has bit 2, calls Shadow_queue_actor with the
 * radius 0x30 (and 0x200). */
void St06_step_talk_npc_14(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    u8 anim; /* a u8 local: the field fAC itself is loaded signed */

    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    PS1_FN(StgFn, St06_talk_npc_14_subtype_handlers[rec->f03])(rec);
    anim = rec->anim_id;
    if (rec->prev_anim_id != anim) {
        Actor_anim_select_yaw_pose((u8 *)rec, anim, 0);
    } else {
        Actor_anim_tick_b(rec);
    }
    if (rec->f00 & 2) {
        Shadow_queue_actor((u8 *)rec, 0x30, 0x200, 0);
    }
    rec->prev_anim_id = rec->anim_id;
}

/* Slot 0 of the two-entry handler table St06_talk_npc_14_subtype_handlers (slot 1 is St06_step_talk_npc_message_14); St06_talk_npc_13_init_mode is the same function. */
/* At mode f08 (+0x08) == 0: St06_talk_npc_14_setup(record) and next mode. */
void St06_talk_npc_14_init_mode(StgRec *r) {
    if (r->f08 == 0) {
        St06_talk_npc_14_setup(r);
        r->f08 = r->f08 + 1;
    }
}
