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

void func_8010097C(void) {
    D_800989FC = 0;
}

void func_8010098C(void) {
    PS1_FN(StgFn, PS1_P(u32, D_8012E8DC[*(s8 *)&D_800C1B62])[*(s8 *)&D_800C1B61])((StgRec *)D_800989F8);
}

void func_801009E0(StgRec *arg0) {
    if (func_8001DA58(0x7B0U) != 0) {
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
        if (func_8001DA58(0x56U) != 0) {
            func_8001D974();
            arg0->f04 = 0xFF;
        }
        break;
    }
}

void func_80100A80(StgRec *arg0) {
    StgPos pt = D_80100004;

    if (func_8001DA58(0x7B0U) != 0) {
        func_8001DDE4(0);
        return;
    }
    switch (arg0->f04) {
    case 0:
        if (func_8001DA58(0x35U) != 0) {
            func_8003AC9C(func_80048C60((s16 *)&pt), 0x31500);
            arg0->f04 = 0xFF;
        } else {
            arg0->f04 = 1;
        }
        break;
    case 1:
        if (func_8001DA58(0x604U) != 0) {
            func_8001DA8C(0x35U);
            func_8001DDE4(0x43);
            arg0->f04 = 0xFF;
        }
        break;
    }
}

void func_80100B70(StgRec *arg0) {
    if (func_8001DA58(0x7B0U) != 0) {
        func_8001DDE4(0);
        return;
    }
    switch (arg0->f04) {
    case 0:
        if (func_8001DA58(0x57U) == 0) {
            func_8001DF10(&D_8012E944);
            arg0->f04 = 1;
        } else {
            arg0->f04 = 0xFF;
        }
        return;
    case 1:
        if (func_8001DA58(0x57U) != 0) {
            func_8001DA8C(0x57U);
            func_8001DDE4(0x44);
            arg0->f04 = 0xFF;
        }
        break;
    }
}

void func_80100C24(StgRec *arg0) {
    if (func_8001DA58(0x7B0) != 0) {
        func_8001DDE4(0);
    }
}

void func_80100C54(StgRec *arg0) {}

void func_80100C5C(StgRec *arg0) {
    if (func_8001DA58(0x7B0) != 0) {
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

void func_80100CD4(StgRec *arg0) {
    switch (arg0->f04) {
    case 0:
        if (func_8001DA58(0x58U) != 0) {
            if (func_8001DA58(0x6CU) == 0) {
                arg0->f04 = 2;
            } else {
                arg0->f04 = 0xFF;
            }
        } else {
            arg0->f04 = 1;
        }
        return;
    case 1:
        if (func_8001DA58(0x58U) != 0) {
            func_8001DA8C(0x58U);
            func_8001DDE4(0x45);
            arg0->f04 = 0xFF;
        }
        break;
    case 2:
        if (func_8001DA58(0x6CU) != 0) {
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

void func_80100DC0(StgRec *arg0) {
    PS1_FN(StgFn, D_8012E94C[arg0->f04])(arg0);
}

extern u8 D_8012EB4C[];
extern u8 D_8012F580[];
extern s16 D_8012F708[4];
extern u16 D_801396F8;

extern u16 D_801396F8;

void func_80100DFC(StgRec *arg0) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s32 tile;

    switch (arg0->f05) {
    case 0:
        if (func_80042238(D_800B51B0) != 0) {
            func_8002EE90(0x15E, 0x80);
            arg0->state = 0x80;
            tile = func_80048C60(D_8012F708);
            D_801396F4 = tile;
            /* The y halfword of the tile's 12-byte IDX row. Stored before the player's stores, which are written through the absolute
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
                ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[D_801396F4].b = D_801396F8; /* PS1-layout */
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

void func_80101464(StgRec *arg0) {
    if (arg0->f10 == 0) {
        ((PL_WORK *)D_800B51B0)->f00 &= 0xFD;
    }
}

void func_80101494(StgRec *arg0) {}

void func_8010149C(StgRec *arg0) {}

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


void func_8010160C(StgRec *arg0) {
    StgMove *m;
    s32 mask;
    s32 idx;

    if (arg0->f10 == 0) { /* f10 is read again in each case: caching it in a local changes 18 lines and shrinks the function from 488 to 476 B */
        m = (StgMove *)PS1_P(StgRec, *(u32 *)((u8 *)arg0 + 0x50)); /* PS1-layout: a word over f50 and pad52 */
        m->pos.y = -1;
        m->pos.z = -0xC0;
        m->fix.y = 0xFFFF0000;
        m->pos.x = 0;
        m->fix.x = 0;
        m->fix.z = 0xFF400000;
        m->rot.z = 0;
        m->rot.x = 0;
        m->rot.y = 0;
        arg0->f06 = 0;
    }
    switch (arg0->f06) {
    case 0:
        if (arg0->f10 == 0x96) {
            arg0->f06++;
        }
        break;
    case 1:
        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[D_801396F4].b += 4; /* PS1-layout */
        PS1_P(StgRec, arg0->f28)->f38.y += 4; /* f28 is read again in case 2: caching it in a local changes 14 lines (488 -> 480 B) */
        PS1_P(StgRec, arg0->f2C)->f38.y += 4; /* same for f2C: 23 lines (488 -> 480 B) */
        PS1_P(StgRec, *(u32 *)((u8 *)arg0 + 0x4C))->f38.y += 4; /* PS1-layout: a word over f4C and f4E */
        if (arg0->f10 == 0x116) {
            arg0->f06++;
        }
        break;
    case 2:
        mask = ~2; /* the original keeps -3 in a register for the three ANDs; the literal ~2 gives andi 0xFD */
        PS1_P(StgRec, arg0->f28)->f00 &= mask;
        PS1_P(StgRec, arg0->f2C)->f00 &= mask;
        PS1_P(StgRec, *(u32 *)((u8 *)arg0 + 0x4C))->f00 &= mask; /* PS1-layout: a word over f4C and f4E */
        idx = D_801396F4; /* read once: the call argument reuses the register of the index */
        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[idx].b = D_801396F8; /* PS1-layout */
        func_8003AC9C(idx, 0x31500);
        arg0->f06++;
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

void func_80101A8C(StgRec *arg0) {
    if (arg0->f10 >= 5) {
        func_801022DC((s32)PS1_A(arg0), 0);
    }
}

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

void func_80101B38(StgRec *arg0) {
    func_801022DC(PS1_A(arg0), 0x1);
}

void func_80101B58(StgRec *arg0) {
    func_801022DC(PS1_A(arg0), 0x2);
}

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

void func_80101BF0(StgRec *arg0) {
    u16 temp_v0;
    StgMove *temp_v1;

    temp_v1 = PS1_P(StgMove, *(u32 *)((u8 *)arg0 + 0x50)); /* PS1-layout: a word over f50 and pad52 */
    temp_v0 = temp_v1->pos.z + 3;
    temp_v1->pos.z = temp_v0;
    temp_v1->fix.z = (s32)((u32)temp_v0 << 0x10);
}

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

void func_80101FFC(StgRec *arg0) {
    if (arg0->f10 < 0x55) {
        func_801022DC((s32)PS1_A(arg0), 1);
    }
}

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

void func_80102290(StgRec *arg0) {
    if (arg0->f10 == 0xDC) {
        func_80017C30(0xA);
        arg0->state = (u8) (arg0->state | 0x80);
    }
}

extern u8 D_8012F710[][7];

void func_801022DC(s32 arg0, s32 arg1) {
    u32 sel;
    u8 shade; /* narrow: widening shade to u32/s32 changes 16 lines */
    u32 *prim_ptr;
    TILE *t;
    DR_MODE *dm;
    StgDB *db;

    /* rows are 7 bytes apart but the column is rand() & 7 (0..7), so a pick of 7 reads the next row's first byte: the original's indexing, kept */
    sel = D_8012F710[arg1][rand() & 7];
    if (sel != 0) {
        prim_ptr = (u32 *)MEMMAP_PTR(SCRATCHPAD(0x70));
        shade = sel & 0x7F;
        t = PS1_P(TILE, *prim_ptr);
        setTile(t);
        t->w = 0x140;
        t->y0 = 0;
        t->x0 = 0;
        t->h = 0xF0;
        t->b0 = shade;
        t->g0 = shade;
        t->r0 = shade;
        setSemiTrans(t, 1);
        dm = PS1_P(DR_MODE, *prim_ptr + 0x28);
        *prim_ptr = PS1_A(dm);
        SetDrawMode(dm, 0, 0, (((sel >> 7) + 1) << 5) | 0xF, NULL);
        *prim_ptr += 0x28;
        db = PS1_P(StgDB, D_80098934[0]);
        addPrim(&db->ot, t);
        addPrim(&db->ot, dm);
    }
}

void func_80102438(s32 arg0) {
    u32 *p = &D_8012F74C[arg0];

    D_80139702 = 0;
    D_80139701 = 0;
    D_80139700 = 0;
    D_80139708 = *p;
}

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

void func_80102CA4(StgRec *arg0) {
    if (arg0->f10 == 0) {
        PS1_P(StgRec, arg0->f24)->f09 = 0;
    }
}

void func_80102CC8(StgRec *arg0) {
    if (arg0->f10 == 0) {
        func_80102590(0xE);
        D_800BBA90 = 3;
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

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80102DD8);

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

void func_801030A8(StgRec *arg0) {
    if (arg0->f10 == 0) {
        func_80031A4C(PS1_P(u8, arg0->f28));
        D_800BBB00 = 0;
        func_80102590(0xA);
    }
}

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

/* The step of an object driven by its handler table (the address at +0xA4, handler 1), like func_80100FC4 but keyed on the flag word
 * D_801396FC: state 0 runs the handler and, once bit 0 of the flags is set without bit 7, sets bit 1, starts fade request 8 and goes to
 * state 0 of the next mode; state 1 only runs the handler; state 2 runs it with the same test (without setting bit 1) until byte +8 reads
 * 0xFF. Bit 0 of the flags is set when func_8001DE84 reports the skip button. */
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
            D_800BBA90 = 0;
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

void func_801039A0(StgRec *arg0) {
    PS1_FN(StgFn, D_8012FED8[arg0->f04])(arg0);
}

void func_801039DC(s32 arg0) {
    u32 *p = &D_8012FF0C[arg0];

    D_80139716 = 0;
    D_80139715 = 0;
    D_80139714 = 0;
    D_8013971C = *p;
}

void func_80103A14(s32 arg0) {
    u32 *p = &D_8012FF50[arg0];

    D_80139719 = 0;
    D_80139718 = 0;
    D_80139717 = 0;
    D_80139720 = *p;
}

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
