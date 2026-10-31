#include "common.h"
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
#include "ovl/titlectl.h"
#include "ovl/stgrect.h"
#include "ovl/stgspawnpass.h"
#include "ovl/st1a_decls.h"

/* Stores the addresses of D_8012D648, D_8012D7C0, D_8012D81C, D_8012D8FC, D_8012D984 and
 * D_8012DA0C into the scratchpad words at +0x58, +0x5C, +0x60, +0x64, +0x68 and +0x6C, then
 * sets D_800B5320 = 0. */
void func_801006F8(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(D_8012D648);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(D_8012D7C0);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(D_8012D81C);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(D_8012D8FC);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(D_8012D984);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(D_8012DA0C);
    D_800B5320 = 0;
}

extern u32 D_8012DAFC[];
extern u32 D_8012E0E0[];
extern u32 D_8012E4CC[];
extern u8 D_8012E510[];
extern u8 D_8012E7B8[];
extern u32 D_8012E810[];
extern u32 D_8012CF28[];

/* The stage's set-up of the entry D_800C1B61 selects (the controller calls it once per entry, then its next step; the same skeleton as the
 * Stg_entry_setup copies of the other overlays): the list func_80022FD4 gets from the entry's table, the entry's row of the rectangle
 * table (stgrect.h) to scratchpad 0x40..0x47 and its word to 0x48, STAGE_CLEAR_FIRST to 0x4C and a word of the entry's table to 0x50, then
 * the spawn list (func_8002EA50, with the place D_800C356D), the block and record (func_800371A0), func_8005DC10 with the entry's word and
 * the controller's next step (func_8010097C). Entry-specific: the player's f44E is 1, except in entries 2, 0xB and 0xF when both bytes of
 * the scene record (D_800C4C48, +1) are non-zero: then it is -1, f170 is cleared, f171 is 1 and the player's animation flags are reset
 * and set again (func_800423A0, func_800423C8). */
void Stg_entry_setup(void) {
    s32 rect_off;
    s32 x, y, w, h;
    s32 entry, rec;
    PL_WORK *pl;

    func_80022FD4(PS1_P(u32, D_8012DAFC[D_800C1B61[0]]));
    entry = D_800C1B61[0];
    rect_off = entry * 8;
    w = STAGE_RECT_W(rect_off);
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x44)) = w;
    h = STAGE_RECT_H(rect_off);
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x46)) = h;
    x = STAGE_RECT_X(rect_off);
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x40)) = x;
    y = STAGE_RECT_Y(rect_off);
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x42)) = w + x;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x41)) = y;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x43)) = h + y;
    rect_off = STAGE_RECT_WORD(rect_off);
    pl = (PL_WORK *)D_800B51B0;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)) = STAGE_CLEAR_FIRST;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x48)) = rect_off;
    switch (entry) {
    case 2:
    case 0xB:
    case 0xF:
        if (D_800C4C48[0] != 0 && D_800C4C48[1] != 0) {
            *(s8 *)&pl->f44E = -1; /* as a u8 store the constant folds to 0xFF (li 0xff); the original loads -1 */
            pl->f170 = 0;
            pl->f171 = 1;
            func_800423A0((u8 *)pl);
            func_800423C8((u8 *)pl);
            break;
        }
    default:
        pl->f44E = 1;
        break;
    }
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x50)) = D_8012E4CC[D_800C1B61[0]];
    func_8002EA50(PS1_P(u8, D_8012E0E0[D_800C1B61[0]]), D_800C356D);
    rec = D_800C1B61[0];
    func_800371A0(&D_8012E7B8[D_8012E810[rec] * 8], &D_8012E510[rec * 40]);
    func_8005DC10(D_8012CF28[D_800C1B61[0]]);
    func_8010097C();
}

/* Sets D_800989FC = 0. */
void func_8010097C(void) {
    D_800989FC = 0;
}

/* Calls the function at PS1_P(u32, D_8012E8DC[(s8)D_800C1B62])[(s8)D_800C1B61] with D_800989F8
 * as its argument. */
void func_8010098C(void) {
    PS1_FN(StgFn, PS1_P(u32, D_8012E8DC[*(s8 *)&D_800C1B62])[*(s8 *)&D_800C1B61])((StgRec *)D_800989F8);
}

/* When Sce_flag_test(0x7B0) != 0, calls func_8001DDE4(0) and returns. Otherwise switches on
 * f04. Case 0 sets f04 = 1 when D_800C1B62[0] == 8, else f04 = 0xFF. Case 1, when
 * Sce_flag_test(0x56) != 0, calls func_8001D974() and sets f04 = 0xFF. */
void func_801009E0(StgRec *arg0) {
    if (Sce_flag_test(0x7B0U) != 0) {
        func_8001DDE4(0);
        return;
    }
    switch (arg0->f04) {
    case 0:
        if (D_800C1B62[0] == 8) {
            arg0->f04 = 1;
        } else {
            arg0->f04 = 0xFF;
        }
        break;
    case 1:
        if (Sce_flag_test(0x56U) != 0) {
            func_8001D974();
            arg0->f04 = 0xFF;
        }
        break;
    }
}

/* When Sce_flag_test(0x7B0) != 0, calls func_8001DDE4(0) and returns. Otherwise switches on
 * f04. Case 0, when Sce_flag_test(0x35) != 0, calls func_8003AC9C(Map_cell_tile(&D_80100004),
 * 0x31500) and sets f04 = 0xFF, else sets f04 = 1. Case 1, when Sce_flag_test(0x604) != 0,
 * calls func_8001DA8C(0x35) and func_8001DDE4(0x43) and sets f04 = 0xFF. */
void func_80100A80(StgRec *arg0) {
    StgPos pt = D_80100004;

    if (Sce_flag_test(0x7B0U) != 0) {
        func_8001DDE4(0);
        return;
    }
    switch (arg0->f04) {
    case 0:
        if (Sce_flag_test(0x35U) != 0) {
            func_8003AC9C(Map_cell_tile((s16 *)&pt), 0x31500);
            arg0->f04 = 0xFF;
        } else {
            arg0->f04 = 1;
        }
        break;
    case 1:
        if (Sce_flag_test(0x604U) != 0) {
            func_8001DA8C(0x35U);
            func_8001DDE4(0x43);
            arg0->f04 = 0xFF;
        }
        break;
    }
}

/* When Sce_flag_test(0x7B0) != 0, calls func_8001DDE4(0) and returns. Otherwise switches on
 * f04. Case 0, when Sce_flag_test(0x57) == 0, calls func_8001DF10(&D_8012E944) and sets f04 =
 * 1, else sets f04 = 0xFF. Case 1, when Sce_flag_test(0x57) != 0, calls func_8001DA8C(0x57)
 * and func_8001DDE4(0x44) and sets f04 = 0xFF. */
void func_80100B70(StgRec *arg0) {
    if (Sce_flag_test(0x7B0U) != 0) {
        func_8001DDE4(0);
        return;
    }
    switch (arg0->f04) {
    case 0:
        if (Sce_flag_test(0x57U) == 0) {
            func_8001DF10(&D_8012E944);
            arg0->f04 = 1;
        } else {
            arg0->f04 = 0xFF;
        }
        return;
    case 1:
        if (Sce_flag_test(0x57U) != 0) {
            func_8001DA8C(0x57U);
            func_8001DDE4(0x44);
            arg0->f04 = 0xFF;
        }
        break;
    }
}

/* When Sce_flag_test(0x7B0) != 0, calls func_8001DDE4(0). */
void func_80100C24(StgRec *arg0) {
    if (Sce_flag_test(0x7B0) != 0) {
        func_8001DDE4(0);
    }
}

void func_80100C54(StgRec *arg0) {}

/* When Sce_flag_test(0x7B0) != 0, calls func_8001DDE4(0). */
void func_80100C5C(StgRec *arg0) {
    if (Sce_flag_test(0x7B0) != 0) {
        func_8001DDE4(0);
    }
}

void func_80100C8C(StgRec *arg0) {}

void func_80100C94(StgRec *arg0) {}

void func_80100C9C(StgRec *arg0) {}

void func_80100CA4(StgRec *arg0) {}

void func_80100CAC(StgRec *arg0) {}

void func_80100CB4(StgRec *arg0) {}

void func_80100CBC(StgRec *arg0) {}

void func_80100CC4(StgRec *arg0) {}

void func_80100CCC(StgRec *arg0) {}

/* Switches on f04. Case 0, when Sce_flag_test(0x58) != 0, sets f04 = 2 if Sce_flag_test(0x6C)
 * == 0, else f04 = 0xFF; when Sce_flag_test(0x58) == 0 it sets f04 = 1. Case 1, when
 * Sce_flag_test(0x58) != 0, calls func_8001DA8C(0x58) and func_8001DDE4(0x45) and sets f04 =
 * 0xFF. Case 2, when Sce_flag_test(0x6C) != 0, calls func_8001DA8C(0x6C), func_8001D854(0x10),
 * func_80017C30(0xE) and func_8001DDE4(0x46) and sets f04 = 0xFF. */
void func_80100CD4(StgRec *arg0) {
    switch (arg0->f04) {
    case 0:
        if (Sce_flag_test(0x58U) != 0) {
            if (Sce_flag_test(0x6CU) == 0) {
                arg0->f04 = 2;
            } else {
                arg0->f04 = 0xFF;
            }
        } else {
            arg0->f04 = 1;
        }
        return;
    case 1:
        if (Sce_flag_test(0x58U) != 0) {
            func_8001DA8C(0x58U);
            func_8001DDE4(0x45);
            arg0->f04 = 0xFF;
        }
        break;
    case 2:
        if (Sce_flag_test(0x6CU) != 0) {
            func_8001DA8C(0x6CU);
            func_8001D854(0x10);
            func_80017C30(0xEU);
            func_8001DDE4(0x46);
            arg0->f04 = 0xFF;
        }
        break;
    }
}

void func_80100DB8(StgRec *arg0) {}

/* Calls D_8012E94C[f04](arg0). */
void func_80100DC0(StgRec *arg0) {
    PS1_FN(StgFn, D_8012E94C[arg0->f04])(arg0);
}

extern u8 D_8012EB4C[];
extern u8 D_8012F580[];
extern s16 D_8012F708[4];
extern u16 D_801396F8;


/* Switches on f05. Case 0, when func_80042238(D_800B51B0) != 0, calls func_8002EE90(0x15E,
 * 0x80), sets state = 0x80, D_801396F4 = Map_cell_tile(D_8012F708), D_801396F8 = the halfword
 * at STAGE_IDX + 2 + (s16)tile * 12, player kind = 3 and f09 = 0, and f05 += 1. Case 1 calls
 * func_8001F580(0xBC, 1, 1), does f05 += 1 and falls into case 2. Case 2 calls
 * func_8001E6C0(0, 0, 0), sets D_800BC7F0, fA4 and the word at +0xC, sets the player's kind =
 * 3, f09 = 1, saved position, fix and rotation fields and f448 = 0x30, ORs fBD with 0x10,
 * calls func_8001EAE8(D_8012E958), sets f04 = 1, f05, f06 and f07 = 0, and calls
 * func_8001EC0C() and func_8001F070(). */
void func_80100DFC(StgRec *arg0) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s32 tile;

    switch (arg0->f05) {
    case 0:
        if (func_80042238(D_800B51B0) != 0) {
            func_8002EE90(0x15E, 0x80);
            arg0->state = 0x80;
            tile = Map_cell_tile(D_8012F708);
            D_801396F4 = tile;
            /* The halfword at +2 of the tile's 12-byte IDX row (IdxRecord b). Stored before the player's stores, which are written through the absolute
             * address here, not through pl: the original has the load first and the two player stores filling its delay (the other
             * order, or the stores through pl, schedule the load after them). */
            D_801396F8 = *PS1_P(u16, STAGE_IDX + 2 + (s16)tile * 12);
            ((PL_WORK *)D_800B51B0)->kind = 3;
            ((PL_WORK *)D_800B51B0)->f09 = 0;
            arg0->f05 = arg0->f05 + 1;
        }
        break;
    case 1:
        func_8001F580(0xBC, 1, 1);
        arg0->f05 = arg0->f05 + 1;
        /* fallthrough */
    case 2:
        func_8001E6C0(0, 0, 0);
        D_800BC7F0 = PS1_A(D_8012EB4C);
        ((StgHdlRec *)arg0)->fA4 = PS1_A(D_8012F580);
        *(u32 *)((u8 *)arg0 + 0xC) = 0; /* PS1-layout: a word over f0C..f0F */
        pl->kind = 3;
        pl->f09 = 1; /* stored second: written after savedRot.y it is scheduled three stores later than the original has it */
        pl->savedPos.y = -1;
        pl->savedFix.y = 0xFFFF0000;
        pl->savedRot.y = 0x800;
        pl->savedPos.x = 0;
        pl->savedPos.z = 0;
        pl->savedFix.x = 0;
        pl->savedFix.z = 0;
        pl->savedRot.x = 0;
        pl->savedRot.z = 0;
        pl->f448 = 0x30;
        pl->fBD |= 0x10;
        func_8001EAE8(D_8012E958);
        arg0->f04 = 1;
        arg0->f05 = 0;
        arg0->f06 = 0;
        arg0->f07 = 0;
        func_8001EC0C();
        func_8001F070();
        break;
    }
}

/* The step of an object driven by its handler table (the address at +0xA4, handler 1): states 0 and 2 run the handler; state 1 runs it
 * and, when bit 0 of the state byte is set without bit 7, starts fade request 8 and moves to mode 2, state 0; state 3 runs it as state 1
 * does until byte +8 reads 0xFF, then goes to state 0 of the next mode. Bit 0 of the state byte is set when func_8001DE84 reports the
 * skip button. */
void func_80100FC4(StgRec *arg0) {
    switch (arg0->f05) {
    case 0:
    case 2:
        PS1_FN(StgFn, PS1_P(u32, ((StgHdlRec *)arg0)->fA4)[1])(arg0);
        func_8001EC0C();
        break;
    case 1:
        PS1_FN(StgFn, PS1_P(u32, ((StgHdlRec *)arg0)->fA4)[1])(arg0);
        if (!(arg0->state & 0x80) && (arg0->state & 1)) {
            func_80017C30(8);
            arg0->f04 = 2;
            arg0->f05 = 0;
        }
        func_8001EC0C();
        break;
    case 3:
        /* case 1's body written out again: cc1 cross-jumps this copy into case 1's code (the asm branches back to it); with the
         * arms swapped (== 0xFF first) the function is 20 lines off */
        if (arg0->f08 != 0xFF) {
            PS1_FN(StgFn, PS1_P(u32, ((StgHdlRec *)arg0)->fA4)[1])(arg0);
            if (!(arg0->state & 0x80) && (arg0->state & 1)) {
                func_80017C30(8);
                arg0->f04 = 2;
                arg0->f05 = 0;
            }
        } else {
            arg0->f05 = 0;
            arg0->f04++;
        }
        func_8001EC0C();
        break;
    }
    if (func_8001DE84() != 0) {
        arg0->state |= 1;
    }
    func_8001F070();
}

/* Switches on f05. Case 0, when D_80098A72 == 0, calls func_8002EE90(0x156, 0x80), sets the
 * player's kind = 3, f09 = 1, saved position, fix and rotation fields, f448 = 0 and f168 and
 * f169 = 0, ORs f00 with 2 and fBD with 0x10, calls func_8003697C(), sets D_800A395C = 1,
 * calls func_80039820() and Cd_enqueue_2(0, 1, 0); when mask 0x01 of state is set it also sets
 * IdxRecord[D_801396F4].b = D_801396F8 and calls func_8003AC9C(D_801396F4, 0x31500); then
 * calls func_80042314(player) and does f05 += 1. Case 1 sets the D_800C356C.. camera block
 * (D_800C356C = 2, D_800C356E = 0x1A, D_800C356F = 1, D_800C3562 = -1, D_800C3564 and
 * D_800C356A = 0x800, D_800C3560 and D_800C356D = 0, D_800C3571 = 0xFF, D_800C3570 = 1), calls
 * func_8001A008(0x2D, 0, 0) and sets f00 = 0. */
void func_801010E8(StgRec *arg0) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (arg0->f05) {
    case 0:
        if (D_80098A72 == 0) {
            func_8002EE90(0x156, 0x80);
            pl->kind = 3;
            pl->f09 = 1; /* stores kept in this source order (not the asm's): it makes cc1 load the 1 and 0x800 constants ahead of the first stores */
            pl->savedPos.y = -1;
            pl->savedPos.x = 0;
            pl->savedPos.z = 0x800;
            pl->savedFix.y = 0xFFFF0000;
            pl->savedFix.x = 0;
            pl->savedFix.z = 0x08000000;
            pl->savedRot.z = 0;
            pl->savedRot.x = 0;
            pl->savedRot.y = 0x800;
            pl->f448 = 0;
            pl->f168 = 0;
            pl->f169 = 0;
            pl->f00 |= 2;
            pl->fBD |= 0x10;
            func_8003697C();
            D_800A395C = 1;
            func_80039820();
            Cd_enqueue_2(0, 1, 0);
            if (arg0->state & 1) {
                PS1_P(IdxRecord, STAGE_IDX)[(s32)D_801396F4].b = D_801396F8; /* PS1-layout */
                func_8003AC9C(D_801396F4, 0x31500);
            }
            func_80042314((u8 *)pl);
            arg0->f05++;
        }
        break;
    case 1:
        D_800C356C = 2;
        D_800C356E = 0x1A;
        D_800C356F = 1; /* stored here, not in its asm position: it keeps the constant 1 loaded ahead of the other stores */
        D_800C3562 = -1;
        D_800C3564 = 0x800;
        D_800C356A = 0x800;
        D_800C3560 = 0;
        D_800C356D = 0;
        D_800C3571 = 0xFF;
        D_800C3570 = 1;
        func_8001A008(0x2D, 0, 0);
        arg0->f00 = 0;
        break;
    }
}

/* Switches on f06. Case 0, when Cd_is_busy() == 0, does f06 += 1. Case 1, when f10 >= 0x96,
 * calls Cd_enqueue_4_id(0x20000017) and does f06 += 1. Case 2, when func_8001D878() != 0, sets
 * f05 = 1 and f06 = 0, clears mask 0x80 of state and calls func_8001F158(). */
void func_80101304(StgRec *arg0) {
    switch (arg0->f06) {
    case 0:
        if (Cd_is_busy() == 0) {
            arg0->f06 = arg0->f06 + 1;
        }
        return;
    case 1:
        if (arg0->f10 >= 0x96) {
            Cd_enqueue_4_id(0x20000017);
            arg0->f06 = arg0->f06 + 1;
        }
        return;
    case 2:
        if (func_8001D878() != 0) {
            arg0->f05 = 1;
            arg0->f06 = 0;
            arg0->state = (u8)(arg0->state & 0x7F);
            func_8001F158();
        }
        break;
    }
}

void func_801013D4(StgRec *arg0) {}

/* When f10 == 0, calls func_8003AC9C(D_801396F4, 0x70000), then func_8001EAE8(D_8012E958 + n *
 * 0x14) for n = 1 to 0xA. */
void func_801013DC(StgRec *arg0) {
    s8 temp_v0;
    s8 var_s0;

    var_s0 = 1;
    if (arg0->f10 == 0) {
        func_8003AC9C(D_801396F4, 0x70000);
        do {
            func_8001EAE8(D_8012E958 + var_s0 * 0x14);
            temp_v0 = var_s0 + 1;
            var_s0 = temp_v0;
        } while (temp_v0 < 0xB);
    }
}

/* When f10 == 0, clears mask 0x02 of the player's f00. */
void func_80101464(StgRec *arg0) {
    if (arg0->f10 == 0) {
        ((PL_WORK *)D_800B51B0)->f00 &= 0xFD;
    }
}

void func_80101494(StgRec *arg0) {}

void func_8010149C(StgRec *arg0) {}

/* When f10 == 0, calls func_80031618() 0x20 times and, for each non-NULL result, sets f00 = 1,
 * f02 = 0x1C, f03 = 1, f0C = 0 and f0D = the loop index; then clears mask 0x02 of the byte of
 * the object at f30, then calls func_8001EAE8(D_8012E958 + j * 0x14) for j = 0xB to 0xD. */
void func_801014A4(StgRec *arg0) {
    s8 i; /* asm: `sll v0,v0,24; sra v0,v0,24` narrows the counter (v0/v0) that an addiu steps */
    s8 j; /* asm: `sll v0,v0,24; sra v0,v0,24` narrows the counter (v0/v0) that an addiu steps */
    StgRec *rec;

    i = 0;
    if (arg0->f10 == 0) {
        do {
            rec = (StgRec *)func_80031618();
            if (rec != NULL) {
                rec->f00 = 1;
                rec->f02 = 0x1C;
                rec->f03 = 1;
                rec->f0C = 0;
                rec->f0D = i;
            }
            i++;
        } while (i < 0x20);
        PS1_P(StgRec, arg0->f30)->f00 &= 0xFD;
        j = 0xB;
        do {
            func_8001EAE8(D_8012E958 + j * 0x14);
            j++;
        } while (j < 0xE);
    }
}

/* When f10 == 0, clears mask 0x02 of the first byte of each object whose address is the word
 * at 0x24 + 4 * i, for i = 4 to 9. */
void func_8010158C(StgRec *arg0) {
    s8 i; /* asm: `sll v0,a1,24; sra v0,v0,24` narrows the counter (a1/v0) that an addiu steps */
    s32 mask;

    if (arg0->f10 == 0) {
        i = 4;
        mask = ~2;
        do {
            u8 *p = PS1_P(u8, ((u32 *)arg0)[9 + i]); /* PS1-layout: the object words from 0x24 */

            i++;
            *p &= mask;
        } while (i < 0xA);
    }
}

void func_801015E4(StgRec *arg0) {}

void func_801015EC(StgRec *arg0) {}

void func_801015F4(StgRec *arg0) {}

void func_801015FC(StgRec *arg0) {}

void func_80101604(StgRec *arg0) {}

/* Initializes the linked object on frame zero, then raises three objects and
 * their tile through timed phases. Phase 2 clears mask 0x02 and restores the tile.
 * The captured dispatch value is also that phase's mask (488/488 B, 0 lines;
 * spelling the mask ~2 instead changes five instructions). */
void func_8010160C(StgRec *record) {
    TitleCtl *ctl = (TitleCtl *)record;
    StgMove *object;
    s32 phase;

    /* NEEDED: reloading frame f10 keeps 488/488 B, 0 lines; caching it is 476 B, 18 lines. */
    if (ctl->f10 == 0) {
        object = PS1_P(StgMove, ctl->f50);
        object->pos.y = -1;
        object->pos.z = -0xC0;
        object->fix.y = 0xFFFF0000;
        object->pos.x = 0;
        object->fix.x = 0;
        object->fix.z = 0xFF400000;
        object->rot.z = 0;
        object->rot.x = 0;
        object->rot.y = 0;
        ctl->f06 = 0;
    }
    phase = ctl->f06;
    switch (phase) {
    case 0:
        if (ctl->f10 == 0x96) ctl->f06++;
        break;
    case 1:
        PS1_P(IdxRecord, STAGE_IDX)[(s32)D_801396F4].b += 4; /* PS1-layout */
        /* NEEDED: keep each linked-record address reload (488/488 B, 0 lines).
         * Caching f28/f2c/f4c gives 480 B and 14/23/14 lines respectively. */
        PS1_P(StgRec, ctl->f28)->f38.y += 4;
        PS1_P(StgRec, ctl->f2C)->f38.y += 4;
        PS1_P(StgRec, ctl->f4C)->f38.y += 4; /* NEEDED: cached f4c is 14 lines off, 488 -> 480 B. */
        if (ctl->f10 == 0x116) ctl->f06++;
        break;
    case 2:
        PS1_P(StgRec, ctl->f28)->f00 &= ~phase;
        PS1_P(StgRec, ctl->f2C)->f00 &= ~phase;
        PS1_P(StgRec, ctl->f4C)->f00 &= ~phase;
        PS1_P(IdxRecord, STAGE_IDX)[(s32)D_801396F4].b = D_801396F8; /* PS1-layout */
        func_8003AC9C(D_801396F4, 0x31500);
        ctl->f06++;
        break;
    }
}

void func_801017F4(StgRec *arg0) {}

void func_801017FC(StgRec *arg0) {}

void func_80101804(StgRec *arg0) {}

void func_8010180C(StgRec *arg0) {}

void func_80101814(StgRec *arg0) {}

void func_8010181C(StgRec *arg0) {}

void func_80101824(StgRec *arg0) {}

/* When f10 == 0, sets fields on the object at f24 (pos.x = 0, pos.y = -1, pos.z = -0x200, f1C
 * = 0, f20 = 0xFFFF0000, f24 = 0xFE000000, f54 = 0, f56 = 0x800, f58 = 0) and then sets arg0's
 * f06 = 0. */
void func_8010182C(StgRec *arg0) {
    StgRec *temp_v0;

    if (arg0->f10 == 0) {
        temp_v0 = PS1_P(StgRec, arg0->f24);
        temp_v0->pos.y = -1;
        temp_v0->pos.z = -0x200;
        temp_v0->f20 = 0xFFFF0000;
        temp_v0->f24 = 0xFE000000;
        temp_v0->pos.x = 0;
        temp_v0->f1C = 0;
        temp_v0->f58 = 0;
        temp_v0->f54 = 0;
        temp_v0->f56 = 0x800;
        arg0->f06 = 0;
    }
}

void func_80101884(StgRec *arg0) {}

void func_8010188C(StgRec *arg0) {}

void func_80101894(StgRec *arg0) {}

/* When f10 == 0, sets the StgMove at the word at +0x50 to pos = (0, -1, 0x400), fix = (0,
 * -0x10000, 0x04000000) and rot = 0, then calls func_8001EAE8(D_8012E958 + n * 0x14) for n =
 * 0xE to 0x11. */
void func_8010189C(StgRec *arg0) {
    s8 temp_v0_2;
    s8 var_s0;
    StgMove *temp_v0;

    var_s0 = 0xE;
    if (arg0->f10 == 0) {
        temp_v0 = PS1_P(StgMove, *(u32 *)((u8 *)arg0 + 0x50)); /* PS1-layout: a word over f50 and pad52 */
        temp_v0->pos.y = -1;
        temp_v0->pos.z = 0x400;
        temp_v0->fix.y = -0x10000;
        temp_v0->pos.x = 0;
        temp_v0->fix.x = 0;
        temp_v0->fix.z = 0x04000000;
        temp_v0->rot.z = 0;
        temp_v0->rot.x = 0;
        temp_v0->rot.y = 0;
        do {
            func_8001EAE8(D_8012E958 + var_s0 * 0x14);
            temp_v0_2 = var_s0 + 1;
            var_s0 = temp_v0_2;
        } while (temp_v0_2 < 0x12);
    }
}

void func_8010194C(StgRec *arg0) {}

/* When f10 == 0, for i = 0 to 3 and the child object at the word 0x5C + 4 * i, makes three
 * func_80031618() objects (each when non-NULL, with flag = 1 and kind = 0x1C, f0C = the
 * child's byte +1) with f3 = 3 and f0D = 0, then f3 = 4, f0D = i and f0E = 0, then f3 = 4, f0D
 * = i and f0E = 1. Outside that test, when f10 >= 5, calls func_801022DC(arg0, 0). */
void func_80101954(StgRec *arg0) {
    u8 i; /* asm: `andi v0,s0,0xff` narrows the counter (s0) that an addiu steps */
    StgFx *fx;
    u8 *child;

    if (arg0->f10 == 0) {
        i = 0;
        do {
            child = PS1_P(u8, *(u32 *)((u8 *)arg0 + ((u32)i << 2) + 0x5C) /* PS1-layout */);
            fx = (StgFx *)func_80031618();
            if (fx != NULL) {
                ((ObjHdr *)fx)->flag = 1;
                ((ObjHdr *)fx)->kind = 0x1C;
                fx->f3 = 3;
                fx->f0C = child[1]; /* PS1-layout: byte +1 of the child object stored in the word at 0x5C + 4 * i: ObjHdr pad1, unnamed */
                fx->f0D = 0;
            }
            fx = (StgFx *)func_80031618();
            if (fx != NULL) {
                ((ObjHdr *)fx)->flag = 1;
                ((ObjHdr *)fx)->kind = 0x1C;
                fx->f3 = 4;
                fx->f0C = child[1]; /* PS1-layout: byte +1 of the child object stored in the word at 0x5C + 4 * i: ObjHdr pad1, unnamed */
                fx->f0D = i;
                fx->f0E = 0;
            }
            fx = (StgFx *)func_80031618();
            if (fx != NULL) {
                ((ObjHdr *)fx)->flag = 1;
                ((ObjHdr *)fx)->kind = 0x1C;
                fx->f3 = 4;
                fx->f0C = child[1]; /* PS1-layout: byte +1 of the child object stored in the word at 0x5C + 4 * i: ObjHdr pad1, unnamed */
                fx->f0D = i;
                fx->f0E = 1;
            }
            i++;
        } while (i < 4);
    }
    if (arg0->f10 >= 5) {
        func_801022DC((s32)PS1_A(arg0), 0);
    }
}

/* When f10 >= 5, calls func_801022DC(arg0, 0). */
void func_80101A8C(StgRec *arg0) {
    if (arg0->f10 >= 5) {
        func_801022DC((s32)PS1_A(arg0), 0);
    }
}

/* When f10 == 0, makes a func_80031618() object and, when non-NULL, sets flag = 1, kind =
 * 0x1C, f3 = 2, f0C = byte f01 of the object at f24 and f0D = 0. Always calls
 * func_801022DC(arg0, 0). */
void func_80101AC0(StgRec *arg0) {
    StgFx *temp_a0;
    StgRec *temp_v1;
    u8 temp_v0;

    if (arg0->f10 == 0) {
        temp_a0 = (StgFx *)func_80031618();
        if (temp_a0 != NULL) {
            temp_v1 = PS1_P(StgRec, arg0->f24);
            ((ObjHdr *)temp_a0)->flag = 1;
            ((ObjHdr *)temp_a0)->kind = 0x1C;
            temp_a0->f3 = 2;
            temp_v0 = temp_v1->f01;
            temp_a0->f0D = 0;
            temp_a0->f0C = temp_v0;
        }
    }
    func_801022DC((s32)PS1_A(arg0), 0);
}

/* Calls func_801022DC(arg0, 1). */
void func_80101B38(StgRec *arg0) {
    func_801022DC(PS1_A(arg0), 0x1);
}

/* Calls func_801022DC(arg0, 2). */
void func_80101B58(StgRec *arg0) {
    func_801022DC(PS1_A(arg0), 0x2);
}

/* When f10 == 0, makes a func_80031618() object and, when non-NULL, sets flag = 1, kind =
 * 0x1C, f3 = 2, f0C = byte +1 of the object at f24 and f0D = 1. Always calls
 * func_801022DC(arg0, 0). */
void func_80101B78(StgRec *arg0) {
    StgFx *fx;
    u8 *obj;

    if (arg0->f10 == 0) {
        fx = (StgFx *)func_80031618();
        if (fx != NULL) {
            obj = PS1_P(u8, arg0->f24);
            ((ObjHdr *)fx)->flag = 1;
            ((ObjHdr *)fx)->kind = 0x1C;
            fx->f3 = 2;
            fx->f0C = obj[1]; /* PS1-layout: byte +1 of the object at f24 (ObjHdr pad1, unnamed) */
            fx->f0D = 1;
        }
    }
    func_801022DC((s32)PS1_A(arg0), 0);
}

/* On the StgMove at the word at +0x50, sets pos.z = (u16)(pos.z + 3) and fix.z = (u16)pos.z <<
 * 16. */
void func_80101BF0(StgRec *arg0) {
    u16 temp_v0;
    StgMove *temp_v1;

    temp_v1 = PS1_P(StgMove, *(u32 *)((u8 *)arg0 + 0x50)); /* PS1-layout: a word over f50 and pad52 */
    temp_v0 = temp_v1->pos.z + 3;
    temp_v1->pos.z = temp_v0;
    temp_v1->fix.z = (s32)((u32)temp_v0 << 0x10);
}

/* When f10 == 0, sets f06 = 0. Then switches on f06. Case 0 calls func_8002EE90(0x156, 0x80)
 * and Cd_enqueue_2(0, 1, 0), ORs state with 0x80 and does f06 += 1. Case 1 calls
 * func_8001F580(0xBD, 1, 1), sets f05 = 2 and does f06 += 1. Case 2, when Cd_is_busy() == 0,
 * does f06 += 1. Case 3, when f10 >= 0x78, calls Cd_enqueue_4_id(0x20000018) and does f06 +=
 * 1. Case 4, when func_8001D878() != 0, sets f05 = 3 and f06 = 0, clears mask 0x80 of state
 * and calls func_8001F158(). */
void func_80101C14(StgRec *arg0) {
    u8 next;

    if (arg0->f10 == 0) {
        arg0->f06 = 0;
    }
    switch (arg0->f06) {
    case 0:
        func_8002EE90(0x156, 0x80);
        Cd_enqueue_2(0, 1, 0);
        next = (u8)(arg0->f06 + 1);
        arg0->state = (u8)(arg0->state | 0x80);
        arg0->f06 = next;
        return;
    case 1:
        func_8001F580(0xBD, 1, 1);
        arg0->f05 = 2;
        arg0->f06 = (u8)(arg0->f06 + 1);
        return;
    case 2:
        if (Cd_is_busy() != 0) {
            return;
        }
        arg0->f06 = (u8)(arg0->f06 + 1);
        return;
    case 3:
        if (arg0->f10 >= 0x78) {
            Cd_enqueue_4_id(0x20000018);
            arg0->f06 = (u8)(arg0->f06 + 1);
        }
        return;
    case 4:
        if (func_8001D878() != 0) {
            arg0->f05 = 3;
            arg0->f06 = 0;
            arg0->state = (u8)(arg0->state & 0x7F);
            func_8001F158();
        }
        break;
    }
}

extern u8 D_8012EAC0[];

/* When f10 == 1, calls func_8001EAE8(D_8012EAC0 + n * 0x14) for n = 0 to 6. */
void func_80101D40(StgRec *arg0) {
    s8 var_s0; /* matching: a signed-byte loop counter (widening the counter temporaries changes 16 lines and the size); asm: `sll v0,s0,24; sra v0,v0,24` narrows the counter (s0/v0) that an addiu steps */

    if (arg0->f10 == 1) {
        var_s0 = 0;
        do {
            func_8001EAE8(D_8012EAC0 + var_s0 * 0x14);
            var_s0++;
        } while (var_s0 < 7);
    }
}

void func_80101DB8(StgRec *arg0) {}

/* When f10 == 0, sets the StgMove at f28 to pos = (-0x1EA, -1, -0x99C), fix = (0xFE160000,
 * 0xFFFF0000, 0xF6640000) and rot.x = 0, rot.y = 0x9C8, rot.z = 0, and the StgMove at f2C to
 * pos = (-0x19E, -1, -0x950), fix = (0xFE620000, 0xFFFF0000, 0xF6B00000) and rot = (0, 0, 0). */
void func_80101DC0(StgRec *arg0) {
    StgMove *temp_a1;

    if (arg0->f10 == 0) {
        temp_a1 = PS1_P(StgMove, arg0->f28);
        temp_a1->pos.x = -0x1EA;
        temp_a1->pos.z = -0x99C;
        temp_a1->fix.x = 0xFE160000;
        temp_a1->fix.z = 0xF6640000;
        temp_a1->pos.y = -1;
        temp_a1->fix.y = 0xFFFF0000;
        temp_a1->rot.z = 0;
        temp_a1->rot.x = 0;
        temp_a1->rot.y = 0x9C8;
        temp_a1 = PS1_P(StgMove, arg0->f2C);
        temp_a1->pos.x = -0x19E;
        temp_a1->pos.z = -0x950;
        temp_a1->fix.x = 0xFE620000;
        temp_a1->pos.y = -1;
        temp_a1->fix.y = 0xFFFF0000;
        temp_a1->fix.z = 0xF6B00000;
        temp_a1->rot.z = 0;
        temp_a1->rot.x = 0;
        temp_a1->rot.y = 0;
    }
}

/* When f10 == 0, for i = 0 to 3 and h = the object at the word 0x30 + 4 * i, makes three
 * func_80031618() objects (each when non-NULL, with f00 = 1, f02 = 0x1C, f0C = h->f01) with
 * f03 = 3 and f0D = 0, then f03 = 4, f0D = i and f0E = 0, then f03 = 4, f0D = i and f0E = 1;
 * then sets the StgMove at f28 to pos = (0x227, -1, -0x15A) with rot.y = 0x4AA and the StgMove
 * at f2C to pos = (0x182, -1, -0x300) with rot.y = 0x400; rot.x and rot.z = 0 in both. The fix
 * fields are (0x02270000, 0xFFFF0000, 0xFEA60000) for f28 and (0x01820000, 0xFFFF0000,
 * 0xFD000000) for f2C. Always calls func_801022DC(arg0, 1) after the closing brace. */
void func_80101E54(StgRec *arg0) {
    s32 i;
    StgRec *h;
    StgRec *o;
    StgMove *m;

    if (arg0->f10 == 0) {
        i = 0;
        do {
            /* the (u8)i index and the (u8)i loop test below keep the original byte counter: without both casts 39 listing lines change */
            h = PS1_P(StgRec, *(u32 *)((u8 *)arg0 + ((u32)(u8)i << 2) + 0x30)); /* PS1-layout */
            o = (StgRec *)func_80031618();
            if (o != NULL) {
                o->f00 = 1;
                o->f02 = 0x1C;
                o->f03 = 3;
                o->f0C = h->f01;
                o->f0D = 0;
            }
            o = (StgRec *)func_80031618();
            if (o != NULL) {
                o->f00 = 1;
                o->f02 = 0x1C;
                o->f03 = 4;
                o->f0C = h->f01;
                o->f0D = i;
                o->f0E = 0;
            }
            o = (StgRec *)func_80031618();
            if (o != NULL) {
                o->f00 = 1;
                o->f02 = 0x1C;
                o->f03 = 4;
                o->f0C = h->f01;
                o->f0D = i;
                o->f0E = 1;
            }
            i++;
        } while ((u8)i < 4);
        /* rotation stores in z, x, y order: swapping the two zero stores changes four lines across the two blocks */
        m = (StgMove *)PS1_P(StgRec, arg0->f28);
        m->pos.x = 0x227;
        m->pos.z = -0x15A;
        m->fix.x = 0x02270000;
        m->fix.z = (s32)0xFEA60000;
        m->pos.y = -1;
        m->fix.y = (s32)0xFFFF0000;
        m->rot.z = 0;
        m->rot.x = 0;
        m->rot.y = 0x4AA;
        /* the position and fixed-position stores interleave x, z, x, z, y, y and the rotation stores go z, x, y: normalising either changes six lines */
        m = (StgMove *)PS1_P(StgRec, arg0->f2C);
        m->pos.x = 0x182;
        m->pos.z = -0x300;
        m->fix.x = 0x01820000;
        m->fix.z = (s32)0xFD000000;
        m->pos.y = -1;
        m->fix.y = (s32)0xFFFF0000;
        m->rot.z = 0;
        m->rot.x = 0;
        m->rot.y = 0x400;
    }
    func_801022DC(PS1_A(arg0), 1);
}

/* When the signed f10 < 0x55, calls func_801022DC(arg0, 1). */
void func_80101FFC(StgRec *arg0) {
    if (arg0->f10 < 0x55) {
        func_801022DC((s32)PS1_A(arg0), 1);
    }
}

/* When f10 == 0, sets the StgMove at f28 to pos = (0x300, -1, -0x100) with rot.y = 0x300 and
 * the StgMove at f2C to pos = (0x200, -1, -0x2C0) with rot.y = 0x500; rot.x and rot.z = 0 in
 * both. The fix fields are (0x3000000, 0xFFFF0000, -0x1000000) for f28 and (0x2000000,
 * 0xFFFF0000, 0xFD400000) for f2C. */
void func_80102030(StgRec *arg0) {
    StgMove *temp_a2;

    if (arg0->f10 == 0) {
        temp_a2 = PS1_P(StgMove, arg0->f28);
        temp_a2->pos.x = 0x300;
        temp_a2->pos.y = -1;
        temp_a2->pos.z = -0x100;
        temp_a2->fix.x = 0x3000000;
        temp_a2->fix.y = 0xFFFF0000;
        temp_a2->fix.z = -0x1000000;
        temp_a2->rot.z = 0;
        temp_a2->rot.x = 0;
        temp_a2->rot.y = 0x300;
        temp_a2 = PS1_P(StgMove, arg0->f2C);
        temp_a2->pos.x = 0x200;
        temp_a2->pos.y = -1;
        temp_a2->pos.z = -0x2C0;
        temp_a2->fix.x = 0x2000000;
        temp_a2->fix.y = 0xFFFF0000;
        temp_a2->fix.z = 0xFD400000;
        temp_a2->rot.z = 0;
        temp_a2->rot.x = 0;
        temp_a2->rot.y = 0x500;
    }
}

/* When f10 == 0, sets fields on the object at f28 (pos = (-0xC0, -1, -0x140), f1C =
 * 0xFF400000, f20 = 0xFFFF0000, f24 = 0xFEC00000, f54 = 0, f56 = 0xE00, f58 = 0) and on the
 * object at f2C (pos = (0x3C, -1, -0x200), f1C = 0x3C0000, f20 = 0xFFFF0000, f24 = 0xFE000000,
 * f54 = 0, f56 = 0x800, f58 = 0); then clears mask 0x02 of the first byte of each object whose
 * address is the word at 0x24 + 4 * i, for i = 3 to 6. */
void func_801020C4(StgRec *arg0) {
    s8 i; /* asm: `sll v0,a2,24; sra v0,v0,24` narrows the counter (a2/v0) that an addiu steps */
    StgRec *c;
    s32 mask;

    if (arg0->f10 == 0) {
        i = 3;
        mask = ~2; /* Matching form: the clear mask is kept in a register across the loop (*p &= ~2 directly changes four listing lines). */
        c = PS1_P(StgRec, arg0->f28);
        c->pos.x = -0xC0;
        c->pos.z = -0x140;
        c->f1C = 0xFF400000;
        c->f24 = 0xFEC00000;
        c->pos.y = -1;
        c->f20 = 0xFFFF0000;
        c->f58 = 0;
        c->f54 = 0;
        c->f56 = 0xE00;
        c = PS1_P(StgRec, arg0->f2C);
        c->pos.x = 0x3C;
        c->pos.z = -0x200;
        c->f1C = 0x3C0000;
        c->f24 = 0xFE000000;
        c->pos.y = -1;
        c->f20 = 0xFFFF0000;
        c->f58 = 0;
        c->f54 = 0;
        c->f56 = 0x800;
        do {
            u8 *p = PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x24 + i * 4)) /* PS1-layout */;
            i++;
            *p &= mask;
        } while (i < 7);
    }
}

void func_80102198(StgRec *arg0) {}

void func_801021A0(StgRec *arg0) {}

/* When f10 == 0, sets fields on the object at f24 (pos = (0, -1, 0x200), f1C = 0, f20 =
 * 0xFFFF0000, f24 = 0x02000000, f54 = 0, f56 = 0x800, f58 = 0). */
void func_801021A8(StgRec *arg0) {
    StgRec *temp_v0;

    if (arg0->f10 == 0) {
        temp_v0 = PS1_P(StgRec, arg0->f24);
        temp_v0->pos.y = -1;
        temp_v0->pos.z = 0x200;
        temp_v0->f20 = 0xFFFF0000;
        temp_v0->f24 = 0x02000000;
        temp_v0->pos.x = 0;
        temp_v0->f1C = 0;
        temp_v0->f58 = 0;
        temp_v0->f54 = 0;
        temp_v0->f56 = 0x800;
    }
}

/* When f10 == 0, sets the StgMove at f28 to pos = (-0x1F, -1, -0x200) and the StgMove at f2C
 * to pos = (0x1F, -1, -0x200); both get rot.x and rot.z = 0, rot.y = 0x800, fix.y =
 * 0xFFFF0000, fix.z = 0xFE000000 and fix.x = 0xFFE10000 and 0x1F0000 respectively. */
void func_801021FC(StgRec *arg0) {
    StgMove *temp_t0;

    if (arg0->f10 == 0) {
        temp_t0 = PS1_P(StgMove, arg0->f28);
        temp_t0->pos.x = -0x1F;
        temp_t0->pos.y = -1;
        temp_t0->pos.z = -0x200;
        temp_t0->fix.x = 0xFFE10000;
        temp_t0->fix.y = 0xFFFF0000;
        temp_t0->fix.z = 0xFE000000;
        temp_t0->rot.z = 0;
        temp_t0->rot.x = 0;
        temp_t0->rot.y = 0x800;
        temp_t0 = PS1_P(StgMove, arg0->f2C);
        temp_t0->pos.x = 0x1F;
        temp_t0->pos.y = -1;
        temp_t0->pos.z = -0x200;
        temp_t0->fix.x = 0x1F0000;
        temp_t0->fix.y = 0xFFFF0000;
        temp_t0->fix.z = 0xFE000000;
        temp_t0->rot.z = 0;
        temp_t0->rot.x = 0;
        temp_t0->rot.y = 0x800;
    }
}

void func_80102288(StgRec *arg0) {}

/* When f10 == 0xDC, calls func_80017C30(0xA) and ORs state with 0x80. */
void func_80102290(StgRec *arg0) {
    if (arg0->f10 == 0xDC) {
        func_80017C30(0xA);
        arg0->state = (u8) (arg0->state | 0x80);
    }
}

#ifdef NON_MATCHING
/* Picks a byte of the table D_8012F710 (rows of 7 columns, a random column 0..7) and, when it is not 0, draws a 0x140 by 0xF0 tile (code 0x62, grey level = the byte's low 7 bits)
 * and a draw-mode packet (mode = ((byte >> 7) + 1) << 5 | 0xF) from the scratchpad primitive pointer; both go into the ordering table of D_80098934[0]. */
void func_801022DC(s32 arg0, s32 arg1) {
    TILE *tile;
    DR_MODE *dm; /* PS1-layout: the tile's slot is 0x28 bytes, the packet follows it */
    u32 *prim_ptr;
    u32 *ot;
    u32 v; /* Byte-valued shade/mode table: asm lbu at 0x80102318. */
    u32 mode;
    u8 grey;

    v = D_8012F710[arg1 * 7 + (rand() & 7)];
    if (v != 0) {
        prim_ptr = (u32 *)MEMMAP_PTR(SCRATCHPAD(0x70));
        grey = v & 0x7F;
        mode = (((v >> 7) + 1) << 5) | 0xF;
        tile = PS1_P(TILE, *prim_ptr);
        setlen(tile, 3);
        setcode(tile, 0x60);
        tile->w = 0x140;
        tile->y0 = 0;
        tile->x0 = 0;
        tile->h = 0xF0;
        tile->b0 = grey;
        tile->g0 = grey;
        tile->r0 = grey;
        setcode(tile, getcode(tile) | 2);
        dm = PS1_P(DR_MODE, *prim_ptr + 0x28);
        *prim_ptr = PS1_A(dm);
        SetDrawMode(dm, 0, 0, mode, NULL);
        *prim_ptr += 0x28;
        ot = &PS1_P(StgDB, D_80098934[0])->ot;
        addPrim(ot, tile);
        addPrim(ot, dm);
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_801022DC);
#endif

/* Zeroes D_80139702, D_80139701 and D_80139700 and sets D_80139708 = D_8012F74C[arg0]. */
void func_80102438(s32 arg0) {
    u32 *p = &D_8012F74C[arg0];

    D_80139702 = 0;
    D_80139701 = 0;
    D_80139700 = 0;
    D_80139708 = *p;
}

/* Zeroes D_80139705, D_80139704 and D_80139703 and sets D_8013970C = D_8012F794[arg0]. */
void func_80102470(s32 arg0) {
    u32 *p = &D_8012F794[arg0];

    D_80139705 = 0;
    D_80139704 = 0;
    D_80139703 = 0;
    D_8013970C = *p;
}

/* The two byte-script cursors at 0x80122B88 (PS1-layout view over D_80122B88..D_80122B94): current bytes, the two index bytes (2 and 5) and the script addresses (8 and 0xC). */
typedef struct {
    u8 f0;
    u8 f1;
    s8 idx0;
    u8 f3;
    u8 f4;
    s8 idx1;
    u8 pad[2];
    u32 script0;
    u32 script1;
} StgScriptCur;
PS1_LAYOUT(StgScriptCur, 0x10);
/* The same function as st17's func_8011992C (identical asm: tools/families.py). */
void func_801024A8(void) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    StgScriptCur *c = (StgScriptCur *)&D_80139700; /* PS1-layout */
    s8 t; /* matching: t stays a signed byte (widening it changes twenty listing lines, including load/store scheduling, and shrinks the function from 232 to 224 bytes) */
    s32 n;

    t = PS1_P(s8, D_80139708)[(s8)D_80139702 + 1];
    if (t != 0x7E) {
        if (t == 0x7F) {
            D_80139702 = 0;
        } else {
            D_80139702 = (s8)D_80139702 + 1;
        }
    }
    c->f0 = PS1_P(u8, c->script0)[c->idx0];
    c->f1 = c->f0;
    /* `c->script1` is read 2 times: cached in a local it gives 9 differing lines (232 -> 228 B) (formlint) */
    t = PS1_P(s8, c->script1)[c->idx1 + 1];
    if (t != 0x7E) {
        if (t == 0x7F) {
            c->idx1 = 0;
        } else {
            c->idx1 = c->idx1 + 1;
        }
    }
    n = PS1_P(u8, c->script1)[c->idx1];
    c->f3 = n;
    pl->f168 = c->f0;
    c->f4 = n;
    pl->f169 = c->f3; /* matching form: f3 is read back from memory after the stores (the plain `n` changes the register use) */
}

/* Sets D_800C356C = -1, D_800C356E = 0x1A, D_800C356F = arg0, D_800C3571 and D_800C3570 =
 * 0xFF, and zeroes D_800C3560, D_800C3562, D_800C3564, D_800C356A and D_800C356D. */
void func_80102590(s32 arg0) {
    D_800C356C = -1;
    D_800C356E = 0x1A;
    D_800C356F = arg0;
    D_800C3560 = 0;
    D_800C3562 = 0;
    D_800C3564 = 0;
    D_800C356A = 0;
    D_800C356D = 0;
    D_800C3571 = 0xFF;
    D_800C3570 = 0xFF;
}

/* A 24-segment fan of semi-transparent flat-shaded triangles (centre x, y; radius; red) taken from the primitive buffer (scratchpad 0x70,
 * 0x1C bytes each) and put at the head of the display buffer's ordering table, then a draw-mode packet. */
void func_801025F4(s16 x, s16 y, s16 radius, s16 red) {
    s32 i = 0;
    s32 ang;
    s32 ang2;
    POLY_G3 *p;
    DR_MODE *dm;
    u32 *prim_ptr = (u32 *)MEMMAP_PTR(SCRATCHPAD(0x70));
    u32 *prim_ptr2; /* a second pointer to the same scratchpad word: one shared pointer takes another register and reload order */
    StgDB *db;
    u32 *ot; /* the loop's own local for the table head: sharing db with the tail changes the register and load order */

    do {
        p = PS1_P(POLY_G3, *prim_ptr);
        setlen(p, 6);
        setcode(p, 0x30);
        SetSemiTrans(p, 1);
        ang = i * 0xAA;
        p->x0 = x;
        p->y0 = y;
        p->x1 = x + ((radius * rcos(ang)) >> 0xC);
        p->y1 = y + ((radius * rsin(ang)) >> 0xC);
        ang2 = (i + 1) * 0xAA;
        p->x2 = x + ((radius * rcos(ang2)) >> 0xC);
        p->y2 = y + ((radius * rsin(ang2)) >> 0xC);
        p->r0 = red;
        p->r1 = 0;
        p->r2 = 0;
        p->g0 = 0;
        p->g1 = 0;
        p->g2 = 0;
        p->b0 = 0;
        p->b1 = 0;
        p->b2 = 0;
        *prim_ptr += 0x1C;
        ot = &PS1_P(StgDB, D_80098934[0])->ot;
        addPrim(ot, p);
        i += 1;
    } while (i < 0x18);
    prim_ptr2 = (u32 *)MEMMAP_PTR(SCRATCHPAD(0x70));
    dm = PS1_P(DR_MODE, *prim_ptr2);
    SetDrawMode(dm, 0, 0, 0x2F, NULL);
    *prim_ptr2 += 0xC;
    db = PS1_P(StgDB, D_80098934[0]);
    addPrim(&db->ot, dm);
}

/* Makes a func_80031618() object and, when non-NULL, sets flag = 1, kind = 0x20, f3 = (s8)arg1
 * and ORs mask with 0x20, then stores the object's address in arg0's fA0. */
void func_8010282C(StgRec *arg0, s32 arg1) {
    StgFx *temp_v0;

    temp_v0 = (StgFx *)func_80031618();
    if (temp_v0 != NULL) {
        ((ObjHdr *)temp_v0)->flag = 1;
        ((ObjHdr *)temp_v0)->kind = 0x20;
        temp_v0->f3 = (s8)arg1;
        ((ObjHdr *)temp_v0)->mask = ((ObjHdr *)temp_v0)->mask | 0x20;
        arg0->fA0 = PS1_A(temp_v0);
    }
}

/* Switches on f06. Case 0 calls Cd_enqueue_6(0x13), ORs D_801396FC with 0x80 and does f05 += 1
 * and f06 += 1. Case 1, when Cd_is_busy() == 0, clears mask 0x80 of D_801396FC and does f05 +=
 * 1 and f06 += 1. Case 2, when f10 >= 0xB4, calls Cd_enqueue_4_id(0x2001001F), ORs D_801396FC
 * with 0x80 and does f05 -= 1 and f06 += 1. Case 3, when func_8001D878() != 0, clears mask
 * 0x80 of D_801396FC, sets f06 = 0, does f05 += 1 and calls func_8001F158(). */
void func_8010288C(StgRec *arg0) {
    switch (arg0->f06) {
    case 0:
        Cd_enqueue_6(0x13);
        D_801396FC |= 0x80;
        arg0->f05 = arg0->f05 + 1;
        arg0->f06 = arg0->f06 + 1;
        return;
    case 1:
        if (Cd_is_busy() == 0) {
            D_801396FC &= ~0x80;
            arg0->f05 = arg0->f05 + 1;
            arg0->f06 = arg0->f06 + 1;
        }
        return;
    case 2:
        if (arg0->f10 >= 0xB4) {
            Cd_enqueue_4_id(0x2001001F);
            D_801396FC |= 0x80;
            arg0->f05 = arg0->f05 - 1;
            arg0->f06 = arg0->f06 + 1;
        }
        break;
    case 3:
        if (func_8001D878() != 0) {
            D_801396FC &= ~0x80;
            arg0->f06 = 0;
            arg0->f05 = arg0->f05 + 1;
            func_8001F158();
        }
        break;
    }
}

/* Switches on f10. Case 0 sets f09 = 0 on the object at f24; cases 0x1E and 0x28 increment
 * that object's f09. */
void func_801029E8(StgRec *arg0) {
    switch (arg0->f10) {
    case 0x0:
        PS1_P(StgRec, arg0->f24)->f09 = 0;
        return;
    case 0x1E:
    case 0x28:
        PS1_P(StgRec, arg0->f24)->f09++;
        return;
    }
}

/* Switches on f10. Case 0 sets f09 = 0 on the object at f24; case 0x78 increments that
 * object's f09. */
void func_80102A50(StgRec *arg0) {
    switch (arg0->f10) {
    case 0x0:
        PS1_P(StgRec, arg0->f24)->f09 = 0;
        return;
    case 0x78:
        PS1_P(StgRec, arg0->f24)->f09++;
        return;
    }
}

/* Switches on f10. Case 0 makes two func_80031734() objects (each when non-NULL, with f02 =
 * 0x37, f03 = i + 4, f38 = (i * 0x400 - 0x200, -0xC0, -0x300), f00 ORed with 1), sets the
 * player's kind = 3, f09 = 1, saved position (0, -0xC1, 0x898), rotation (0, 0x800, 0) and fix
 * (position << 16 per axis), f448 = 0x84, f76 and f74 = 0, ORs f00 with 3 and fBD with 0x10,
 * then calls func_80102470(0) and func_80102438(0). Case 0x50 calls func_80102438(3) and sets
 * f448 = 0x85. After the switch it always calls func_801024A8(). */
void func_80102A9C(StgRec *arg0) {
    PL_WORK *pl;
    s32 i;
    StgRec *o;

    pl = (PL_WORK *)D_800B51B0;
    switch (arg0->f10) {
    case 0x0:
        i = 0;
        do {
            o = (StgRec *)func_80031734();
            if (o != NULL) {
                o->f02 = 0x37;
                o->f03 = i + 4;
                o->f38.x = i * 0x400 - 0x200;
                o->f38.y = -0xC0;
                o->f38.z = -0x300;
                o->f00 |= 1;
            }
            i += 1;
        } while (i < 2);
        pl->kind = 3;
        pl->f09 = 1;
        pl->savedPos.y = -0xC1;
        pl->savedPos.z = 0x898;
        pl->savedRot.y = 0x800;
        pl->f448 = 0x84;
        pl->savedPos.x = 0;
        pl->savedRot.x = 0;
        pl->savedRot.z = 0;
        pl->f76 = 0;
        pl->f74 = 0;
        pl->f00 |= 3;
        pl->fBD |= 0x10;
        pl->savedFix.x = (s32)((u32)pl->savedPos.x << 0x10);
        pl->savedFix.y = (s32)((u32)pl->savedPos.y << 0x10);
        pl->savedFix.z = (s32)((u32)pl->savedPos.z << 0x10);
        func_80102470(0);
        func_80102438(0);
        break;
    case 0x50:
        func_80102438(3);
        pl->f448 = 0x85;
        break;
    }
    func_801024A8();
}

/* Switches on f10. Case 0 sets f09 = 0 on the object at f24 and calls func_80102470(1) and
 * func_80102438(1). Case 0x3C increments that object's f09. Case 0x64 calls func_80102438(4).
 * After the switch it always calls func_801024A8(). */
void func_80102C14(StgRec *arg0) {
    s32 temp_v1;
    StgRec *temp_v1_2;

    temp_v1 = arg0->f10;
    switch (temp_v1) {
    case 0x0:
        PS1_P(StgRec, arg0->f24)->f09 = 0;
        func_80102470(1);
        func_80102438(1);
        break;
    case 0x3C:
        temp_v1_2 = PS1_P(StgRec, arg0->f24);
        temp_v1_2->f09 = (u8) (temp_v1_2->f09 + 1);
        break;
    case 0x64:
        func_80102438(4);
        break;
    }
    func_801024A8();
}

/* When f10 == 0, sets f09 = 0 on the object at f24. */
void func_80102CA4(StgRec *arg0) {
    if (arg0->f10 == 0) {
        PS1_P(StgRec, arg0->f24)->f09 = 0;
    }
}

/* When f10 == 0, calls func_80102590(0xE), sets D_800BBA90[0] = 3, D_800BBA9E = 0xE0, D_800BBA9C
 * and D_800BBA94 = 0 and D_800BBA98 = 0xE00000, calls func_8010282C(arg0, 0), sets f58 = 0x140
 * on func_8001EAE8(D_8012F7B8)'s object, clears mask 0x02 of the byte of the object at f24 and
 * of the player's f00, and returns. Otherwise, when f10 < 0x168, adds the constant
 * -43690.88512 to D_800BBA98 (a floating-point add stored back into the s32). */
void func_80102CC8(StgRec *arg0) {
    if (arg0->f10 == 0) {
        func_80102590(0xE);
        D_800BBA90[0] = 3;
        D_800BBA9E = 0xE0;
        D_800BBA9C = 0;
        D_800BBA94 = 0;
        D_800BBA98 = 0xE00000;
        func_8010282C(arg0, 0);
        ((StgRec *)func_8001EAE8(D_8012F7B8))->f58 = 0x140;
        /* signed byte views: the original keeps the mask -3 in a register (matching form) */
        *(s8 *)PS1_P(u8, arg0->f24) &= ~2;
        *(s8 *)&((PL_WORK *)D_800B51B0)->f00 &= ~2;
        return;
    }
    if (arg0->f10 < 0x168) {
        D_800BBA98 = D_800BBA98 + -43690.88512;
    }
}

/* Initializes the linked object at frame zero, then draws the circular fade.
 * Releases fA0, starts mode 1 and clears the first title-record flag on entry;
 * frames 1..31 brighten, 32..63 hold, 64..95 dim, and later frames are black. */
void func_80102DD8(StgRec *rec) {
    s16 brightness; /* NEEDED: s32 is 4 differing lines, 176 B versus the 180 B original. */
    s32 frame = rec->f10;

    if (frame == 0) {
        func_80031988(PS1_P(u8, rec->fA0));
        func_8010282C(rec, 1);
        PS1_P(StgRec, rec->f28)->f56 = 0x80;
        D_800BBA90[0] = 0;
        brightness = 0;
    } else {
        brightness = (u32)frame * 8;
        if (frame >= 0x20) {
            brightness = 0xFF;
            if (frame >= 0x40) {
                if (frame < 0x60) {
                    brightness = 0xFF - (frame - 0x40) * 8;
                } else {
                    brightness = 0;
                }
            }
        }
    }
    func_801025F4(0xAA, 0x6C, 0x1E, brightness);
}

/* When f10 == 0, calls func_80031988(the object at fA0) and func_8010282C(arg0, 2), sets rot.y
 * = 0x800 on the StgMove at f28, calls func_8001EAE8(D_8012F7CC) and sets its ang.y = 0 and
 * f0C = byte f01 of the object at f28. Otherwise adds 0x10 to ang.y of the StgMove at f2C. */
void func_80102E8C(StgRec *arg0) {
    StgRec *temp_v0;
    StgRec *temp_v1;
    u8 temp_v1_u8;

    if (arg0->f10 == 0) {
        func_80031988(PS1_P(u8, arg0->fA0));
        func_8010282C(arg0, 2);
        PS1_P(StgMove, arg0->f28)->rot.y = 0x800;
        temp_v0 = (StgRec *)func_8001EAE8(D_8012F7CC);
        temp_v1_u8 = PS1_P(StgRec, arg0->f28)->f01;
        ((StgMove *)temp_v0)->ang.y = 0;
        temp_v0->f0C = temp_v1_u8;
    } else {
        temp_v1 = PS1_P(StgRec, arg0->f2C);
        ((StgMove *)temp_v1)->ang.y += 0x10;
    }
}

/* When f10 == 0, calls func_80031824(the object at f28), func_80031A4C(the object at f2C),
 * func_80031988(the object at fA0) and func_8010282C(arg0, 3), calls func_8001EAE8(D_8012F7E0)
 * and sets its f09 = 1 and the word at +0x48 = 0, sets D_800BBAC8 = 3 and zeroes D_800BBAD4,
 * D_800BBAD6, D_800BBACC and D_800BBAD0, and returns. Otherwise adds 0x30 to the word at +0x48
 * of the object at f28. */
void func_80102F20(StgRec *arg0) {
    StgRec *temp_v1;
    StgRec *temp_v0;

    if (arg0->f10 == 0) {
        func_80031824(PS1_P(u8, arg0->f28));
        func_80031A4C(PS1_P(u8, arg0->f2C));
        func_80031988(PS1_P(u8, arg0->fA0));
        func_8010282C(arg0, 3);
        temp_v0 = (StgRec *)func_8001EAE8(D_8012F7E0);
        temp_v0->f09 = 1;
        *(u32 *)((u8 *)temp_v0 + 0x48) = 0; /* PS1-layout: a word over f48 and f4A */
        D_800BBAC8 = 3;
        D_800BBAD4 = 0;
        D_800BBAD6 = 0;
        D_800BBACC = 0;
        D_800BBAD0 = 0;
        return;
    }
    temp_v1 = PS1_P(StgRec, arg0->f28);
    *(u32 *)((u8 *)temp_v1 + 0x48) = *(u32 *)((u8 *)temp_v1 + 0x48) + 0x30; /* PS1-layout: a word over f48 and f4A */
}

/* When f10 == 0, calls func_80031A4C(the object at f28) and func_80031988(the object at fA0),
 * calls func_8001EAE8(D_8012F7F4) and sets its f09 = 2 and the word at +0x48 = 0, sets
 * D_800BBAC8 = 0, D_800BBB00 = 3 and zeroes D_800BBB0C, D_800BBB0E, D_800BBB04 and D_800BBB08,
 * and returns. Otherwise adds 8 to the word at +0x48 of the object at f28. */
void func_80102FEC(StgRec *arg0) {
    StgRec *temp_v0;
    StgRec *temp_v1;

    if (arg0->f10 == 0) {
        func_80031A4C(PS1_P(u8, arg0->f28));
        func_80031988(PS1_P(u8, arg0->fA0));
        temp_v0 = (StgRec *)func_8001EAE8(D_8012F7F4);
        temp_v0->f09 = 2;
        *(u32 *)((u8 *)temp_v0 + 0x48) = 0; /* PS1-layout: a word over f48 and f4A */
        D_800BBAC8 = 0;
        D_800BBB00 = 3;
        D_800BBB0C = 0;
        D_800BBB0E = 0;
        D_800BBB04 = 0;
        D_800BBB08 = 0;
        return;
    }
    temp_v1 = PS1_P(StgRec, arg0->f28);
    *(u32 *)((u8 *)temp_v1 + 0x48) = *(u32 *)((u8 *)temp_v1 + 0x48) + 8; /* PS1-layout: a word over f48 and f4A */
}

/* When f10 == 0, calls func_80031A4C(the object at f28), sets D_800BBB00 = 0 and calls
 * func_80102590(0xA). */
void func_801030A8(StgRec *arg0) {
    if (arg0->f10 == 0) {
        func_80031A4C(PS1_P(u8, arg0->f28));
        D_800BBB00 = 0;
        func_80102590(0xA);
    }
}

/* When f10 == 0, calls func_80102590(0xD), sets D_800BBB38 = 3, calls func_8001EAE8 on the six
 * D_8012F808 table entries at offsets 0x00 to 0x64 (step 0x14) and a seventh at 0x78 whose
 * returned object gets byte 9 = 3. */
void func_801030EC(StgRec *arg0) {
    if (arg0->f10 == 0) {
        func_80102590(0xD);
        D_800BBB38 = 3;
        func_8001EAE8(&D_8012F808[0x00]);
        func_8001EAE8(&D_8012F808[0x14]);
        func_8001EAE8(&D_8012F808[0x28]);
        func_8001EAE8(&D_8012F808[0x3C]);
        func_8001EAE8(&D_8012F808[0x50]);
        func_8001EAE8(&D_8012F808[0x64]);
        func_8001EAE8(&D_8012F808[0x78])[9] = 3;
    }
}

/* When f10 == 0, calls func_80031A4C(the object at f40); otherwise, when f10 == 0x78, calls
 * func_80017C30(8). */
void func_8010317C(StgRec *arg0) {
    if (arg0->f10 == 0) {
        func_80031A4C(PS1_P(u8, arg0->f40));
    } else if (arg0->f10 == 0x78) {
        func_80017C30(8);
    }
}

extern u8 D_800B526D;
extern u16 D_800B55EA; /* u16 as in text_80105278.c (st1a_decls.h no longer declares it); the -1 store below goes through an s16 view */

/* A handler of the st1a scene-script table (rec->f10 is the step: 0 or 1; other values do nothing). Step 0 clears D_800BBB38, releases the six objects
 * whose addresses the record keeps at +0x28..+0x3C (func_80031824 each), runs func_80102590(0xF), then marks the object at +0x24 (flag bit 1 set, its
 * byte +9 cleared, its y position -0x15) and calls func_80017C30(2). Step 1 loads the camera / light words D_800B55D8..D_800B55F8 and D_800B51B8/9 with
 * fixed values and sets bit 4 of D_800B526D. What the scene is is not read yet. */
void func_801031C8(StgRec *rec) {
    StgRec *cam_obj;

    switch (rec->f10) {
    case 0:
        D_800BBB38 = 0;
        func_80031824(PS1_P(u8, *(u32 *)((u8 *)rec + 0x28))); /* PS1-layout */
        func_80031824(PS1_P(u8, rec->f2C));
        func_80031824(PS1_P(u8, rec->f30));
        func_80031824(PS1_P(u8, rec->f34));
        func_80031824(PS1_P(u8, *(u32 *)&rec->f38));
        func_80031824(PS1_P(u8, *((u32 *)&rec->f38 + 1)));
        func_80102590(0xF);
        /* rec->f24 is read again for each of the three stores, only the first goes through a local: caching all three changes 23 lines and the size */
        cam_obj = PS1_P(StgRec, rec->f24);
        cam_obj->f00 = cam_obj->f00 | 2;
        PS1_P(StgRec, rec->f24)->f09 = 0;
        PS1_P(StgRec, rec->f24)->pos.y = -0x15;
        func_80017C30(2);
        break;
    case 1:
        D_800B51B8 = 3;
        D_800B51B9 = 1;
        *(s16 *)&D_800B55EA = -1; /* PS1-layout */
        D_800B55EC = 0x898;
        D_800B55DC = 0xFFFF0000;
        D_800B55E0 = 0x08980000;
        D_800B55F2 = 0x800;
        D_800B55E8 = 0;
        D_800B55D8 = 0;
        D_800B55F0 = 0;
        D_800B55F4 = 0;
        D_800B55F8 = 0x30;
        D_800B526D |= 0x10;
        break;
    }
}

/* Switches on f10. Case 0 ORs the player's f00 with 2, calls func_80102470(2) and
 * func_80102438(2) and sets f09 = 0 on the object at f24. Case 0x78 calls func_80102438(5).
 * Case 0xF0 calls func_80102470(3). Case 0x127 calls func_80102438(5) and func_80102470(2).
 * After the switch it always calls func_801024A8(). */
void func_80103330(StgRec *arg0) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (arg0->f10) {
    case 0:
        pl->f00 |= 2;
        func_80102470(2);
        func_80102438(2);
        PS1_P(StgRec, arg0->f24)->f09 = 0;
        break;
    case 0x78:
        func_80102438(5);
        break;
    case 0xF0:
        func_80102470(3);
        break;
    case 0x127:
        func_80102438(5);
        func_80102470(2);
        break;
    }
    func_801024A8();
}

/* Switches on f10. Case 0 sets f09 = 0 on the object at f24; case 0x1E increments that
 * object's f09. */
void func_801033FC(StgRec *arg0) {
    switch (arg0->f10) {
    case 0x0:
        PS1_P(StgRec, arg0->f24)->f09 = 0;
        return;
    case 0x1E:
        PS1_P(StgRec, arg0->f24)->f09++;
        return;
    }
}

/* Switches on the TitleCtl sub. Case 0 calls func_8001A008(0x2E, 1, 0), clears mask 0x02 of
 * the player's f00, calls func_8002EE90(0x17E, 0x80), func_8001E6C0(0, 0, 0), func_80102590(2)
 * and func_8001F1DC(), sets D_800BC7F0 to the address of D_8012F894, cb to the address of
 * D_8012FE48 and f0C = 0, calls func_8001EAE8(D_8012F7A4) and
 * does sub += 1. Case 1, when func_80042238(player) != 0, calls func_8002EE90(0x100, 0x80) and
 * does sub += 1. Case 2 sets D_801396FC = 0, sub = 0, f06 = 0 and the byte after f06 = 0, and
 * does state += 1. After the switch it always calls func_8001EC0C() and func_8001F070(). */
void func_80103448(StgRec *h) {
    TitleCtl *arg0 = (TitleCtl *)h; /* PS1-layout: the title controller record */
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (arg0->sub) {
    case 0:
        func_8001A008(0x2E, 1, 0);
        pl->f00 &= 0xFD;
        func_8002EE90(0x17E, 0x80);
        func_8001E6C0(0, 0, 0);
        func_80102590(2);
        func_8001F1DC();
        D_800BC7F0 = PS1_A(D_8012F894);
        arg0->cb = PS1_A(D_8012FE48);
        arg0->f0C = 0;
        func_8001EAE8(D_8012F7A4);
        arg0->sub++;
        break;
    case 1:
        if (func_80042238((u8 *)pl) != 0) {
            func_8002EE90(0x100, 0x80);
            arg0->sub++;
        }
        break;
    case 2:
        D_801396FC = 0;
        arg0->sub = 0;
        arg0->f06 = 0;
        *((u8 *)arg0 + 7) = 0; /* PS1-layout: the byte after f06 */
        arg0->state++;
        break;
    }
    func_8001EC0C();
    func_8001F070();
}

/* The step of an object driven by its handler table (the address at +0xA4, handler 1), like func_80100FC4 but using the word at D_801396FC.
 * State 0 runs the handler; when mask 0x80 of that word is clear and mask 0x01 is set, it sets mask 0x02, calls func_80017C30(8) and goes to
 * state 0 of the next mode (f04 + 1); func_8001EC0C runs either way. State 1 only runs the handler, then func_8001EC0C. State 2: while f08 is
 * not 0xFF it runs the handler and makes the same test and mode change (without setting mask 0x02); once f08 is 0xFF it goes to the next mode
 * at once; func_8001EC0C runs either way. After the switch a nonzero func_8001DE84() sets mask 0x01 of the word, then func_8001F070 runs. */
void func_8010358C(StgRec *arg0) {
    switch (arg0->f05) {
    case 0:
        PS1_FN(StgFn, PS1_P(u32, ((StgHdlRec *)arg0)->fA4)[1])(arg0);
        if (!(D_801396FC & 0x80) && (D_801396FC & 1)) {
            D_801396FC |= 2;
            func_80017C30(8);
            arg0->f05 = 0;
            arg0->f04++;
        }
        func_8001EC0C();
        break;
    case 1:
        PS1_FN(StgFn, PS1_P(u32, ((StgHdlRec *)arg0)->fA4)[1])(arg0);
        func_8001EC0C();
        break;
    case 2:
        /* the fade and mode step written out in each arm: cc1 cross-jumps the copies into one tail (the asm branches into it) */
        if (arg0->f08 != 0xFF) {
            PS1_FN(StgFn, PS1_P(u32, ((StgHdlRec *)arg0)->fA4)[1])(arg0);
            if (!(D_801396FC & 0x80) && (D_801396FC & 1)) {
                func_80017C30(8);
                arg0->f05 = 0;
                arg0->f04++;
            }
        } else {
            arg0->f05 = 0;
            arg0->f04++;
        }
        func_8001EC0C();
        break;
    }
    if (func_8001DE84() != 0) {
        D_801396FC |= 1;
    }
    func_8001F070();
}

/* The scene start object: step 0 resets the player's saved position and angles and starts the CD, steps 1-2 wait, step 3 sets up the screen fade and ends the object. */
void func_801036F4(StgRec *arg0) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (arg0->f05) {
    case 0:
        if (D_80098A72 == 0) {
            pl->kind = 3;
            pl->f09 = 1;
            pl->savedPos.y = -1;
            pl->savedFix.y = 0xFFFF0000;
            D_800BBA90[0] = 0;
            D_800BBAC8 = 0;
            D_800BBB00 = 0;
            D_800BBB38 = 0;
            pl->savedPos.x = 0;
            pl->savedPos.z = 0;
            pl->savedFix.x = 0;
            pl->savedFix.z = 0;
            pl->savedRot.z = 0;
            pl->savedRot.x = 0;
            pl->savedRot.y = 0x800;
            pl->f448 = 0;
            pl->f168 = 0;
            pl->f169 = 0;
            pl->fBD |= 0x10;
            Cd_enqueue_2(0, 1, 0);
            if (D_801396FC & 2) {
                func_8002EE90(0x17E, 0x80);
                Cd_enqueue_6(0x13);
            }
            arg0->f05 = arg0->f05 + 1;
        }
        return;
    case 1:
        if (D_801396FC & 2) {
            arg0->f05 = 2;
            return;
        }
        arg0->f05 = 3;
        return;
    case 2:
        if (Cd_is_busy() == 0) {
            arg0->f05 = arg0->f05 + 1;
        }
        break;
    case 3:
        pl->f00 |= 3;
        if (!(D_801396FC & 2)) {
            func_8002EE90(0x17E, 0x80);
        }
        func_8003697C();
        D_800A395C = 1;
        func_80039820();
        if (D_801396FC != 0) {
            func_80017C30(0);
        }
        D_800C356C = -1;
        D_800C3570 = 0xFF; /* stored here, not in its asm position: it keeps the 0xFF load ahead of the other stores */
        D_800C356E = 0x1A;
        D_800C356F = 0xF;
        D_800C3562 = -1;
        D_800C3560 = 0;
        D_800C3564 = 0;
        D_800C356A = 0x800;
        D_800C356D = 0;
        D_800C3571 = 0xFF;
        func_8011BC80();
        func_80042314((u8 *)pl);
        arg0->f00 = 0;
        break;
    }
}

/* Runs the handler of a stage record: calls the function that the table D_8012FED8 holds at the record's byte f04 (offset 0x04), with the record as its argument. */
void func_801039A0(StgRec *obj) {
    PS1_FN(StgFn, D_8012FED8[obj->f04])(obj);
}

/* Zeroes D_80139716, D_80139715 and D_80139714 and sets D_8013971C = D_8012FF0C[arg0]. */
void func_801039DC(s32 arg0) {
    u32 *p = &D_8012FF0C[arg0];

    D_80139716 = 0;
    D_80139715 = 0;
    D_80139714 = 0;
    D_8013971C = *p;
}

/* Zeroes D_80139719, D_80139718 and D_80139717 and sets D_80139720 = D_8012FF50[arg0]. */
void func_80103A14(s32 arg0) {
    u32 *p = &D_8012FF50[arg0];

    D_80139719 = 0;
    D_80139718 = 0;
    D_80139717 = 0;
    D_80139720 = *p;
}

/* Steps the index D_80139716 through the table at D_8013971C (index + 1 unless the next byte
 * is 0x7E; reset to 0 when it is 0x7F), then sets D_80139714 and D_80139715 to the table-at-+8
 * byte selected by D_80139716. Does the same stepping with the index at +5 over the table at
 * +0xC, sets the bytes at +3 and +4 to the byte it selects, and copies the +0 and +3 bytes
 * into the player's f168 and f169. */
void func_80103A4C(void) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    u8 *c = PS1_P(u8, PS1_A(&D_80139714)); /* PS1-layout: the second channel's block, bytes +0..+5, words +8 and +0xC */
    s8 i;
    s8 j;
    u8 t;

    i = D_80139716;
    if (PS1_P(s8, D_8013971C)[i + 1] != 0x7E) {
        if (PS1_P(s8, D_8013971C)[i + 1] == 0x7F) {
            D_80139716 = 0;
        } else {
            D_80139716 = i + 1;
        }
    }
    c[0] = PS1_P(u8, *(u32 *)(c + 8))[(s8)c[2]];
    c[1] = c[0];
    j = c[5];
    if (PS1_P(s8, *(u32 *)(c + 0xC))[j + 1] != 0x7E) {
        if (PS1_P(s8, *(u32 *)(c + 0xC))[j + 1] == 0x7F) {
            c[5] = 0;
        } else {
            c[5] = j + 1;
        }
    }
    t = PS1_P(u8, *(u32 *)(c + 0xC))[(s8)c[5]];
    c[3] = t;
    pl->f168 = c[0];
    c[4] = t;
    pl->f169 = c[3];
}

/* Sets D_800C356C = -1, D_800C356E = 0x1A, D_800C356F = arg0, D_800C3560 = arg1, D_800C3562 =
 * arg2, D_800C3564 = arg3, D_800C356A = arg4, D_800C356D = 0 and D_800C3571 and D_800C3570 =
 * 0xFF. */
void func_80103B34(s8 arg0, s16 arg1, s16 arg2, s16 arg3, u16 arg4) {
    D_800C356C = -1;
    D_800C356E = 0x1A;
    D_800C356F = arg0;
    D_800C3560 = arg1;
    D_800C3562 = arg2;
    D_800C3564 = arg3;
    D_800C356D = 0;
    D_800C3571 = 0xFF;
    D_800C3570 = 0xFF;
    D_800C356A = arg4;
}

/* A tile (TILE, 0x10 bytes) and the draw-mode word (DR_MODE, 0xC bytes) after it, both linked into the display buffer's
 * ordering-table head (0x74) with addPrim. */
void func_80103B9C(s8 arg0) {
    u32 *prim_ptr = (u32 *)MEMMAP_PTR(SCRATCHPAD(0x70));
    TILE *tile;
    DR_MODE *dm;
    StgDB *db;

    tile = PS1_P(TILE, *prim_ptr);
    setlen(tile, 3);
    tile->code = 0x60;
    tile->w = 0x140;
    tile->y0 = 0;
    tile->x0 = 0;
    tile->h = 0xF0;
    tile->r0 = arg0;
    tile->g0 = arg0;
    tile->b0 = arg0;
    tile->code |= 2;
    dm = PS1_P(DR_MODE, *prim_ptr + 0x10);
    *prim_ptr = PS1_A(dm);
    SetDrawMode(dm, 0, 0, 0x4F, 0);
    *prim_ptr += 0xC;
    db = PS1_P(StgDB, D_80098934[0]);
    addPrim(&db->ot, tile);
    addPrim(&db->ot, dm);
}
