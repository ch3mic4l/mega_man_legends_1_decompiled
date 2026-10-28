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

/* Switch on f05, then always func_8001EC0C() and func_8001F070(). Case 0: func_8001E6C0(0, 0,
 * 0), sets D_800BC7F0 and fA4 to addresses of D_801231F4 and D_80123240, clears the word at +0xC
 * and state, f05 += 1 and falls into 1. Case 1: when func_80042238(player) is nonzero, sets
 * player kind = 3, f09 = 1, saved position (0, -1, -0x2580), saved rot.y = 0x800, f448 = 0x30,
 * D_800C0F96[0] = 0, fBD |= 0x10, the saved fix from the saved position << 16, calls
 * func_8001EAE8(&D_801231E0), f05 += 1. Case 2: player f09 += 1, f05 += 1. Case 3: D_800AD146 =
 * 0x6E, player fBD |= 0x20, Cd_enqueue_4_id(0xB000A), f05 += 1. Case 4: when func_8001D878() is
 * nonzero: func_8001F1DC(), D_800BC7F0 and fA4 to D_80123250 and D_80123468, f05 = 0, f04 += 1. */
void func_8010246C(StgRec *arg0) {
    PL_WORK *pl;

    pl = (PL_WORK *)D_800B51B0;
    switch (arg0->f05) {
    case 0:
        func_8001E6C0(0, 0, 0);
        D_800BC7F0 = PS1_A(&D_801231F4);
        ((StgHdlRec *)arg0)->fA4 = PS1_A(&D_80123240);
        *(u32 *)((u8 *)arg0 + 0xC) = 0; /* PS1-layout: a word over f0C..f0F */
        arg0->state = 0;
        arg0->f05 += 1;
        /* fall through */
    case 1:
        if (func_80042238((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 1;
            pl->savedPos.y = -1;
            pl->savedPos.z = -0x2580;
            pl->savedRot.y = 0x800;
            pl->savedPos.x = 0;
            pl->savedRot.x = 0;
            pl->savedRot.z = 0;
            pl->f448 = 0x30;
            D_800C0F96[0] = 0;
            pl->fBD |= 0x10;
            pl->savedFix.x = (s32)((u32)pl->savedPos.x << 0x10);
            pl->savedFix.y = (s32)((u32)pl->savedPos.y << 0x10);
            pl->savedFix.z = (s32)((u32)pl->savedPos.z << 0x10);
            func_8001EAE8((u8 *)&D_801231E0);
            arg0->f05 += 1;
        }
        break;
    case 2:
        pl->f09 += 1;
        arg0->f05 += 1;
        break;
    case 3:
        D_800AD146 = 0x6E;
        pl->fBD |= 0x20;
        Cd_enqueue_4_id(0xB000A);
        arg0->f05 += 1;
        break;
    case 4:
        if (func_8001D878() != 0) {
            func_8001F1DC();
            D_800BC7F0 = PS1_A(&D_80123250);
            ((StgHdlRec *)arg0)->fA4 = PS1_A(&D_80123468);
            arg0->f05 = 0;
            arg0->f04 += 1;
        }
        break;
    }
    func_8001EC0C();
    func_8001F070();
}

/* If arg0->f08 (+0x08) is not 0xFF: when func_8001DE84() is non-zero sets state (+0x0A) = 1, f05 = 0 and steps f04 (+0x04);
 * then calls the handler whose address is word 1 of the table at fA4 (+0xA4). If f08 is 0xFF: f05 = 1 and f04 steps.
 * Always ends with func_8001F070(). */
void func_8010263C(StgRec *arg0) {
    if (arg0->f08 != 0xFF) {
        if (func_8001DE84() != 0) {
            arg0->state = 1;
            arg0->f05 = 0;
            arg0->f04 += 1;
        }
        PS1_FN(StgHdlFn, PS1_P(u32, ((StgHdlRec *)arg0)->fA4)[1])((StgHdlRec *)arg0);
    } else {
        arg0->f05 = 1;
        arg0->f04 += 1;
    }
    func_8001F070();
}

/* Five-step sequence on arg0->f05 (+0x05). Step 0: func_8003697C(), then sets the Player_work fields kind = 3, f09 = 1, the
 * saved position to (-0x72D, -0x301, 0x9D) with its 16.16 copy, the saved rotation to (0, 0xA08, 0), f448 = 0 and sets
 * mask 0x10 of fBD. Step 1: Cd_enqueue_2(0, 1, 0), func_80031824(f24), func_80042314(Player_work) and, when state (+0x0A)
 * is non-zero, D_800A395C = 1 and func_80039820(). Step 2: waits for D_80098788 == 0, calls func_80053A08(0, 0xB).
 * Step 3: waits until mask 0x08000000 of D_80098A58 is clear, calls func_8001A008(9, 0, 0). Step 4: f00 = 0. */
void func_801026CC(StgRec *arg0) {
    switch (arg0->f05) {
    case 0:
        func_8003697C();
        ((PL_WORK *)D_800B51B0)->kind = 3;
        ((PL_WORK *)D_800B51B0)->f09 = 1;
        ((PL_WORK *)D_800B51B0)->savedPos.x = -0x72D;
        ((PL_WORK *)D_800B51B0)->savedPos.y = -0x301;
        ((PL_WORK *)D_800B51B0)->savedPos.z = 0x9D;
        ((PL_WORK *)D_800B51B0)->savedFix.x = 0xF8D30000;
        ((PL_WORK *)D_800B51B0)->savedFix.y = 0xFCFF0000;
        ((PL_WORK *)D_800B51B0)->savedFix.z = 0x9D0000;
        ((PL_WORK *)D_800B51B0)->savedRot.x = 0;
        ((PL_WORK *)D_800B51B0)->savedRot.y = 0xA08;
        ((PL_WORK *)D_800B51B0)->savedRot.z = 0;
        ((PL_WORK *)D_800B51B0)->f448 = 0;
        ((PL_WORK *)D_800B51B0)->fBD |= 0x10;
        arg0->f05 += 1;
        return;
    case 1:
        Cd_enqueue_2(0, 1, 0);
        func_80031824(PS1_P(u8, arg0->f24));
        func_80042314(D_800B51B0);
        if (arg0->state != 0) {
            D_800A395C = 1;
            func_80039820();
        }
        arg0->f05 += 1;
        return;
    case 2:
        if (D_80098788 == 0) {
            func_80053A08(0, 0xB);
            arg0->f05 += 1;
        }
        return;
    default:
        return;
    case 3:
        if (!(D_80098A58 & 0x08000000)) {
            func_8001A008(9, 0, 0);
            arg0->f05 += 1;
        }
        break;
    case 4:
        arg0->f00 = 0;
        break;
    }
}

/* Calls func_8001EC0C(); arg0 is unused. */
void func_80102878(StgHdlRec *arg0) {
    func_8001EC0C();
}

/* Calls func_8001EC0C(); arg0 is unused. */
void func_80102898(StgHdlRec *arg0) {
    func_8001EC0C();
}

/* Sets D_800C0F96[0] to 0, or to D_800B52D4 once h->f10 (+0x10) is 0x131 or more; then calls func_8001EC0C(). */
void func_801028B8(StgHdlRec *h) {
    D_800C0F96[0] = 0;
    if (((StgRec *)h)->f10 >= 0x131) {
        D_800C0F96[0] = D_800B52D4;
    }
    func_8001EC0C();
}

/* Intro cutscene frame: on frame 0 parks the player at (-0x804, -1, -0xE20) facing 0x800 and sets fBD bit 0x10; on frame 1
 * starts the player (D_800A395C, func_80039820). Before frame 0x78 the pad words D_800C0F96 mirror the player's held
 * buttons (f124), with the pressed ones (f12A) added during frames 0x69..0x75. */
void func_80102908(StgHdlRec *h) {
    PL_WORK *pl;
    StgRec *arg0;
    u16 keys; /* narrow: a u32 or s32 local changes 1 line (the OR takes the other operand order) */

    pl = (PL_WORK *)D_800B51B0;
    arg0 = (StgRec *)h;
    if (arg0->f10 == 0) {
        pl->savedPos.x = -0x804;
        pl->savedPos.y = -1;
        pl->savedPos.z = -0xE20;
        pl->savedFix.x = (s32)((u32)pl->savedPos.x << 0x10);
        pl->savedFix.y = (s32)((u32)pl->savedPos.y << 0x10);
        pl->savedFix.z = (s32)((u32)pl->savedPos.z << 0x10);
        pl->savedRot.x = 0;
        pl->savedRot.y = 0x800;
        pl->savedRot.z = 0;
        pl->fBD |= 0x10;
    } else if (arg0->f10 == 1) {
        D_800A395C = 1;
        func_80039820();
    }
    D_800C0F96[0] = 0;
    if (arg0->f10 < 0x78) {
        keys = pl->f124; /* read once: re-reading pl->f124 for the OR changes 6 lines and grows the function from 300 to 304 bytes */
        D_800C0F96[0] = keys;
        if ((u32)(arg0->f10 - 0x69) < 0xD) {
            D_800C0F96[0] = keys | pl->f12A;
        }
    }
}

/* Calls the function D_80123490[arg0->f04] (f04 at +0x04) with arg0. */
void func_80102A34(StgRec *arg0) {
    PS1_FN(StgFn, D_80123490[arg0->f04])(arg0);
}

/* Runs once func_80042238(Player_work) is non-zero. If Sce_flag_test(0x626): f0B = 4 and f04 = 4. Otherwise, if flag 0x622
 * is set and 0x62A is not, it calls func_8001DA8C(0x62A) and sets f0B = 0; else f0B is set to 1, 2 or 3 for the flags
 * 0x623, 0x624 and 0x625 (a later flag wins); f04 = 1 follows either of these. Ends with f05 = 0 in both cases. */
void func_80102A70(StgRec *r) {
    if (func_80042238(D_800B51B0) != 0) {
        if (Sce_flag_test(0x626U) != 0) {
            r->f0B = 4;
            r->f04 = 4;
        } else {
            if ((Sce_flag_test(0x622U) != 0) && (Sce_flag_test(0x62AU) == 0)) {
                func_8001DA8C(0x62AU);
                r->f0B = 0;
            } else {
                if (Sce_flag_test(0x623U) != 0) {
                    r->f0B = 1;
                }
                if (Sce_flag_test(0x624U) != 0) {
                    r->f0B = 2;
                }
                if (Sce_flag_test(0x625U) != 0) {
                    r->f0B = 3;
                }
            }
            r->f04 = 1;
        }
        r->f05 = 0;
    }
}

extern u32 D_801238CC[];
extern u32 D_801238E0[];
extern u32 D_801238F4[];

/* Step 0 queues the CD chunk D_801238F4[f0B] (0x000B0004..7); step 1 waits for the drive, then installs the
 * variant's script (D_800BC7F0 = D_801238CC[f0B]) and handler table (fA4 = D_801238E0[f0B]), clears f0C..f0F and
 * the state byte, puts the player in kind 3, and advances f04. */
void func_80102B3C(StgRec *arg0) {
    PL_WORK *pl;

    pl = (PL_WORK *)D_800B51B0;
    switch (arg0->f05) {
    case 0:
        Cd_enqueue_4_id(D_801238F4[arg0->f0B]);
        arg0->f05 += 1;
        break;
    case 1:
        if (func_8001D878() != 0) {
            func_8001E6C0(0, 0, 0);
            D_800BC7F0 = D_801238CC[arg0->f0B];
            ((StgHdlRec *)arg0)->fA4 = D_801238E0[arg0->f0B];
            *(u32 *)((u8 *)arg0 + 0xC) = 0; /* PS1-layout: a word over f0C..f0F */
            pl->kind = 3;
            pl->f09 = 0;
            pl->f00 &= ~2;
            arg0->state = 0;
            func_8001EC0C();
            func_8001F070();
            arg0->f05 = 0;
            arg0->f04 += 1;
        }
        break;
    }
}

/* When func_8001DE84() is non-zero sets mask 0x01 of state (+0x0A). When f08 (+0x08) is 0xFF, or state has mask 0x01 set and mask
 * 0x80 clear: f05 = 0 and f04 steps. Always calls func_8001EC0C() and func_8001F070(). */
void func_80102C5C(StgRec *arg0) {
    if (func_8001DE84() != 0) {
        arg0->state |= 1;
    }
    if ((arg0->f08 == 0xFF) || (((arg0->state & 1) != 0) && !(arg0->state & 0x80))) {
        arg0->f05 = 0;
        arg0->f04 += 1;
    }
    func_8001EC0C();
    func_8001F070();
}

/* Cd_enqueue_2(0, 1, 0), func_8003697C(), func_80042314(Player_work), D_800A395C = 1, func_80039820(), clears flag 0x621
 * (func_8001DCD0) and sets arg0->f00 = 0. */
void func_80102CE8(StgRec *arg0) {
    Cd_enqueue_2(0, 1, 0);
    func_8003697C();
    func_80042314(D_800B51B0);
    D_800A395C = 1;
    func_80039820();
    func_8001DCD0(0x621);
    arg0->f00 = 0;
}

void func_8001F580(s32 a, s32 b, s32 c);
extern u8 D_801234AC[];

/* Sets up the next scene step: func_8002EE90(0x1A, 0x80), func_8001E6C0(0, 0, 0), D_800BC7F0 = D_801238CC[f0B] and fA4 =
 * D_801238E0[f0B], clears the word at +0x0C (f0C..f0F), sets the Player_work fields kind = 3, f09 = 1, the saved position
 * to (0x200, -1, 0) with its 16.16 copy, the saved rotation to (0, 0x800, 0), f448 = 0, clears mask 0x02 of f00 and sets mask
 * 0x10 of fBD. Then func_8001EAE8(D_801234AC), state (+0x0A) = 0x80, func_8001F580(0x60, 0, 1), f05 = 0, f04 steps,
 * func_8001EC0C() and func_8001F070(). */
void func_80102D54(StgRec *arg0) {
    PL_WORK *pl;

    pl = (PL_WORK *)D_800B51B0;
    func_8002EE90(0x1A, 0x80);
    func_8001E6C0(0, 0, 0);
    D_800BC7F0 = D_801238CC[arg0->f0B]; /* f0B is read again for the next table, not cached: a local changes 23 lines and shrinks the function from 356 to 344 bytes */
    ((StgHdlRec *)arg0)->fA4 = D_801238E0[arg0->f0B]; /* before the f0C clear: the other order moves this store after the player stores */
    *(u32 *)((u8 *)arg0 + 0xC) = 0; /* PS1-layout: a word over f0C..f0F */
    pl->kind = 3;
    pl->f09 = 1;
    pl->savedPos.x = 0x200;
    pl->savedPos.y = -1;
    pl->savedFix.x = 0x02000000;
    pl->savedFix.y = -0x10000;
    pl->savedPos.z = 0;
    pl->savedFix.z = 0;
    pl->savedRot.x = 0;
    pl->savedRot.y = 0x800;
    pl->savedRot.z = 0;
    pl->f448 = 0;
    pl->f00 &= ~2;
    pl->fBD |= 0x10;
    func_8001EAE8(D_801234AC);
    arg0->state = 0x80;
    func_8001F580(0x60, 0, 1);
    arg0->f05 = 0;
    arg0->f04 += 1;
    func_8001EC0C();
    func_8001F070();
}

/* When func_8001DE84() is non-zero sets mask 0x01 of state (+0x0A). If f08 (+0x08) is 0xFF: f05 = 0 and f04 steps. Otherwise
 * calls the handler at word 1 of the table at fA4 (+0xA4) and, when state has mask 0x01 set and mask 0x80 clear, f05 = 0 and
 * f04 steps. Ends with func_8001EC0C() and func_8001F070(). */
void func_80102EB8(StgRec *arg0) {
    if (func_8001DE84() != 0) {
        arg0->state |= 1;
    }
    if (arg0->f08 == 0xFF) {
        arg0->f05 = 0;
        arg0->f04 += 1;
    } else {
        PS1_FN(StgHdlFn, PS1_P(u32, ((StgHdlRec *)arg0)->fA4)[1])((StgHdlRec *)arg0);
        if ((arg0->state & 1) != 0 && (arg0->state & 0x80) == 0) {
            arg0->f05 = 0;
            arg0->f04 += 1;
        }
    }
    func_8001EC0C();
    func_8001F070();
}

/* Cd_enqueue_2(0, 1, 0), func_8003697C(), D_800A395C = 1. With mask 0x01 of state (+0x0A) set: sets mask 0x02 of Player_work f00,
 * puts the record at f24 (+0x24) at position (0x200, -0x4B0, 0x800) with f56 = 0 and its 16.16 copies, and calls
 * func_80039820(); without it calls func_8003A264(). Then func_80042314(Player_work), clears flag 0x621, calls func_801188E4
 * and func_8003187C on the f24 record and sets arg0->f00 = 0. */
void func_80102F5C(StgRec *arg0) {
    StgRec *temp_s0;

    temp_s0 = PS1_P(StgRec, arg0->f24);
    Cd_enqueue_2(0, 1, 0);
    func_8003697C();
    D_800A395C = 1;
    if (arg0->state & 1) {
        ((PL_WORK *)D_800B51B0)->f00 |= 2;
        temp_s0->pos.x = 0x200;
        temp_s0->pos.y = -0x4B0;
        temp_s0->pos.z = 0x800;
        temp_s0->f56 = 0;
        temp_s0->f1C = (s32)((u32)temp_s0->pos.x << 0x10);
        temp_s0->f20 = (s32)((u32)temp_s0->pos.y << 0x10);
        temp_s0->f24 = (s32)((u32)temp_s0->pos.z << 0x10);
        func_80039820();
    } else {
        func_8003A264();
    }
    func_80042314(D_800B51B0);
    func_8001DCD0(0x621U);
    func_801188E4(temp_s0);
    func_8003187C((u8 *)temp_s0);
    arg0->f00 = 0;
}

s32 Cd_is_busy(void);

/* Three-step sequence: start event 0xA once the flag clears, queue a CD read
 * (0x20000013) after 100 frames once the CD is idle, then wait for the
 * fade and restart. */
void func_8010305C(StgRec *arg0) {
    switch (arg0->f06) {
    case 0:
        if (D_80098788 == 0) {
            func_8001A008(0xA, 0, 0);
            arg0->f06 += 1;
        }
        break;
    case 1:
        if (Cd_is_busy() == 0 && arg0->f10 >= 0x65) {
            Cd_enqueue_4_id(0x20000013U);
            arg0->f06 += 1;
        }
        break;
    case 2:
        if (func_8001D878() != 0) {
            arg0->f06 = 0;
            func_8001F158();
        }
        break;
    }
}

/* Clears mask 0x80 of state (+0x0A) when f10 (+0x10) is 2. */
void func_8010313C(StgRec *arg0) {
    if (arg0->f10 == 2) {
        arg0->state = (u8) (arg0->state & 0x7F);
    }
}

/* When f10 (+0x10) is 0, puts the record at f24 (+0x24) at position (-0x6E0, -0x640, 0x20D0) with rot.y = 0xF80 and the
 * 16.16 copies of the position. */
void func_80103164(StgRec *arg0) {
    StgMove *c;

    if (arg0->f10 == 0) {
        c = PS1_P(StgMove, arg0->f24);
        c->pos.x = -0x6E0;
        c->pos.y = -0x640;
        c->pos.z = 0x20D0;
        c->rot.y = 0xF80;
        c->fix.x = (s32)((u32)c->pos.x << 16);
        c->fix.y = (s32)((u32)c->pos.y << 16);
        c->fix.z = (s32)((u32)c->pos.z << 16);
    }
}

/* When f10 (+0x10) is 0, sets mask 0x02 of Player_work f00 and puts the record at f24 (+0x24) at position (0x200, -0x708,
 * 0x800) with rot.y = 0 and the 16.16 copies of the position. */
void func_801031C4(StgRec *arg0) {
    StgMove *c;

    if (arg0->f10 == 0) {
        ((PL_WORK *)D_800B51B0)->f00 |= 2;
        c = PS1_P(StgMove, arg0->f24);
        c->pos.x = 0x200;
        c->pos.y = -0x708;
        c->pos.z = 0x800;
        c->rot.y = 0;
        c->fix.x = (s32)((u32)c->pos.x << 16);
        c->fix.y = (s32)((u32)c->pos.y << 16);
        c->fix.z = (s32)((u32)c->pos.z << 16);
    }
}

void func_80103238(StgHdlRec *arg0) {}

/* Sets f08 (+0x08) of the record at f24 (+0x24) to 2 when f10 (+0x10) is 0, and to 1 when f10 is 0x59. */
void func_80103240(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0) {
        PS1_P(StgRec, ((StgRec *)h)->f24)->f08 = 2;
    }
    if (((StgRec *)h)->f10 == 0x59) {
        PS1_P(StgRec, ((StgRec *)h)->f24)->f08 = 1;
    }
}

/* By the value of f10 (+0x10), sets f08 (+0x08) of the records at f2C (+0x2C) and f28 (+0x28): 0xF: f2C = 2; 0x1E: f28 =
 * 5; 0x37: f28 = 3; 0x3B: f2C = 1 and f28 = 4. */
void func_80103280(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0xF) {
        PS1_P(StgRec, ((StgRec *)h)->f2C)->f08 = 2;
    }
    if (((StgRec *)h)->f10 == 0x1E) {
        PS1_P(StgRec, ((StgRec *)h)->f28)->f08 = 5;
    }
    if (((StgRec *)h)->f10 == 0x37) {
        PS1_P(StgRec, ((StgRec *)h)->f28)->f08 = 3;
    }
    if (((StgRec *)h)->f10 == 0x3B) {
        PS1_P(StgRec, ((StgRec *)h)->f2C)->f08 = 1;
        PS1_P(StgRec, ((StgRec *)h)->f28)->f08 = 4;
    }
}

/* By the value of f10 (+0x10): at 0 sets f08 (+0x08) of the record at f24 to 4 and of the record at f28 to 2; at 0x3B calls
 * func_80017C30(0xA); at 0x59 sets f08 of the f24 record to 1. */
void func_80103304(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0) {
        PS1_P(StgRec, ((StgRec *)h)->f24)->f08 = 4;
        PS1_P(StgRec, ((StgRec *)h)->f28)->f08 = 2;
    }
    if (((StgRec *)h)->f10 == 0x3B) {
        func_80017C30(0xA);
    }
    if (((StgRec *)h)->f10 == 0x59) {
        PS1_P(StgRec, ((StgRec *)h)->f24)->f08 = 1;
    }
}

void func_80103384(void) {}

/* func_8001E6C0(0, 0, 0), D_800BC7F0 = D_80123944, fA4 (+0xA4) = D_801239C0, clears f0B, state (+0x0A) and the word at
 * +0x0C (f0C..f0F), then func_8002EE90(0x56, 0x80). */
void func_8010338C(StgRec *arg0) {
    func_8001E6C0(0, 0, 0);
    D_800BC7F0 = PS1_A(D_80123944);
    ((StgHdlRec *)arg0)->fA4 = PS1_A(D_801239C0);
    arg0->f0B = 0;
    arg0->state = 0;
    *(u32 *)((u8 *)arg0 + 0xC) = 0; /* PS1-layout: a word over f0C..f0F */
    arg0->state = 0;
    func_8002EE90(0x56, 0x80);
}

/* When f08 (+0x08) is not 0xFF, calls the handler at word 1 of the table at fA4 (+0xA4) with arg0. */
void func_801033F8(StgHdlRec *arg0) {
    if (arg0->f08 != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, arg0->fA4)[1])(arg0);
    }
}
