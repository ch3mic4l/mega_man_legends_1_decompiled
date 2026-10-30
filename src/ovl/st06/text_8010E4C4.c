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

/* Switch on f09; each case acts only when (s32)D_80098A58 >= 0, and its choice is the low byte of
 * D_80098A58. Every func_80053A08(0, n) call below is paired with f0E = 8 and f0D = 1. Case 0 -
 * choice 1 gives message 0x63, f09 = 0xFF; choice 0 gives 0x68 and f09 = 0xFF when
 * func_8004327C(-1) is -1, else 0x58 and f09 = 1; choice 2 calls func_8005C224(0x5DC), gives 0x67
 * and f09 = 9. Case 1 - choices 0-5 call func_8005C224 with a constant (for 4 and 5 a byte global
 * times 0xB4 / 0x96) minus one of the counters D_800C1B38, 3C, 40, 44, 4C, 48; choice 6 sets f09 =
 * 0xFF and returns; otherwise message choice + 0x6C and f09 += 1 + D_80098A58. Cases 2-7 - when
 * D_800987E0 is nonzero, add it to one of those six counters, Game_zenny_add(-amt, 0, 1) and
 * message 0x73; then f09 = 0xFF, f0E = 8, f0D = 1 regardless. Case 8 - choice 0 message 0x62, 1
 * message 0x63 (both f09 = 0xFF), 2 as case 0 choice 2. Case 9 - a nonzero choice gives message
 * 0x6A and f09 = 0xFF; else 0x68 and f09 = 0xFF when func_8004327C(-0x5DC) is -1, else message
 * 0x69, Game_zenny_add(-0x5DC, 0, 1), func_8001DA8C(0x233) and f09 = 0xFF. Case 10 - choice 0 as
 * case 0 choice 0, choice 1 message 0x57 and f09 = 0xFF. Case 0xFF -
 * Camera_move_end_scene_restore(), f0E = 1, f0D = 1, f08 += 1. */
void func_8010E4C4(StgRec *arg0) {
    u32 sel;
    s32 amt;
    s32 tmp; /* the counter goes through a local: a plain `counter += amt` puts the pointer and the value in swapped registers (15 lines differ) */

    switch (arg0->f09) {
    case 0:
        if ((s32)D_80098A58 >= 0) {
            sel = D_80098A58 & 0xFF; /* the mask is needed: without it 68 lines differ and the function shrinks from 1472 to 1468 bytes */
            if (sel == 1) {
                func_80053A08(0, 0x63);
                arg0->f0E = 8;
                arg0->f0D = 1;
                arg0->f09 = 0xFF;
            } else if (sel == 0) {
                if (func_8004327C(-1) == -1) {
                    func_80053A08(0, 0x68);
                    arg0->f0E = 8;
                    arg0->f0D = 1;
                    arg0->f09 = 0xFF;
                } else {
                    func_80053A08(0, 0x58);
                    arg0->f0E = 8;
                    arg0->f0D = 1;
                    arg0->f09 = 1;
                }
            } else if (sel == 2) {
                func_8005C224(0x5DC);
                func_80053A08(0, 0x67);
                arg0->f0E = 8;
                arg0->f0D = 1;
                arg0->f09 = 9;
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
                arg0->f09 = 0xFF;
                return;
            }
            func_80053A08(0, (u8)D_80098A58 + 0x6C);
            arg0->f0E = 8;
            arg0->f0D = 1;
            arg0->f09 += 1 + D_80098A58;
        }
        break;
    case 2:
        if ((s32)D_80098A58 >= 0) {
            amt = D_800987E0;
            if (amt != 0) {
                tmp = D_800C1B38[0];
                tmp += amt;
                D_800C1B38[0] = tmp;
                Game_zenny_add(-amt, 0, 1);
                func_80053A08(0, 0x73);
            }
            arg0->f09 = 0xFF;
            arg0->f0E = 8;
            arg0->f0D = 1;
        }
        break;
    case 3:
        if ((s32)D_80098A58 >= 0) {
            amt = D_800987E0;
            if (amt != 0) {
                tmp = D_800C1B3C[0];
                tmp += amt;
                D_800C1B3C[0] = tmp;
                Game_zenny_add(-amt, 0, 1);
                func_80053A08(0, 0x73);
            }
            arg0->f09 = 0xFF;
            arg0->f0E = 8;
            arg0->f0D = 1;
        }
        break;
    case 4:
        if ((s32)D_80098A58 >= 0) {
            amt = D_800987E0;
            if (amt != 0) {
                tmp = D_800C1B40[0];
                tmp += amt;
                D_800C1B40[0] = tmp;
                Game_zenny_add(-amt, 0, 1);
                func_80053A08(0, 0x73);
            }
            arg0->f09 = 0xFF;
            arg0->f0E = 8;
            arg0->f0D = 1;
        }
        break;
    case 5:
        if ((s32)D_80098A58 >= 0) {
            amt = D_800987E0;
            if (amt != 0) {
                tmp = D_800C1B44[0];
                tmp += amt;
                D_800C1B44[0] = tmp;
                Game_zenny_add(-amt, 0, 1);
                func_80053A08(0, 0x73);
            }
            arg0->f09 = 0xFF;
            arg0->f0E = 8;
            arg0->f0D = 1;
        }
        break;
    case 6:
        if ((s32)D_80098A58 >= 0) {
            amt = D_800987E0;
            if (amt != 0) {
                tmp = D_800C1B4C[0];
                tmp += amt;
                D_800C1B4C[0] = tmp;
                Game_zenny_add(-amt, 0, 1);
                func_80053A08(0, 0x73);
            }
            arg0->f09 = 0xFF;
            arg0->f0E = 8;
            arg0->f0D = 1;
        }
        break;
    case 7:
        if ((s32)D_80098A58 >= 0) {
            amt = D_800987E0;
            if (amt != 0) {
                tmp = D_800C1B48[0];
                tmp += amt;
                D_800C1B48[0] = tmp;
                Game_zenny_add(-amt, 0, 1);
                func_80053A08(0, 0x73);
            }
            arg0->f09 = 0xFF;
            arg0->f0E = 8;
            arg0->f0D = 1;
        }
        break;
    case 8:
        if ((s32)D_80098A58 >= 0) {
            switch (D_80098A58 & 0xFF) {
            case 0:
                func_80053A08(0, 0x62);
                arg0->f0E = 8;
                arg0->f0D = 1;
                arg0->f09 = 0xFF;
                break;
            case 1:
                func_80053A08(0, 0x63);
                arg0->f0E = 8;
                arg0->f0D = 1;
                arg0->f09 = 0xFF;
                break;
            case 2:
                func_8005C224(0x5DC);
                func_80053A08(0, 0x67);
                arg0->f0E = 8;
                arg0->f0D = 1;
                arg0->f09 = 9;
                break;
            }
        }
        break;
    case 9:
        if ((s32)D_80098A58 >= 0) {
            if (D_80098A58 & 0xFF) {
                func_80053A08(0, 0x6A);
                arg0->f0E = 8;
                arg0->f0D = 1;
                arg0->f09 = 0xFF;
            } else if (func_8004327C(-0x5DC) == -1) {
                func_80053A08(0, 0x68);
                arg0->f0E = 8;
                arg0->f0D = 1;
                arg0->f09 = 0xFF;
            } else {
                func_80053A08(0, 0x69);
                arg0->f0E = 8;
                arg0->f0D = 1;
                Game_zenny_add(-0x5DC, 0, 1);
                func_8001DA8C(0x233);
                arg0->f09 = 0xFF;
            }
        }
        break;
    case 10:
        if ((s32)D_80098A58 >= 0) {
            switch (D_80098A58 & 0xFF) {
            case 0:
                if (func_8004327C(-1) == -1) {
                    func_80053A08(0, 0x68);
                    arg0->f0E = 8;
                    arg0->f0D = 1;
                    arg0->f09 = 0xFF;
                } else {
                    func_80053A08(0, 0x58);
                    arg0->f0E = 8;
                    arg0->f0D = 1;
                    arg0->f09 = 1;
                }
                break;
            case 1:
                func_80053A08(0, 0x57);
                arg0->f0E = 8;
                arg0->f0D = 1;
                arg0->f09 = 0xFF;
                break;
            }
        }
        break;
    case 0xFF:
        if ((s32)D_80098A58 >= 0) {
            Camera_move_end_scene_restore();
            arg0->f0E = 1;
            arg0->f0D = 1;
            arg0->f08 = arg0->f08 + 1;
        }
        break;
    }
    if (arg0->f0D == 0) {
        func_80032488(arg0);
        return;
    }
    func_800322A8((u8 *)arg0, (s8)arg0->f0E, 0);
    arg0->f0D = 0;
}

/* Turns f56 (+0x56) by func_80031D5C(f5E, f56, f64) (mask 0xFFF). When the turn is 0 and func_8003A13C() is 0:
 * func_800322A8(record, 0, 0), f0B = 0, clears mask 0x80 of D_800B526D, ORs 2 into the player's f00, func_8001DCD0 with 0x23D
 * to 0x242 and f08 = 1; otherwise func_80032488(record). */
void func_8010EA84(StgRec *r) {
    PL_WORK *pl;
    s16 temp_v0;

    temp_v0 = func_80031D5C(r->f5E, r->f56, r->f64);
    r->f56 = (s16)(((u16)r->f56 + temp_v0) & 0xFFF);
    pl = (PL_WORK *)D_800B51B0;
    if ((((u32)temp_v0 << 0x10) == 0) && (func_8003A13C() == 0)) {
        func_800322A8((u8 *)r, 0, 0);
        r->f0B = 0;
        D_800B526D &= 0x7F;
        pl->f00 |= 2;
        func_8001DCD0(0x23D);
        func_8001DCD0(0x23E);
        func_8001DCD0(0x23F);
        func_8001DCD0(0x240);
        func_8001DCD0(0x241);
        func_8001DCD0(0x242);
        r->f08 = 1;
        return;
    }
    func_80032488(r);
}

s32 func_8003B2D4(s32 arg0, s32 arg1);

/* Returns 1 when any of six checks fails, else 0. Each check that fails calls func_8001DA8C with its id: func_8003B2D4(6, 0x205)
 * != 3 and D_800C1B38[0] != 0x1F4 (0x23D); func_8003B2D4(6, 0xFC) != 3 and D_800C1B3C[0] != 0xC8 (0x23E);
 * func_8003B2D4(6, 0x120) != 3 and D_800C1B40[0] != 0xFA (0x23F); func_8003B2D4(5, 0x26) != 3 and D_800C1B44[0] != 0xC8
 * (0x240); D_800C1B4C[0] != D_800C1B77 * 0xB4 (0x241); D_800C1B48[0] != D_800C1B76 * 0x96 (0x242). */
s32 func_8010EB68(void) {
    s32 bad = 0;

    if (func_8003B2D4(6, 0x205) != 3) {
        if (D_800C1B38[0] != 0x1F4) {
            bad = 1;
            func_8001DA8C(0x23DU);
        }
    }
    if (func_8003B2D4(6, 0xFC) != 3) {
        if (D_800C1B3C[0] != 0xC8) {
            bad = 1;
            func_8001DA8C(0x23EU);
        }
    }
    if (func_8003B2D4(6, 0x120) != 3) {
        if (D_800C1B40[0] != 0xFA) {
            bad = 1;
            func_8001DA8C(0x23FU);
        }
    }
    if ((func_8003B2D4(5, 0x26) != 3) && (D_800C1B44[0] != 0xC8)) {
        bad = 1;
        func_8001DA8C(0x240U);
    }
    if (D_800C1B4C[0] != (D_800C1B77 * 0xB4)) {
        bad = 1;
        func_8001DA8C(0x241U);
    }
    if (D_800C1B48[0] != (D_800C1B76 * 0x96)) {
        bad = 1;
        func_8001DA8C(0x242U);
    }
    return bad;
}

extern u32 D_801251F0[];

/* A per-frame handler of the record: saves the position, the fixed-point position and the rotation (pos2, fix2, rot2), runs the step the state byte f03 picks from
 * D_801251F0, then starts the animation the byte fAC names when it changed from fAD, else steps it, and, when f00 has bit 2, calls func_8002C8CC with the radius 0x30 (and 0x200). */
void func_8010ECE8(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    u8 anim; /* a u8 local: the field fAC itself is loaded signed */

    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    PS1_FN(StgFn, D_801251F0[arg0->f03])(arg0);
    anim = arg0->fAC;
    if (arg0->fAD != anim) {
        func_800322A8((u8 *)arg0, anim, 0);
    } else {
        func_80032488(arg0);
    }
    if (arg0->f00 & 2) {
        func_8002C8CC((u8 *)arg0, 0x30, 0x200, 0);
    }
    arg0->fAD = arg0->fAC;
}

/* At mode f08 (+0x08) == 0: func_8010EF94(record) and next mode. */
void func_8010EDEC(StgRec *arg0) {
    if (arg0->f08 == 0) {
        func_8010EF94(arg0);
        arg0->f08 = arg0->f08 + 1;
    }
}
