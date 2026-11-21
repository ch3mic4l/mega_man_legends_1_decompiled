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
extern u8 D_800C1B76;
extern u8 D_800C1B77;
extern s32 D_800987E0;
extern s32 D_800C1B38[], D_800C1B3C[], D_800C1B40[], D_800C1B44[];
s32 Game_zenny_add(s32 amount, s32 mode, s32 which);
s32 func_8004327C(s32 cost);
void func_8005C224(s32 value);

/* Handle contribution choices, payment amounts and dialogue exit. * Update the selected project's counter and deduct the payment in zenny. */
void Stg_city_hall_step_contribution_dialogue(StgRec *actor) {
    u32 choice;
    s32 amount;
    s32 project_total; /* the counter goes through a local: a plain `counter += amt` puts the pointer and the value in swapped registers (15 lines differ) */

    switch (actor->f09) {
    case 0:
        if ((s32)D_80098A58 >= 0) {
            choice = D_80098A58 & 0xFF; /* the mask is needed: without it 68 lines differ and the function shrinks from 1472 to 1468 bytes */
            if (choice == 1) {
                func_80053A08(0, 0x63);
                actor->f0E = 8;
                actor->f0D = 1;
                actor->f09 = 0xFF;
            } else if (choice == 0) {
                if (func_8004327C(-1) == -1) {
                    func_80053A08(0, 0x68);
                    actor->f0E = 8;
                    actor->f0D = 1;
                    actor->f09 = 0xFF;
                } else {
                    func_80053A08(0, 0x58);
                    actor->f0E = 8;
                    actor->f0D = 1;
                    actor->f09 = 1;
                }
            } else if (choice == 2) {
                func_8005C224(0x5DC);
                func_80053A08(0, 0x67);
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
                func_8005C224(0x1F4 - D_800C1B38[0]);
                break;
            case 1:
                func_8005C224(0xC8 - D_800C1B3C[0]);
                break;
            case 2:
                func_8005C224(0xFA - D_800C1B40[0]);
                break;
            case 3:
                func_8005C224(0xC8 - D_800C1B44[0]);
                break;
            case 4:
                func_8005C224(D_800C1B77 * 0xB4 - D_800C1B4C[0]);
                break;
            case 5:
                func_8005C224(D_800C1B76 * 0x96 - D_800C1B48[0]);
                break;
            case 6:
                actor->f09 = 0xFF;
                return;
            }
            func_80053A08(0, (u8)D_80098A58 + 0x6C);
            actor->f0E = 8;
            actor->f0D = 1;
            actor->f09 += 1 + D_80098A58;
        }
        break;
    case 2:
        if ((s32)D_80098A58 >= 0) {
            amount = D_800987E0;
            if (amount != 0) {
                project_total = D_800C1B38[0];
                project_total += amount;
                D_800C1B38[0] = project_total;
                Game_zenny_add(-amount, 0, 1);
                func_80053A08(0, 0x73);
            }
            actor->f09 = 0xFF;
            actor->f0E = 8;
            actor->f0D = 1;
        }
        break;
    case 3:
        if ((s32)D_80098A58 >= 0) {
            amount = D_800987E0;
            if (amount != 0) {
                project_total = D_800C1B3C[0];
                project_total += amount;
                D_800C1B3C[0] = project_total;
                Game_zenny_add(-amount, 0, 1);
                func_80053A08(0, 0x73);
            }
            actor->f09 = 0xFF;
            actor->f0E = 8;
            actor->f0D = 1;
        }
        break;
    case 4:
        if ((s32)D_80098A58 >= 0) {
            amount = D_800987E0;
            if (amount != 0) {
                project_total = D_800C1B40[0];
                project_total += amount;
                D_800C1B40[0] = project_total;
                Game_zenny_add(-amount, 0, 1);
                func_80053A08(0, 0x73);
            }
            actor->f09 = 0xFF;
            actor->f0E = 8;
            actor->f0D = 1;
        }
        break;
    case 5:
        if ((s32)D_80098A58 >= 0) {
            amount = D_800987E0;
            if (amount != 0) {
                project_total = D_800C1B44[0];
                project_total += amount;
                D_800C1B44[0] = project_total;
                Game_zenny_add(-amount, 0, 1);
                func_80053A08(0, 0x73);
            }
            actor->f09 = 0xFF;
            actor->f0E = 8;
            actor->f0D = 1;
        }
        break;
    case 6:
        if ((s32)D_80098A58 >= 0) {
            amount = D_800987E0;
            if (amount != 0) {
                project_total = D_800C1B4C[0];
                project_total += amount;
                D_800C1B4C[0] = project_total;
                Game_zenny_add(-amount, 0, 1);
                func_80053A08(0, 0x73);
            }
            actor->f09 = 0xFF;
            actor->f0E = 8;
            actor->f0D = 1;
        }
        break;
    case 7:
        if ((s32)D_80098A58 >= 0) {
            amount = D_800987E0;
            if (amount != 0) {
                project_total = D_800C1B48[0];
                project_total += amount;
                D_800C1B48[0] = project_total;
                Game_zenny_add(-amount, 0, 1);
                func_80053A08(0, 0x73);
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
                func_80053A08(0, 0x62);
                actor->f0E = 8;
                actor->f0D = 1;
                actor->f09 = 0xFF;
                break;
            case 1:
                func_80053A08(0, 0x63);
                actor->f0E = 8;
                actor->f0D = 1;
                actor->f09 = 0xFF;
                break;
            case 2:
                func_8005C224(0x5DC);
                func_80053A08(0, 0x67);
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
                func_80053A08(0, 0x6A);
                actor->f0E = 8;
                actor->f0D = 1;
                actor->f09 = 0xFF;
            } else if (func_8004327C(-0x5DC) == -1) {
                func_80053A08(0, 0x68);
                actor->f0E = 8;
                actor->f0D = 1;
                actor->f09 = 0xFF;
            } else {
                func_80053A08(0, 0x69);
                actor->f0E = 8;
                actor->f0D = 1;
                Game_zenny_add(-0x5DC, 0, 1);
                func_8001DA8C(0x233);
                actor->f09 = 0xFF;
            }
        }
        break;
    case 10:
        if ((s32)D_80098A58 >= 0) {
            switch (D_80098A58 & 0xFF) {
            case 0:
                if (func_8004327C(-1) == -1) {
                    func_80053A08(0, 0x68);
                    actor->f0E = 8;
                    actor->f0D = 1;
                    actor->f09 = 0xFF;
                } else {
                    func_80053A08(0, 0x58);
                    actor->f0E = 8;
                    actor->f0D = 1;
                    actor->f09 = 1;
                }
                break;
            case 1:
                func_80053A08(0, 0x57);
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
        func_80032488(actor);
        return;
    }
    func_800322A8((u8 *)actor, (s8)actor->f0E, 0);
    actor->f0D = 0;
}

/* Align the actor and wait until the camera is ready. * Clear the project flags before entering the contribution dialogue. */
void Stg_city_hall_begin_contribution_dialogue(StgRec *actor) {
    PL_WORK *player;
    s16 turn;

    turn = func_80031D5C(actor->f5E, actor->f56, actor->f64);
    actor->f56 = (s16)(((u16)actor->f56 + turn) & 0xFFF);
    player = (PL_WORK *)D_800B51B0;
    if ((((u32)turn << 0x10) == 0) && (func_8003A13C() == 0)) {
        func_800322A8((u8 *)actor, 0, 0);
        actor->f0B = 0;
        D_800B526D &= 0x7F;
        player->f00 |= 2;
        func_8001DCD0(0x23D);
        func_8001DCD0(0x23E);
        func_8001DCD0(0x23F);
        func_8001DCD0(0x240);
        func_8001DCD0(0x241);
        func_8001DCD0(0x242);
        actor->f08 = 1;
        return;
    }
    func_80032488(actor);
}

s32 func_8003B2D4(s32 arg0, s32 arg1);

/* Flag projects still available for contributions. * Return 1 if a project can accept a contribution. */
s32 Stg_city_hall_flag_contribution_options(void) {
    s32 has_option = 0;

    if (func_8003B2D4(6, 0x205) != 3) {
        if (D_800C1B38[0] != 0x1F4) {
            has_option = 1;
            func_8001DA8C(0x23DU);
        }
    }
    if (func_8003B2D4(6, 0xFC) != 3) {
        if (D_800C1B3C[0] != 0xC8) {
            has_option = 1;
            func_8001DA8C(0x23EU);
        }
    }
    if (func_8003B2D4(6, 0x120) != 3) {
        if (D_800C1B40[0] != 0xFA) {
            has_option = 1;
            func_8001DA8C(0x23FU);
        }
    }
    if ((func_8003B2D4(5, 0x26) != 3) && (D_800C1B44[0] != 0xC8)) {
        has_option = 1;
        func_8001DA8C(0x240U);
    }
    if (D_800C1B4C[0] != (D_800C1B77 * 0xB4)) {
        has_option = 1;
        func_8001DA8C(0x241U);
    }
    if (D_800C1B48[0] != (D_800C1B76 * 0x96)) {
        has_option = 1;
        func_8001DA8C(0x242U);
    }
    return has_option;
}

extern u32 D_801251F0[];

/* A per-frame handler of the record: saves the position, the fixed-point position and the rotation (pos2, fix2, rot2), runs the step the state byte f03 picks from
 * D_801251F0, then starts the animation the byte fAC names when it changed from fAD, else steps it, and, when f00 has bit 2, calls func_8002C8CC with the radius 0x30 (and 0x200). */
void func_8010ECE8(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    u8 anim; /* a u8 local: the field fAC itself is loaded signed */

    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    PS1_FN(StgFn, D_801251F0[rec->f03])(rec);
    anim = rec->fAC;
    if (rec->fAD != anim) {
        func_800322A8((u8 *)rec, anim, 0);
    } else {
        func_80032488(rec);
    }
    if (rec->f00 & 2) {
        func_8002C8CC((u8 *)rec, 0x30, 0x200, 0);
    }
    rec->fAD = rec->fAC;
}

/* At mode f08 (+0x08) == 0: func_8010EF94(record) and next mode. */
void func_8010EDEC(StgRec *r) {
    if (r->f08 == 0) {
        func_8010EF94(r);
        r->f08 = r->f08 + 1;
    }
}
