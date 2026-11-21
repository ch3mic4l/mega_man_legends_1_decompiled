/* st03 (ST03.BIN): STAGE_CARDON_FOREST, the game's save label "Cardon Forest" (docs/stages.md). */
#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "bearing.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "ovl/titlectl.h"
#include "ovl/stgrect.h"
#include "objhdr.h"

#include "psyq/libc.h"
#include "scene.h"
#include "memmap.h"
#include "playerpos.h"
#include "plwork.h"
#include "actorhelpers.h"

void func_80103AB0(s32);
void func_80103BA0(void);
u8 *func_8001EAE8(u8 *arg0);

s32 func_8003648C(void *, u8 *);

void func_8010FB38(StgRec *);
void func_8010FB74(StgRec *);

void func_8010FA58(StgRec *);

void func_8001EC0C(void);
void func_8001F070(void);

void func_8010E820(StgRec *);

s16 Stg_near_move_speed(StgRec *, s32);

void Moji_work_stop_all(void);
s32 func_80053A08(s32, s32);
extern s8 D_800C1B10;


void func_800318D8(u8 *arg0);

void func_80031988(u8 *arg0);

void func_80031824(u8 *arg0);

extern u8 D_80114350[];
extern u8 D_801144E4[];
extern u8 D_801144E8[];
extern u8 D_80114568[];
extern u8 D_8011458C[];
extern u8 D_801145E0[];
/* Stores the PS1 addresses of D_80114350, D_801144E4, D_801144E8, D_80114568, D_8011458C and D_801145E0 in the scratchpad words at +0x58, +0x5C, +0x60, +0x64, +0x68 and +0x6C. */
void func_801004BC(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(D_80114350);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(D_801144E4);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(D_801144E8);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(D_80114568);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(D_8011458C);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(D_801145E0);
}

extern s8 D_800C1B61[];
extern s8 D_800C1B62[];
extern s8 D_800C356D[], D_800B55FE[];
extern u32 D_801146C4[], D_80114918[], D_80114B7C[], D_80114F08[];
extern u32 D_80114BA0[], D_80114D08[]; /* 40-byte and 8-byte records, passed on by address */
s32 Sce_flag_test(u32);
void func_801007B4(void);

/* Draw set-up of the title entry D_800C1B61 selects (the st03 copy of the Stg_entry_setup family, docs/naming.md; it ends in func_801007B4, the controller's next step; the rectangle table is addressed as the constant it is, include/ovl/stgrect.h: the
 * operand order of the original's `addu at,index,at`). The entry's rectangle goes to scratchpad 0x40..0x47, its word to 0x48, 0x8015C000 at 0x4C and a table word at 0x50. Then, with
 * D_800C1B62 zero: entry 1 asks flag 0x1A (set: Game_work 0x89..0x8B = 3, 1, 0 and D_800B55FE = 1; clear and flag 3 clear: D_800B55FE = 0 and the player's byte 0 |= 3), entries 0 and 2
 * store whether flag 0x1A is set in the player's byte 0x44E (which is D_800B55FE, the same byte), the others 0; with D_800C1B62 nonzero no flag is asked: entry 1 sets the three
 * Game_work bytes and byte 0x44E = 1, entries 0 and 2 byte 0x44E = 1, the others 0. The entry byte is reloaded after the branch for the table words and the spawn list, and again
 * after func_8002EA50 for the block and the record. Equivalence test kept: src/pc/functest/st03_Stg_entry_setup.c. */
void Stg_entry_setup(void) {
    s32 rect_off;
    s32 x, y, w, h;
    u32 rect_word;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    func_80022FD4(PS1_P(void, D_801146C4[D_800C1B61[0]]));
    rect_off = D_800C1B61[0] * 8;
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
    rect_word = STAGE_RECT_WORD(rect_off);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)) = STAGE_CLEAR_FIRST;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x48)) = rect_word;
    if (D_800C1B62[0] == 0) {
        switch (D_800C1B61[0]) {
        case 0:
        case 2:
            if (Sce_flag_test(0x1A) == 0) {
                pl->f44E = 0;
            } else {
                pl->f44E = 1;
            }
            break;
        case 1:
            if (Sce_flag_test(0x1A) != 0) {
                D_800C1B89[0] = 3;
                D_800C1B8A[0] = 1;
                D_800C1B8B[0] = 0;
                D_800B55FE[0] = 1;
            } else if (Sce_flag_test(3) == 0) {
                D_800B55FE[0] = 0;
                pl->f00 |= 3;
            }
            break;
        default:
            pl->f44E = 0;
            break;
        }
    } else {
        switch (D_800C1B61[0]) {
        case 1:
            D_800C1B89[0] = 3;
            D_800C1B8A[0] = 1;
            D_800C1B8B[0] = 0;
            /* fall through */
        case 0:
        case 2:
            pl->f44E = 1;
            break;
        default:
            pl->f44E = 0;
            break;
        }
    }
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x50)) = D_80114B7C[D_800C1B61[0]];
    func_8002EA50(PS1_P(u8, D_80114918[D_800C1B61[0]]), D_800C356D[0]);
    func_800371A0((u8 *)&D_80114D08[D_80114F08[D_800C1B61[0]] * 2], (u8 *)&D_80114BA0[D_800C1B61[0] * 10]);
    func_8005DC10(0);
    func_801007B4();
}

extern s32 D_801152E0;
extern StgEnt8 D_801152E4; /* the 8-byte table func_8001E4C4 reads, ahead of D_801152EC */
extern StgEnt8 D_801152EC[];
extern s32 D_800989FC;
void func_8001DEE4(void);
void func_80101B2C(void);

/* func_8001DEE4(); func_8001E4C4(D_801152E4, entry D_800C1B62[0] of D_801152EC, 8 bytes each). When D_800C1B62[0] is 0, one more call follows with entry 14 when Sce_flag_test(2),
 * else 13 when Sce_flag_test(0xE), else 12 when Sce_flag_test(0). Then D_800989FC = 0; when D_801152E0 is 1, func_80101B2C(); D_801152E0 = 0 regardless. */
void func_801007B4(void) {
    func_8001DEE4();
    func_8001E4C4((u8 *)&D_801152E4, (u8 *)&D_801152EC[D_800C1B62[0]]);
    if (D_800C1B62[0] == 0) {
        if (Sce_flag_test(2) != 0) {
            func_8001E4C4((u8 *)&D_801152E4, (u8 *)&D_801152EC[14]);
        } else if (Sce_flag_test(0xE) != 0) {
            func_8001E4C4((u8 *)&D_801152E4, (u8 *)&D_801152EC[13]);
        } else if (Sce_flag_test(0) != 0) {
            func_8001E4C4((u8 *)&D_801152E4, (u8 *)&D_801152EC[12]);
        }
    }
    D_800989FC = 0;
    if (D_801152E0 == 1) {
        func_80101B2C();
    }
    D_801152E0 = 0;
}


extern TitleCtl D_800989F8;
extern u32 D_801150E4[];
extern u32 D_80115124[];

/* The handlers of D_80115124 return 0 (the dispatcher drops it), so the table is called through a value-returning type. */
typedef s32 TitleFnR(TitleCtl *);

/* When Sce_flag_test(0x1FF) is zero, calls the handler D_80115124[D_800C1B61[0]] with D_800989F8. When it is non-zero (re-tested after the first call), calls handler
 * D_800C1B61[0] of the table that D_801150E4[D_800C1B62[0]] points to, with D_800989F8. */
void Stg_area_handler_run(void) {
    if (Sce_flag_test(0x1FF) == 0) {
        PS1_FN(TitleFnR, D_80115124[D_800C1B61[0]])(&D_800989F8);
    }
    if (Sce_flag_test(0x1FF) != 0) {
        PS1_FN(TitleFn, PS1_P(u32, D_801150E4[D_800C1B62[0]])[D_800C1B61[0]])(&D_800989F8);
    }
}


/* When f04 is 0 and Sce_flag_test(2) is zero: func_80103AB0(0x11), f04 = 0xFF. */
void func_8010093C(TitleCtl *h) {
    StgRec *rec = (StgRec *)h;
    if (rec->f04 == 0 && Sce_flag_test(2) == 0) {
        func_80103AB0(0x11);
        rec->f04 = 0xFF;
    }
}

void func_8001DCD0(u32 arg0);
extern s8 D_80114F2C, D_80114F2D;
extern u8 D_80114F2E, D_80114F2F;
void func_80101918(s32);

/* Switch on c->state. State 0 picks by the first set flag of Sce_flag_test: 0xC -> func_80103AB0(5), state 0xFF; 0xE -> func_80103AB0(4), state 0xFF, func_80101918(1);
 * 0xD -> func_80103AB0(3), state 0xFF, func_80101918(1); 0 -> func_80103AB0(2), state 0xFF, func_80101918(0); 4 -> func_80103AB0(1), state 2, func_80101918(0);
 * 3 -> func_80103AB0(0), state 1, func_80101918(0); none -> func_80103AB0(0), func_8001DDE4(8), SCENE_STATE_BYTE = 0, state 1, func_80101918(0).
 * State 1: when flag 3 is set: flag 4 set -> state++; else when flag 0x605 is clear and the player cell ((half at D_800B51C4 >> 9) - D_80114F2C, (half at D_800B51C8 >> 9) -
 * D_80114F2D) is below (D_80114F2E, D_80114F2F) unsigned: func_8001DDE4(8), SCENE_STATE_BYTE = 1, func_8001DA8C(0x605).
 * State 2: flag 0 set -> state++; else when flag 0x604 is set: func_8001DCD0(0x604), func_8001DDE4(8), SCENE_STATE_BYTE = 2. */
void func_80100990(TitleCtl *c) {
    switch (c->state) {
    case 0:
        if (Sce_flag_test(0xC) != 0) {
            func_80103AB0(5);
            c->state = 0xFF;
        } else if (Sce_flag_test(0xE) != 0) {
            func_80103AB0(4);
            c->state = 0xFF;
            func_80101918(1);
        } else if (Sce_flag_test(0xD) != 0) {
            func_80103AB0(3);
            c->state = 0xFF;
            func_80101918(1);
        } else if (Sce_flag_test(0) != 0) {
            func_80103AB0(2);
            c->state = 0xFF;
            func_80101918(0);
        } else if (Sce_flag_test(4) != 0) {
            func_80103AB0(1);
            c->state = 2;
            func_80101918(0);
        } else if (Sce_flag_test(3) != 0) {
            func_80103AB0(0);
            c->state = 1;
            func_80101918(0);
        } else {
            func_80103AB0(0);
            func_8001DDE4(8);
            SCENE_STATE_BYTE = 0;
            c->state = 1;
            func_80101918(0);
        }
        break;
    case 1:
        if (Sce_flag_test(3) != 0) {
            if (Sce_flag_test(4) != 0) {
                goto adv;
            }
            if (Sce_flag_test(0x605) == 0) {
                s32 x = ((s16) * (u16 *)D_800B51C4 >> 9) - D_80114F2C;
                s32 y = ((s16) * (u16 *)D_800B51C8 >> 9) - D_80114F2D;
                if ((u32)x < D_80114F2E && (u32)y < D_80114F2F) {
                    func_8001DDE4(8);
                    SCENE_STATE_BYTE = 1;
                    func_8001DA8C(0x605);
                }
            }
        }
        break;
    case 2:
        if (Sce_flag_test(0) != 0) {
            goto adv;
        }
        if (Sce_flag_test(0x604) != 0) {
            func_8001DCD0(0x604);
            func_8001DDE4(8);
            SCENE_STATE_BYTE = 2;
        }
        break;
    }
    return;
adv:
    c->state++;
}

extern u32 D_800C4C6C[];

/* State machine of a scene controller on ctl->state. State 0 tests scene flags (func_8001DA58) in a fixed order and calls func_80103AB0
 * with a number chosen by the first flag that is set (the branch needing flags 1 and 2 calls func_8001DDE4(8) and sets SCENE_STATE_BYTE to
 * 3 instead; the flag 0xC branch also calls func_80103CC4(0) and func_8001EAE8 when flag 0x22 is set and flag 0x45 is clear), then sets the
 * state to 2 or 0xFF (the last three branches call func_8001DA8C(0x60A) first). State 2 sets 0xFF on flag 6, or on flag 0x604 clears it,
 * calls func_8001DDE4(8) and sets SCENE_STATE_BYTE to 4. State 3 acts on flag 0x1A (func_80053A08, func_80103BA0, func_80103AB0(0xA), state
 * 0xFF). State 4 keeps D_800C4C6C[0] across func_8001DDE4(0x60) and goes to state 5. State 5, on flag 0x45, calls func_80031824 on the
 * record that slot points to when its first byte is nonzero, calls func_8001DDE4(0x61), func_8001DA8C(0x46) and goes to state 0xFF. State
 * 0xFF does nothing. */
#ifdef NON_MATCHING
/* FUNCTIONAL: title-controller state handler. Direct literal tail calls and a typed
 * actor used for its flag and free call reduce the strict diff from 68 to 37 lines.
 * The C is 728 B against 724 B: register allocation, the actor-slot base reload and
 * delay-slot scheduling still differ. Equivalence: src/pc/functest/st03_func_80100BF8.c. */
void func_80103CC4(s8);
void func_8001DA8C(u32 arg0);
extern u8 D_80116754[];

void func_80100BF8(TitleCtl *ctl) {
    u8 *spawned; /* the object func_8001EAE8 returns for the table at D_80116754 */
    ObjHdr *actor;
    u32 val; /* the first actor slot saved across the scene change in state 4 */

    switch (ctl->state) {
    case 0:
        if (Sce_flag_test(6) != 0) {
            func_80103AB0(0x10);
            ctl->state = 0xFF;
        } else if (Sce_flag_test(0x17) != 0) {
            func_80103AB0(0xC);
            ctl->state = 2;
        } else if (Sce_flag_test(1) != 0 && Sce_flag_test(2) != 0) {
            ctl->state = 2;
            func_8001DDE4(8);
            SCENE_STATE_BYTE = 3;
        } else if (Sce_flag_test(0x1A) != 0) {
            func_80103AB0(0xA);
            ctl->state = 0xFF;
        } else if (Sce_flag_test(0xC) != 0) {
            func_80103AB0(9);
            if (Sce_flag_test(0x22) != 0 && Sce_flag_test(0x45) == 0) {
                func_80103CC4(0);
                spawned = func_8001EAE8(D_80116754);
                spawned[6] &= 0xDF; /* PS1-layout */
            }
            ctl->state = 0xFF;
        } else if (Sce_flag_test(0xE) != 0) {
            func_80103AB0(8);
            ctl->state = 0xFF;
        } else {
            if (Sce_flag_test(0xD) != 0) {
                func_80103AB0(7);
                func_8001DA8C(0x60A);
                ctl->state = 0xFF;
                break;
            }
            if (Sce_flag_test(4) != 0) {
                func_80103AB0(6);
                func_8001DA8C(0x60A);
                ctl->state = 0xFF;
                break;
            }
            func_80103AB0(6);
            func_8001DA8C(0x60A);
            ctl->state = 0xFF;
            break;
        }
        break;
    case 2:
        if (Sce_flag_test(6) != 0) {
            ctl->state = 0xFF;
        } else if (Sce_flag_test(0x604) != 0) {
            func_8001DCD0(0x604);
            func_8001DDE4(8);
            SCENE_STATE_BYTE = 4;
        }
        break;
    case 3:
        if (Sce_flag_test(0x1A) != 0) {
            func_80053A08(0, 0x67);
            func_80103BA0();
            func_80103AB0(0xA);
            ctl->state = 0xFF;
        }
        break;
    case 4:
        val = D_800C4C6C[0];
        func_8001DDE4(0x60);
        D_800C4C6C[0] = val;
        ctl->state = 5;
        break;
    case 5:
        if (Sce_flag_test(0x45) != 0) {
            actor = PS1_P(ObjHdr, D_800C4C6C[0]);
            if (actor->flag != 0) {
                func_80031824((u8 *)actor);
            }
            func_8001DDE4(0x61);
            func_8001DA8C(0x46);
            ctl->state = 0xFF;
        }
        break;
    case 0xFF:
        break;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text", func_80100BF8);
#endif

/* When f04 is 0: calls func_80103AB0(0x16), then sets f04 = 0xFF. */
void func_80100ECC(TitleCtl *h) {
    StgRec *rec = (StgRec *)h;
    if (rec->f04 == 0) {
        func_80103AB0(0x16);
        rec->f04 = 0xFF;
    }
}

/* When f04 is 0: func_80103AB0(0x12), then f04 = 0xFF. */
void func_80100F10(TitleCtl *h) {
    StgRec *rec = (StgRec *)h;
    if (rec->f04 == 0) {
        func_80103AB0(0x12);
        rec->f04 = 0xFF;
    }
}

extern s8 D_80114F30;
extern s8 D_80114F31;
extern u8 D_80114F32;
extern u8 D_80114F33;
void func_8001DDE4(s32 arg0);
void func_8001DA8C(u32 arg0);

/* Title state: state 0 starts the script 0x14 and goes to state 1; state 1 ends the state (f04 = 0xFF) unless the flags 0x2C is set and 0x2D, 0x26, 0x2E clear,
 * and then, while the player stands in the window (D_80114F30.., x and z in 256-unit cells), runs func_8001DDE4(0x1C) and sets the flag 0x2E. */
void func_80100F54(TitleCtl *h) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s32 state = ((StgRec *)h)->f04; /* signed: the range test is slti */
    s32 dx;
    s32 dz;

    if (state != 1) {
        if (state >= 2) {
            return;
        }
        if (state != 0) {
            return;
        }
        func_80103AB0(0x14);
        ((StgRec *)h)->f04 = 1;
    }
    if (Sce_flag_test(0x2C) != 0 && Sce_flag_test(0x2D) == 0 && Sce_flag_test(0x26) == 0 && Sce_flag_test(0x2E) == 0) {
        /* the halfwords read unsigned and sign-extended by the shift (lhu; sll 16; sra 24): a plain s16 read becomes lh; sra 8 */
        dx = ((s32)((u32)*(u16 *)&pl->pos.x << 16) >> 24) - D_80114F30;
        dz = ((s32)((u32)*(u16 *)&pl->pos.z << 16) >> 24) - D_80114F31;
        if ((u32)dx < D_80114F32 && (u32)dz < D_80114F33) {
            func_8001DDE4(0x1C);
            func_8001DA8C(0x2E);
        }
    } else {
        ((StgRec *)h)->f04 = 0xFF;
    }
}

u8 *func_80031418(void);

/* When f04 is 0: obj = func_80031418(); when non-NULL, bytes 0, 2 and 4 of it = 1, 9 and 2. Then f04 = 0xFF. */
void func_80101064(TitleCtl *h) {
    u8 *obj;

    if (((StgRec *)h)->f04 == 0) {
        obj = func_80031418();
        if (obj != NULL) {
            obj[0] = 1; /* PS1-layout */
            obj[2] = 9; /* PS1-layout */
            obj[4] = 2; /* PS1-layout */
        }
        ((StgRec *)h)->f04 = 0xFF;
    }
}

/* When state is 0: func_80103AB0(0x13), func_80103AB0(0x25), state = 0xFF. */
void func_801010C8(TitleCtl *ctl) {
    if (ctl->state == 0) {
        func_80103AB0(0x13);
        func_80103AB0(0x25);
        ctl->state = 0xFF;
    }
}

/* When f04 is 0: func_80103AB0(0x15), then f04 = 0xFF. */
void func_80101114(TitleCtl *h) {
    StgRec *rec = (StgRec *)h;
    if (rec->f04 == 0) {
        func_80103AB0(0x15);
        rec->f04 = 0xFF;
    }
}

/* No-op handler; leaves the supplied record unchanged. */
void func_80101158(TitleCtl *ctl) {}

/* When state is 0: func_80103AB0(0x13), func_80103AB0(0x25), state = 0xFF (the same body as func_801010C8). */
void func_80101160(TitleCtl *ctl) {
    if (ctl->state == 0) {
        func_80103AB0(0x13);
        func_80103AB0(0x25);
        ctl->state = 0xFF;
    }
}

/* When f04 is 0: func_80103AB0(0x15), then f04 = 0xFF. */
void func_801011AC(TitleCtl *h) {
    StgRec *rec = (StgRec *)h;
    if (rec->f04 == 0) {
        func_80103AB0(0x15);
        rec->f04 = 0xFF;
    }
}

/* When f04 is 0: func_80103AB0(0x17), then f04 = 0xFF. */
void func_801011F0(TitleCtl *h) {
    StgRec *rec = (StgRec *)h;
    if (rec->f04 == 0) {
        func_80103AB0(0x17);
        rec->f04 = 0xFF;
    }
}

/* When f04 is 0: func_80103AB0(0x18), then f04 = 0xFF. */
void func_80101234(TitleCtl *h) {
    StgRec *rec = (StgRec *)h;
    if (rec->f04 == 0) {
        func_80103AB0(0x18);
        rec->f04 = 0xFF;
    }
}

/* When f04 is 0: func_80103AB0(0x19), then f04 = 0xFF. */
void func_80101278(TitleCtl *h) {
    StgRec *rec = (StgRec *)h;
    if (rec->f04 == 0) {
        func_80103AB0(0x19);
        rec->f04 = 0xFF;
    }
}

/* No-op handler; leaves the supplied record unchanged. */
void func_801012BC(TitleCtl *ctl) {}

/* When f04 is 0: func_80103AB0(0x13), then f04 = 0xFF. */
void func_801012C4(TitleCtl *h) {
    StgRec *rec = (StgRec *)h;
    if (rec->f04 == 0) {
        func_80103AB0(0x13);
        rec->f04 = 0xFF;
    }
}

/* When f04 is 0: func_80103AB0(0x15), then f04 = 0xFF. */
void func_80101308(TitleCtl *h) {
    StgRec *rec = (StgRec *)h;
    if (rec->f04 == 0) {
        func_80103AB0(0x15);
        rec->f04 = 0xFF;
    }
}

/* When f04 is 0: func_80103AB0(0x1A), then f04 = 0xFF. */
void func_8010134C(TitleCtl *h) {
    StgRec *rec = (StgRec *)h;
    if (rec->f04 == 0) {
        func_80103AB0(0x1A);
        rec->f04 = 0xFF;
    }
}

/* When f04 is 0: func_80103AB0(0x1B), then f04 = 0xFF. */
void func_80101390(TitleCtl *h) {
    StgRec *rec = (StgRec *)h;
    if (rec->f04 == 0) {
        func_80103AB0(0x1b);
        rec->f04 = 0xFF;
    }
}

/* When f04 is 0: func_80103AB0(0x1C), then f04 = 0xFF. */
void func_801013D4(TitleCtl *h) {
    StgRec *rec = (StgRec *)h;
    if (rec->f04 == 0) {
        func_80103AB0(0x1c);
        rec->f04 = 0xFF;
    }
}

/* When f04 is 0: func_80103AB0(0x1D), then f04 = 0xFF. */
void func_80101418(TitleCtl *h) {
    StgRec *rec = (StgRec *)h;
    if (rec->f04 == 0) {
        func_80103AB0(0x1d);
        rec->f04 = 0xFF;
    }
}

/* When f04 is 0: func_80103AB0(0x1E), then f04 = 0xFF. */
void func_8010145C(TitleCtl *h) {
    StgRec *rec = (StgRec *)h;
    if (rec->f04 == 0) {
        func_80103AB0(0x1e);
        rec->f04 = 0xFF;
    }
}

/* When f04 is 0: func_80103AB0(0x1F), then f04 = 0xFF. */
void func_801014A0(TitleCtl *h) {
    StgRec *rec = (StgRec *)h;
    if (rec->f04 == 0) {
        func_80103AB0(0x1f);
        rec->f04 = 0xFF;
    }
}

/* When f04 is 0: func_80103AB0(0x20), then f04 = 0xFF. */
void func_801014E4(TitleCtl *h) {
    StgRec *rec = (StgRec *)h;
    if (rec->f04 == 0) {
        func_80103AB0(0x20);
        rec->f04 = 0xFF;
    }
}

/* When f04 is 0: func_80103AB0(0x21), then f04 = 0xFF. */
void func_80101528(TitleCtl *h) {
    StgRec *rec = (StgRec *)h;
    if (rec->f04 == 0) {
        func_80103AB0(0x21);
        rec->f04 = 0xFF;
    }
}

/* When f04 is 0: func_80103AB0(0x22), then f04 = 0xFF. */
void func_8010156C(TitleCtl *h) {
    StgRec *rec = (StgRec *)h;
    if (rec->f04 == 0) {
        func_80103AB0(0x22);
        rec->f04 = 0xFF;
    }
}

/* When f04 is 0: func_80103AB0(0x23), then f04 = 0xFF. */
void func_801015B0(TitleCtl *h) {
    StgRec *rec = (StgRec *)h;
    if (rec->f04 == 0) {
        func_80103AB0(0x23);
        rec->f04 = 0xFF;
    }
}

/* When f04 is 0: func_80103AB0(0x24), then f04 = 0xFF. */
void func_801015F4(TitleCtl *h) {
    StgRec *rec = (StgRec *)h;
    if (rec->f04 == 0) {
        func_80103AB0(0x24);
        rec->f04 = 0xFF;
    }
}

/* When f04 is 0: func_80103AB0(0x22), then f04 = 0xFF. */
void func_80101638(TitleCtl *h) {
    StgRec *rec = (StgRec *)h;
    if (rec->f04 == 0) {
        func_80103AB0(0x22);
        rec->f04 = 0xFF;
    }
}

/* When f04 is 0: func_80103AB0(0x23), then f04 = 0xFF. */
void func_8010167C(TitleCtl *h) {
    StgRec *rec = (StgRec *)h;
    if (rec->f04 == 0) {
        func_80103AB0(0x23);
        rec->f04 = 0xFF;
    }
}

/* When f04 is 0: func_80103AB0(0x24), then f04 = 0xFF. */
void func_801016C0(TitleCtl *h) {
    StgRec *rec = (StgRec *)h;
    if (rec->f04 == 0) {
        func_80103AB0(0x24);
        rec->f04 = 0xFF;
    }
}

/* Switch on f04: 0 -> when Sce_flag_test(0x235) is non-zero, func_8001DA8C(0x7E2, 0x7E3, 0x7E4, 0x7E8) in turn; 0xFF -> returns 1. Otherwise (after the 0 case)
 * func_8001DA8C(0x1FF) and returns 0. */
s32 func_80101704(TitleCtl *h) {
    StgRec *rec = (StgRec *)h;

    switch (rec->f04) {
    case 0:
        if (Sce_flag_test(0x235U) != 0) {
            func_8001DA8C(0x7E2U);
            func_8001DA8C(0x7E3U);
            func_8001DA8C(0x7E4U);
            func_8001DA8C(0x7E8U);
        }
        break;
    case 0xFF:
        return 1;
    }
    func_8001DA8C(0x1FFU);
    return 0;
}

/* When f04 is 0 and Sce_flag_test(0x235) is non-zero: func_8001DA8C(0x7E2, 0x7E3, 0x7E4, 0x7E8) in turn. Then func_8001DA8C(0x1FF); returns 0. */
s32 func_80101778(TitleCtl *h) {
    StgRec *rec = (StgRec *)h;
    if (rec->f04 == 0 && Sce_flag_test(0x235) != 0) {
        func_8001DA8C(0x7E2);
        func_8001DA8C(0x7E3);
        func_8001DA8C(0x7E4);
        func_8001DA8C(0x7E8);
    }
    func_8001DA8C(0x1FF);
    return 0;
}

/* The same body as func_80101778: when f04 is 0 and Sce_flag_test(0x235) is non-zero: func_8001DA8C(0x7E2, 0x7E3, 0x7E4, 0x7E8) in turn; then func_8001DA8C(0x1FF); returns 0. */
s32 func_801017D8(TitleCtl *h) {
    StgRec *rec = (StgRec *)h;
    if (rec->f04 == 0 && Sce_flag_test(0x235) != 0) {
        func_8001DA8C(0x7E2);
        func_8001DA8C(0x7E3);
        func_8001DA8C(0x7E4);
        func_8001DA8C(0x7E8);
    }
    func_8001DA8C(0x1FF);
    return 0;
}

void func_80101B70(void);
u8 *func_8001EB98(u8 *);
extern u8 D_801151DC[];
/* When f04 is 0 and Sce_flag_test(0x238) is non-zero: if Sce_flag_test(0x239) is non-zero, func_80101B70(); else func_8001DA8C(0x239), func_8001EB98(D_801151DC).
 * Then func_8001DA8C(0x1FF); returns 0. */
s32 func_80101838(TitleCtl *h) {
    if ((((StgRec *)h)->f04 == 0) && (Sce_flag_test(0x238) != 0)) {
        if (Sce_flag_test(0x239) != 0) {
            func_80101B70();
        } else {
            func_8001DA8C(0x239);
            func_8001EB98(D_801151DC);
        }
    }
    func_8001DA8C(0x1FF);
    return 0;
}

/* When f04 is 0 and Sce_flag_test(0x239) is non-zero: func_80101B70(). Then func_8001DA8C(0x1FF); returns 0. */
s32 func_801018B0(TitleCtl *h) {
    if ((((StgRec *)h)->f04 == 0) && (Sce_flag_test(0x239) != 0)) {
        func_80101B70();
    }
    func_8001DA8C(0x1FF);
    return 0;
}

/* An area handler (TitleCtl): sets scene flag 0x1FF (func_8001DA8C), which switches Stg_area_handler_run to its second table, and returns 0. */
s32 Stg_flag_1FF_set(TitleCtl *h) {
    func_8001DA8C(0x1FF);
    return 0;
}

extern u32 D_8011CA70[];

extern u16 D_80115148[], D_80115188[];
extern u8 D_80115150, D_80115151;
extern s16 D_80115152;
extern u32 D_80115154;
extern u8 D_80115160, D_80115161;
extern s16 D_80115162;
extern u32 D_80115164;
extern u8 D_80115170, D_80115171;
extern s16 D_80115172;
extern u32 D_80115174;
extern u8 D_80115180, D_80115181;
extern s16 D_80115182;
extern u32 D_80115184;
extern u8 D_80115190, D_80115191;
extern s16 D_80115192;
extern u32 D_80115194;
extern u8 D_801151A0, D_801151A1;
extern s16 D_801151A2;
extern u32 D_801151A4;
extern u8 D_801151B0, D_801151B1;
extern s16 D_801151B2;
extern u32 D_801151B4;
extern u8 D_801151C0, D_801151C1;
extern s16 D_801151C2;
extern u32 D_801151C4;
u8 *func_8010FD1C(u16 *, u8, u8, s16, u32, u8);

/* D_801152E0 = 1. Case 0 (arg0): four records are made by func_8010FD1C(p, byte, byte, half, word, 0) with p = D_80115148, then +8 halfwords each time, and the byte/half/word
 * fields read from D_80115150, D_80115160, D_80115170, D_80115180 (16 bytes apart); their PS1 addresses go to D_8011CA70[0..3]. Case 1: the same with p = D_80115188 and the
 * fields at D_80115190, D_801151A0, D_801151B0, D_801151C0. */
void func_80101918(s32 variant) {
    u16 *p;
    D_801152E0 = 1;
    switch (variant) {
    case 0:
        p = D_80115148;
        D_8011CA70[0] = PS1_A(func_8010FD1C(p, D_80115150, D_80115151, D_80115152, D_80115154, 0));
        p += 8;
        D_8011CA70[1] = PS1_A(func_8010FD1C(p, D_80115160, D_80115161, D_80115162, D_80115164, 0));
        p += 8;
        D_8011CA70[2] = PS1_A(func_8010FD1C(p, D_80115170, D_80115171, D_80115172, D_80115174, 0));
        p += 8;
        D_8011CA70[3] = PS1_A(func_8010FD1C(p, D_80115180, D_80115181, D_80115182, D_80115184, 0));
        break;
    case 1:
        p = D_80115188;
        D_8011CA70[0] = PS1_A(func_8010FD1C(p, D_80115190, D_80115191, D_80115192, D_80115194, 0));
        p += 8;
        D_8011CA70[1] = PS1_A(func_8010FD1C(p, D_801151A0, D_801151A1, D_801151A2, D_801151A4, 0));
        p += 8;
        D_8011CA70[2] = PS1_A(func_8010FD1C(p, D_801151B0, D_801151B1, D_801151B2, D_801151B4, 0));
        p += 8;
        D_8011CA70[3] = PS1_A(func_8010FD1C(p, D_801151C0, D_801151C1, D_801151C2, D_801151C4, 0));
    }
}

/* For i in 0..3: the record whose PS1 address is D_8011CA70[i] gets f08 = 2. */
void func_80101B2C(void) {
    s16 i = 0; /* asm: `sll v1,v1,16; sra v1,v1,16` narrows the counter (v1/v1) that an addiu steps */

    do {
        PS1_P(StgRec, D_8011CA70[i])->f08 = 2;
        i++;
    } while (i < 4);
}

extern u16 D_800C1B72[];
extern u8 D_80115364[];
extern u8 D_80115368[];
extern u8 D_801151C8[];

/* Scene-flag timer step. The scene flags 0x23B and 0x23A form a two-bit state (sel). When the timer halfword at D_800C1B72 reaches 0xB (state 0), 0x15 (state 1)
 * or 0x1F (state 2), the state advances (0 -> 1, 1 -> 2, 2 -> 3) by setting or clearing the two flags, and the timer restarts. Then the first cnt entries of a record
 * table (base 2, or 10 when D_800C1B61[0] is 8) selected by the state are handed to func_8001EB98, one record of 0x14 bytes each. */
void func_80101B70(void) {
    s32 flag_hi;
    s32 sel;
    u8 *cnt;
    s32 base;
    u32 i;

    flag_hi = Sce_flag_test(0x23BU);
    sel = (flag_hi * 2) | Sce_flag_test(0x23AU);
    /* matching form: each arm takes its own pointer to the timer and the reset tail is written in each arm (one shared pointer or a goto tail moves the registers) */
    switch (sel & 0xFF) {
    case 0: {
        u16 *t = D_800C1B72;
        if (*t >= 0xBU) {
            func_8001DA8C(0x23AU);
            func_8001DCD0(0x23BU);
            *t = 0;
        }
        break;
    }
    case 1: {
        u16 *t = D_800C1B72;
        if (*t >= 0x15U) {
            func_8001DCD0(0x23AU);
            func_8001DA8C(0x23BU);
            *t = 0;
        }
        break;
    }
    case 2: {
        u16 *t = D_800C1B72;
        if (*t >= 0x1FU) {
            func_8001DA8C(0x23AU);
            func_8001DA8C(0x23BU);
            *t = 0;
        }
        break;
    }
    }
    if (D_800C1B61[0] == 8) {
        cnt = D_80115368 + (sel & 0xFF);
        base = 0xA;
    } else {
        cnt = D_80115364 + (sel & 0xFF);
        base = 2;
    }
    i = 0;
    if (*cnt != 0) {
        do {
            func_8001EB98(D_801151C8 + (((base & 0xFF) + (i & 0xFF)) * 0x14));
            i++;
        } while ((i & 0xFF) < *cnt);
    }
}

extern u32 D_80115370[];

/* Runs the handler of a stage record: calls the function that the table D_80115370 holds at the record's byte f04 (offset 0x04), with the record as its argument. */
void func_80101D18(StgRec *obj) {
    PS1_FN(StgFn, D_80115370[obj->f04])(obj);
}

extern u8 D_80115FB4[], D_80115FC4[], D_8011600C[], D_80116034[];
extern u32 D_800BC7F0, D_80098A58, D_8011CB30[];
extern u8 D_800A395C;
extern s8 D_800C1B11;
s32 func_80042238(u8 *);
void func_80042314(u8 *);
void func_8001F1DC(void);
void func_8001E6C0(s32, s32, s32);
void func_8001A008(u16, s32, s32);
void func_8001F158(void);
void func_80030150(s32 *, s16 *);
s32 func_8001DE84(void);
void func_80063BA8(void);
void Cd_enqueue_2(s32, s32, s32);
void func_8001B314(void);

/* The title controller's state handler (D_80115370): state f06 counts up through the switch (cases 0 to 11, most fall into the next); the callback record at
 * cb (byte 0 = 0xFF: none, byte 1 = its answer, the word at 4 its per-frame code) runs after it in states 2 and up, and in states 3 to 10 a finished CD read
 * (func_8001DE84) restarts the sequence at state 11 with the player record's draw vector set again. */
/* Place the player and the actors for the area 1 arrival scene.
 * Advance through the callback records and handle a CD-driven skip. */
void Stg_step_forest_arrival_scene(StgRec *record) {
    TitleCtl *controller = (TitleCtl *)record;
    PL_WORK *player = (PL_WORK *)D_800B51B0;
    StgRec *actor;

    switch (controller->f06) {
    case 0:
        controller->f06++;
    case 1:
        if (func_80042238((u8 *)player) == 0) {
            break;
        }
        func_8001F1DC();
        func_8001E6C0(0, 0, 0);
        D_800BC7F0 = PS1_A(D_80115FC4);
        controller->cb = PS1_A(D_80115FB4);
        controller->f06++;
    case 2: {
        player->kind = 3;
        player->f09 = 1;
        player->savedFix.x = 0xEE180000;
        player->savedFix.y = 0xFFFF0000;
        player->fBD |= 0x10;
        player->savedFix.z = 0x05970000;
        func_80030150(((PlSavedMotionArr *)player)->savedFix.values, ((PlSavedMotionArr *)player)->savedPos.values);
        player->f448 = 0x30;
        player->savedRot.x = 0;
        player->savedRot.y = 0;
        player->savedRot.z = 0;
        actor = PS1_P(StgRec, D_8011CB30[0]);
        actor->f04 = 2;
        actor->f08 = 0;
        actor->f56 = 0xE77;
        actor = PS1_P(StgRec, D_8011CB30[1]);
        actor->f04 = 1;
        actor->f08 = 0;
        actor->f56 = 0xECE;
        controller->f06++;
        break;
    }
    case 3:
        if (D_800C1B11 != 2) {
            break;
        }
        ((u8 *)controller)[7] = 1; /* PS1-layout: TitleCtl byte 7 */
        controller->f06++;
        func_8001F1DC();
        func_8001E6C0(0, 0, 0);
        D_800BC7F0 = PS1_A(D_80116034);
        controller->cb = PS1_A(D_8011600C);
    case 4:
        if (PS1_P(u8, controller->cb)[1] != 1) {
            break;
        }
        controller->f06++;
        player->savedFix.x = 0xEE180000;
        player->savedFix.y = 0xFFFF0000;
        player->savedFix.z = 0x05970000;
        func_80030150(((PlSavedMotionArr *)player)->savedFix.values, ((PlSavedMotionArr *)player)->savedPos.values);
        player->savedRot.y = 0x4E7;
        controller->f0C = 0xF;
        break;
    case 5:
        controller->f0C--;
        if (controller->f0C >= 0) {
            break;
        }
        func_80053A08(0, 1);
        controller->f06++;
        actor = PS1_P(StgRec, D_8011CB30[1]);
        actor->f09 = 3;
        STG_SET_BYTE_PAIR(actor->state, actor->f0B, 0, 0);
        break;
    case 6:
        if (D_80098A58 & 0x08000000) {
            goto wait_cb;
        }
        func_80053A08(0, 2);
        controller->f06++;
        actor = PS1_P(StgRec, D_8011CB30[0]);
        actor->f09 = 1;
        STG_SET_BYTE_PAIR(actor->state, actor->f0B, 0, 0);
        actor = PS1_P(StgRec, D_8011CB30[1]);
        actor->f09 = 0;
        STG_SET_BYTE_PAIR(actor->state, actor->f0B, 0, 0);
    case 7:
        if (D_80098A58 & 0x08000000) {
            goto wait_cb;
        }
        func_8001F158();
        func_80053A08(0, 3);
        controller->f06++;
        actor = PS1_P(StgRec, D_8011CB30[0]);
        actor->f09 = 0;
        STG_SET_BYTE_PAIR(actor->state, actor->f0B, 0, 0);
        actor = PS1_P(StgRec, D_8011CB30[1]);
        actor->f09 = 3;
        STG_SET_BYTE_PAIR(actor->state, actor->f0B, 0, 0);
    case 8:
        if (D_80098A58 & 0x08000000) {
            goto wait_cb;
        }
        func_8001F158();
        controller->f06++;
        actor = PS1_P(StgRec, D_8011CB30[1]);
        actor->f09 = 4;
        STG_SET_BYTE_PAIR(actor->state, actor->f0B, 0, 0);
    case 9:
    wait_cb:
        if (PS1_P(u8, controller->cb)[0] != 0xFF) {
            break;
        }
        func_80053A08(0, 4);
        controller->f06++;
        break;
    case 10:
        if (D_80098A58 & 0x08000000) {
            break;
        }
        controller->f0C = 8;
        controller->f06++;
        break;
    case 11:
        controller->f0C--;
        if (controller->f0C != 0) {
            break;
        }
        func_80042314((u8 *)player);
        controller->f00 = 0;
        D_800A395C = 1;
        func_8001DA8C(3);
        func_80103BA0();
        func_80103AB0(0);
        break;
    }
    if (controller->f06 >= 2 && PS1_P(u8, controller->cb)[0] != 0xFF) {
        PS1_FN(TitleFn, PS1_P(u32, controller->cb)[1])(controller);
    }
    if ((u8)(controller->f06 - 3) < 8 && func_8001DE84() != 0) {
        Moji_work_stop_all();
        func_80063BA8();
        Cd_enqueue_2(0, 1, 0);
        func_8001B314();
        func_8001A008(0x108, 0, 0);
        controller->f06 = 0xB;
        controller->f0C = 1;
        func_8001DA8C(0xA);
        player->savedFix.x = 0xEE180000;
        player->savedFix.y = 0xFFFF0000;
        player->savedFix.z = 0x05970000;
        func_80030150(((PlSavedMotionArr *)player)->savedFix.values, ((PlSavedMotionArr *)player)->savedPos.values);
        player->savedRot.y = 0x4E7;
    }
}

extern u8 D_8011614C[], D_80116164[], D_801164DC[];
extern u32 D_8011CB3C[]; /* the asm names the fourth word of D_8011CB30 on its own; read as an array it is reloaded after each store (a plain scalar or its CSE'd loads change the code) */

/* A title controller's intro scene handler (the same record as func_80103578; f06 is the state, f07 a frame counter, cb the callback record): states 0 and 1 wait
 * for the player record to be free (func_80042238), save its position and angles and skip to state 2; state 2 counts f07 down, waits for the player to stand on
 * the ground (func_80048E6C) and turns the player toward D_801164DC by up to 0x20 a frame; state 3 sets the draw vector and the callback, places the player at a
 * fixed spot and starts the scene object; state 4 waits for the callback to finish (or counts f07, turning the player); 5 and 6 set the scene up for the
 * sequel; 7 ends the controller. A finished CD read (func_8001DE84) in states 2 to 5 jumps ahead (to 6, or to 5 from 4 and 5) with the player placed again. */
/* Turn the player toward the police-car scene and start its actor and dialogue.
 * Set story flag 4 when the sequence finishes. */
void Stg_step_police_car_scene(StgRec *record) {
    TitleScn *controller = (TitleScn *)record;
    PL_WORK *player = (PL_WORK *)D_800B51B0;
    s32 player_y;
    s32 turn_delta;

    switch (controller->f06) {
    case 0:
    case 1:
        if (func_80042238((u8 *)player) == 0) {
            break;
        }
        controller->f07 = 0xA;
        controller->f06 += 2;
        player->kind = 3;
        player->f09 = 1;
        player->fBD |= 0x10;
        player->savedPos = player->pos;
        player->savedFix = player->fix;
        player->savedRot = player->rot;
        player->f448 = 0x30;
    case 2:
        if (controller->f07 != 0) {
            controller->f07--;
            break;
        }
        player_y = player->pos.y;
        if (player_y != func_80048E6C((u8 *)player)) {
            break;
        }
        turn_delta = func_80031BEC((SVECTOR *)&player->pos, (SVECTOR *)D_801164DC, player->rot.y, 0x20); /* PS1-layout */
        if (((u32)turn_delta << 16) == 0) {
            player->f448 = 0x30;
            controller->f06++;
            func_80053A08(0, 0x1F);
        } else {
            player->f448 = 0xD;
            player->savedRot.y = (player->savedRot.y + turn_delta) & 0xFFF;
        }
        break;
    case 3:
        if (D_80098A58 & 0x08000000) {
            break;
        }
        func_8001A008(0x10E, 0, 0);
        func_8001F1DC();
        func_8001E6C0(0, 0, 0);
        D_800BC7F0 = PS1_A(D_80116164);
        controller->cb = PS1_A(D_8011614C);
        player->savedFix.x = 0xF6400000;
        player->savedFix.y = 0xFFFF0000;
        player->savedFix.z = 0x13C90000;
        func_80030150(((PlSavedMotionArr *)player)->savedFix.values, ((PlSavedMotionArr *)player)->savedPos.values); /* PS1-layout */
        player->savedRot.y = 0x8C0;
        PS1_P(u8, D_8011CB3C[0])[9] = 1;
        *(s16 *)(PS1_P(u8, D_8011CB3C[0]) + 0xA) = 0; /* PS1-layout: the state byte and f0B cleared together */
        *(s16 *)(PS1_P(u8, D_8011CB3C[0]) + 0x56) = 0x600; /* PS1-layout */
        controller->f07 = 0xA;
        controller->f06++;
        break;
    case 4:
        if (PS1_P(u8, controller->cb)[1] == 1) {
            if (controller->f07 == 0) {
                player->savedRot.y = (player->savedRot.y + 0x20) & 0xFFF;
            } else {
                controller->f07--;
            }
        } else if (PS1_P(u8, controller->cb)[0] == 0xFF) {
            controller->f06++;
            func_80053A08(0, 0x20);
        }
        break;
    case 5:
        if (D_80098A58 & 0x08000000) {
            break;
        }
        controller->f06 += 2;
        player->savedRot.y = 0;
        D_800A395C = 1;
        func_8001DA8C(4);
        func_80103BA0();
        func_80103AB0(1);
        break;
    case 6:
        controller->f06++;
        player->savedRot.y = 0;
        func_8001DA8C(4);
        func_80103BA0();
        func_80103AB0(1);
        break;
    case 7:
        controller->f00 = 0;
        func_80042314((u8 *)player);
        break;
    }
    if (controller->f06 == 4 && PS1_P(u8, controller->cb)[0] != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, controller->cb)[1])((StgHdlRec *)controller);
    }
    if ((u32)(controller->f06 - 2) < 4 && func_8001DE84() != 0) {
        Moji_work_stop_all();
        func_80063BA8();
        Cd_enqueue_2(0, 1, 0);
        func_8001B314();
        func_8001A008(0x108, 0, 0);
        if (controller->f06 < 4) {
            controller->f06 = 6;
        } else {
            controller->f06 = 5;
        }
        player->savedFix.x = 0xF6400000;
        player->savedFix.y = 0xFFFF0000;
        player->savedFix.z = 0x13C90000;
        func_80030150(((PlSavedMotionArr *)player)->savedFix.values, ((PlSavedMotionArr *)player)->savedPos.values); /* PS1-layout */
    }
}

extern u32 D_8011CB34[], D_8011CB40[], D_8011CB44[]; /* arrays for the same reason as D_8011CB3C: each access loads the pointer again */
extern u8 D_801161D0[], D_801161F8[];
u32 func_8003A13C(void);
void Camera_start_player(void);
void Camera_move_start(s32 *, s32, s32, s32);
void func_80039820(void);
extern s32 D_800A396C;

/* A title controller's second scene handler (the same record as Stg_step_police_car_scene; f06 is the state 0..12, f0C a counter, cb the callback record): state 0 aims the
 * camera helper Camera_move_start at the first actor D_8011CB34, 1 waits for func_8003A13C, 2 sets the player and the draw vector up and starts the three actors
 * D_8011CB3C, D_8011CB40 and D_8011CB34 (byte 4 = 1, byte 8 = 0), 3 to 7 step each actor's mode (bytes 9, 0xA, 0xC, 0xD) as the sound cues 0x2F..0x33 and the
 * script flag 0x606 allow, 8 counts f0C down from 200 and starts the second and the third actor at 0x8C and 0x50, 9 and 10 place the player and the fifth actor
 * D_8011CB44 and count 0xB4 frames, 11 and 12 end the controller. In states 3 to 10 the callback runs; a finished CD read (func_8001DE84) before state 11 jumps to
 * 11 or 12 with the player placed again. The actor pointer is one local reloaded per record (one local for all records: a local per record gets v1 where the original has a2). */
/* Play the officer-triggered scene that unlocks the city gate.
 * Move the camera, time the actor cues and set story flag 0 on exit. */
void Stg_step_city_gate_unlock_scene(StgRec *record) {
    TitleCtl *controller = (TitleCtl *)record;
    PL_WORK *player = (PL_WORK *)D_800B51B0;
    s32 camera_target[4]; /* Camera_move_start copies four words */
    SVECTOR actor_pos;
    u8 *actor;

    switch (controller->f06) {
    case 0:
        actor = PS1_P(u8, D_8011CB34[0]);
        actor_pos = *(SVECTOR *)(actor + 0x14); /* PS1-layout */
        camera_target[0] = *(s16 *)(actor + 0x14); /* PS1-layout */
        camera_target[1] = *(s16 *)(actor + 0x16) - 0x50; /* PS1-layout */
        camera_target[2] = *(s16 *)(actor + 0x18); /* PS1-layout */
        PS1_RESIDUE(camera_target[3]); /* the fourth word is stack residue on the PS1; Camera_move_start copies it, so it is zero on the host */
        Camera_move_start(camera_target, 0x12C, func_80031198(&actor_pos, (SVECTOR *)&player->pos) + 0x20, D_800A396C + 0x61);
        player->fBD |= 0x40;
        player->f00 &= 0xFD;
        controller->f06++;
        break;
    case 1:
        if (func_8003A13C() != 0) {
            break;
        }
        controller->f06++;
        func_80053A08(0, 0x2D);
        break;
    case 2:
        if (D_80098A58 & 0x08000000) {
            break;
        }
        if (func_80042238((u8 *)player) == 0) {
            break;
        }
        Camera_start_player();
        player->fBD &= 0xBF;
        controller->f06++;
        func_8001F1DC();
        func_8001E6C0(0, 0, 0);
        D_800BC7F0 = PS1_A(D_801161F8);
        controller->cb = PS1_A(D_801161D0);
        func_80053A08(0, 0x2E);
        player->kind = 3;
        player->savedFix.x = 0xF4940000;
        player->savedFix.y = 0xFFFF0000;
        player->f09 = 1;
        player->savedFix.z = 0x048C0000;
        player->fBD |= 0x10;
        func_80030150(((PlSavedMotionArr *)player)->savedFix.values, ((PlSavedMotionArr *)player)->savedPos.values);
        player->savedRot.y = 0x82C;
        player->savedRot.x = 0;
        player->savedRot.z = 0;
        player->f448 = 0x30;
        func_80103BA0();
        func_80103AB0(1);
        func_8001DCD0(0x606);
        func_8001DCD0(0x607);
        actor = PS1_P(u8, D_8011CB3C[0]);
        actor[4] = 1; /* PS1-layout */
        actor[8] = 0; /* PS1-layout */
        actor = PS1_P(u8, D_8011CB40[0]);
        actor[4] = 1; /* PS1-layout */
        actor[8] = 0; /* PS1-layout */
        actor = PS1_P(u8, D_8011CB34[0]);
        actor[4] = 1; /* PS1-layout */
        actor[8] = 0; /* PS1-layout */
        break;
    case 3:
        if (D_80098A58 & 0x08000000) {
            break;
        }
        controller->f06++;
        player->f00 |= 2;
        func_8001F158();
        actor = PS1_P(u8, D_8011CB3C[0]);
        actor[9] = 1; /* PS1-layout */
        *(s16 *)(actor + 0xA) = 0; /* PS1-layout */
        actor = PS1_P(u8, D_8011CB34[0]);
        actor[9] = 2; /* PS1-layout */
        *(s16 *)(actor + 0xA) = 0; /* PS1-layout */
        actor[0xC] = PS1_P(u8, D_8011CB3C[0])[1]; /* PS1-layout */
        break;
    case 4:
        if (Sce_flag_test(0x606) == 0) {
            break;
        }
        func_8001DCD0(0x606);
        controller->f06++;
        func_80053A08(0, 0x2F);
        actor = PS1_P(u8, D_8011CB3C[0]);
        actor[9] = 3; /* PS1-layout */
        *(s16 *)(actor + 0xA) = 0; /* PS1-layout */
        actor = PS1_P(u8, D_8011CB34[0]);
        actor[9] = 0; /* PS1-layout */
        *(s16 *)(actor + 0xA) = 0; /* PS1-layout */
        break;
    case 5:
        if (D_80098A58 & 0x08000000) {
            break;
        }
        controller->f06++;
        func_80053A08(0, 0x31);
        actor = PS1_P(u8, D_8011CB3C[0]);
        actor[9] = 0; /* PS1-layout */
        *(s16 *)(actor + 0xA) = 0; /* PS1-layout */
        actor = PS1_P(u8, D_8011CB40[0]);
        actor[9] = 2; /* PS1-layout */
        *(s16 *)(actor + 0xA) = 0; /* PS1-layout */
        break;
    case 6:
        if (D_80098A58 & 0x08000000) {
            break;
        }
        controller->f06++;
        func_80053A08(0, 0x33);
        actor = PS1_P(u8, D_8011CB3C[0]);
        actor[9] = 3; /* PS1-layout */
        *(s16 *)(actor + 0xA) = 0; /* PS1-layout */
        actor = PS1_P(u8, D_8011CB40[0]);
        actor[9] = 0; /* PS1-layout */
        *(s16 *)(actor + 0xA) = 0; /* PS1-layout */
        break;
    case 7:
        if (D_80098A58 & 0x08000000) {
            break;
        }
        controller->f06++;
        actor = PS1_P(u8, D_8011CB3C[0]);
        actor[9] = 2; /* PS1-layout */
        *(s16 *)(actor + 0xA) = 0; /* PS1-layout */
        actor[0xC] = PS1_P(u8, D_8011CB40[0])[1]; /* PS1-layout */
        actor[0xD] = PS1_P(u8, D_8011CB44[0])[1]; /* PS1-layout */
        controller->f0C = 200;
        break;
    case 8:
        if (--controller->f0C == 0x8C) {
            actor = PS1_P(u8, D_8011CB34[0]);
            actor[9] = 1; /* PS1-layout */
            *(s16 *)(actor + 0xA) = 0; /* PS1-layout */
            actor[0xC] = PS1_P(u8, D_8011CB44[0])[1]; /* PS1-layout */
        }
        if (controller->f0C == 0x50) {
            controller->f06++;
            actor = PS1_P(u8, D_8011CB40[0]);
            actor[9] = 1; /* PS1-layout */
            *(s16 *)(actor + 0xA) = 0; /* PS1-layout */
            actor[0xC] = PS1_P(u8, D_8011CB44[0])[1]; /* PS1-layout */
        }
        break;
    case 9:
        if (--controller->f0C >= 0) {
            break;
        }
        func_8001F158();
        controller->f06++;
        player->savedFix.x = 0xF5D70000;
        player->savedFix.y = 0xFFFF0000;
        player->savedFix.z = 0x04540000;
        func_80030150(((PlSavedMotionArr *)player)->savedFix.values, ((PlSavedMotionArr *)player)->savedPos.values);
        player->rot.y = 0x6CC;
        func_80103CC4(3);
        func_80103CC4(4);
        func_80103CC4(1);
        controller->f0C = 0xB4;
        func_8001A008(0x10F, 0, 0);
        *(s16 *)(PS1_P(u8, D_8011CB44[0]) + 0x56) = 0x800; /* PS1-layout */
        PS1_P(u8, D_8011CB44[0])[0xF] |= 0x40;
        PS1_P(u8, D_8011CB44[0])[9] = 1;
        PS1_P(u8, D_8011CB44[0])[0xA] = 0;
        PS1_P(u8, D_8011CB44[0])[0xB] = 0;
        break;
    case 10:
        if (--controller->f0C >= 0) {
            break;
        }
        player->savedRot.y = 0x800;
        controller->f06++;
        break;
    case 11:
        func_80042314((u8 *)player);
        D_800A395C = 1;
        func_80039820();
        func_80103CC4(5);
        controller->f00 = 0;
        func_8001DA8C(0);
        break;
    case 12:
        Camera_start_player();
        func_80042314((u8 *)player);
        controller->f00 = 0;
        func_8001DA8C(0);
        player->fBD &= 0xBF;
        player->f00 |= 2;
        break;
    }
    if ((u32)(controller->f06 - 3) < 8 && PS1_P(u8, controller->cb)[0] != 0xFF) { /* c->cb is read twice, as the original does: cached in a local, the code differs in 13 lines (1920 -> 1912 B) */
        PS1_FN(StgHdlFn, PS1_P(u32, controller->cb)[1])((StgHdlRec *)controller);
    }
    if (controller->f06 < 0xB && func_8001DE84() != 0) {
        func_80103CC4(3);
        func_80103CC4(4);
        func_80103CC4(1);
        func_80103CC4(5);
        Moji_work_stop_all();
        func_80063BA8();
        Cd_enqueue_2(0, 1, 0);
        func_8001B314();
        func_8001A008(0x108, 0, 0);
        if (controller->f06 < 2) {
            controller->f06 = 0xC;
        } else {
            controller->f06 = 0xB;
        }
        player->kind = 3;
        player->f09 = 1;
        player->savedFix.x = 0xF5D70000;
        player->savedFix.y = 0xFFFF0000;
        player->fBD |= 0x10;
        player->savedFix.z = 0x04540000;
        func_80030150(((PlSavedMotionArr *)player)->savedFix.values, ((PlSavedMotionArr *)player)->savedPos.values);
        player->savedRot.x = 0;
        player->savedRot.y = 0x800;
        player->savedRot.z = 0;
        player->f448 = 0;
    }
}

s32 func_8001A050(s32, StgPos *);
extern u8 D_8011642C[], D_8011644C[], D_801164E4[];
extern u32 D_8011CA80;
extern s16 D_8011CA84;
extern u32 D_8011CB38[];

/* Per frame: a switch on f06 (cases 0 to 17) that steps a scripted sequence. It starts a camera
 * move (Camera_move_start), sets the player record's saved position and rotation, issues sound
 * and message calls (func_8001A008, func_8001DA8C, func_80053A08), counts f0C down, and waits on
 * Sce_flag_test(0x607) or on D_80098A58 mask 0x08000000. After the switch, when f06 - 3 is below
 * 0xD as an unsigned value and the byte at c->cb is not 0xFF, calls the handler stored in the
 * word at +4 of that record with c. Then, when f06 is below 0x10 and func_8001DE84() is nonzero,
 * stops sounds and Moji, sets f06 to 0x11 (when f06 < 2) or 0x10, and resets the player's saved
 * position and rotation. */
/* Play the Citizen's Card scene after the officer interaction.
 * Coordinate the camera, timed cues and dialogue, then set flags 6 and 0xB. */
void Stg_step_citizens_card_scene(StgRec *record) {
    TitleCtl *controller = (TitleCtl *)record;
    PL_WORK *player = (PL_WORK *)D_800B51B0;
    s32 camera_target[4]; /* Camera_move_start copies four words */
    SVECTOR actor_pos;
    u8 *first_actor; /* the first actor D_8011CB30 (states 0 and 15); a separate local from actor, a shared one takes other registers (25 lines differ) */
    u8 *actor;
    s16 *sound_cue;
    s32 turn_delta;

    switch (controller->f06) {
    case 0:
        first_actor = PS1_P(u8, D_8011CB30[0]);
        actor_pos = *(SVECTOR *)(first_actor + 0x14); /* PS1-layout */
        camera_target[0] = *(s16 *)(first_actor + 0x14); /* PS1-layout */
        camera_target[1] = *(s16 *)(first_actor + 0x16) - 0x80; /* PS1-layout */
        camera_target[2] = *(s16 *)(first_actor + 0x18); /* PS1-layout */
        PS1_RESIDUE(camera_target[3]); /* the fourth word is stack residue on the PS1; Camera_move_start copies it, so it is zero on the host */
        Camera_move_start(camera_target, 0x140, func_80031198(&actor_pos, (SVECTOR *)&player->pos), D_800A396C - 0x30);
        player->fBD |= 0x40;
        player->f00 &= 0xFD;
        controller->f06++;
        break;
    case 1:
        if (func_8003A13C() != 0) {
            break;
        }
        controller->f06++;
        func_80053A08(0, 0x5F);
        break;
    case 2:
        if (D_80098A58 & 0x08000000) {
            break;
        }
        if (func_80042238((u8 *)player) == 0) {
            break;
        }
        Camera_start_player();
        func_8001F1DC();
        func_8001E6C0(0, 0, 0);
        D_800BC7F0 = PS1_A(D_8011644C);
        controller->cb = PS1_A(D_8011642C);
        player->kind = 3;
        player->f09 = 1;
        player->savedFix.x = 0x18BD0000;
        player->savedFix.y = 0xFFFF0000;
        player->savedFix.z = 0x50290000;
        player->f00 |= 2;
        player->fBD |= 0x10;
        func_80030150(((PlSavedMotionArr *)player)->savedFix.values, ((PlSavedMotionArr *)player)->savedPos.values);
        player->savedRot.y = 0xDE8;
        player->savedRot.x = 0;
        player->savedRot.z = 0;
        player->f448 = 0x30;
        func_80103BA0();
        func_80103AB0(0xD);
        controller->f06++;
        break;
    case 3:
        actor = PS1_P(u8, D_8011CB34[0]);
        actor[9] = 2; /* PS1-layout */
        *(s16 *)(actor + 0xA) = 0; /* PS1-layout */
        func_8001A008(0x150, 0, 0);
        controller->f0C = 0x5A;
        controller->f06++;
        /* fall through */
    case 4:
        if (--controller->f0C >= 0) {
            break;
        }
        func_8001A008(0x150, 0, 0);
        controller->f0C = 0x28;
        controller->f06++;
        break;
    case 5:
        if (--controller->f0C >= 0) {
            break;
        }
        actor = PS1_P(u8, D_8011CB38[0]);
        actor[9] = 2; /* PS1-layout */
        *(s16 *)(actor + 0xA) = 0; /* PS1-layout */
        func_8001DA8C(0x609);
        controller->f0C = 0x14;
        controller->f06++;
        break;
    case 6:
        if (--controller->f0C >= 0) {
            break;
        }
        func_80053A08(0, 0x35);
        controller->f06++;
        break;
    case 7:
        if (D_80098A58 & 0x08000000) {
            break;
        }
        player->savedFix.x = 0x18220000;
        player->savedFix.y = 0xFFFF0000;
        player->savedFix.z = 0x4F7C0000;
        player->f00 &= 0xFD;
        func_80030150(((PlSavedMotionArr *)player)->savedFix.values, ((PlSavedMotionArr *)player)->savedPos.values);
        player->savedRot.y = 0x9B2;
        func_8001F158();
        func_8001A008(0x150, 0, 0);
        func_8001A008(0x150, 0, 0);
        func_80103BA0();
        func_80103AB0(0xE);
        controller->f06++;
        break;
    case 8:
        actor = PS1_P(u8, D_8011CB34[0]);
        actor[9] = 2; /* PS1-layout */
        *(s16 *)(actor + 0xA) = 0; /* PS1-layout */
        actor = PS1_P(u8, D_8011CB38[0]);
        actor[9] = 2; /* PS1-layout */
        *(s16 *)(actor + 0xA) = 0; /* PS1-layout */
        actor = PS1_P(u8, D_8011CB3C[0]);
        actor[9] = 2; /* PS1-layout */
        *(s16 *)(actor + 0xA) = 0; /* PS1-layout */
        controller->f0C = 0x14;
        controller->f06++;
        break;
    case 9:
        if (--controller->f0C >= 0) {
            break;
        }
        func_8001DA8C(0x609);
        controller->f0C = 0x168;
        controller->f06++;
        D_8011CA80 = PS1_A(D_801164E4);
        break;
    case 10:
        if (controller->f0C != 0) {
            controller->f0C--;
            if (controller->f0C != 0) {
                sound_cue = PS1_P(s16, D_8011CA80);
                if (controller->f0C == sound_cue[0]) { /* PS1-layout: {s16 frame; s16 id} */
                    func_8001A050(sound_cue[1], &player->pos);
                    D_8011CA80 += 4;
                }
            }
        }
        if (controller->f0C == 0x96) {
            func_80053A08(0, 0x36);
            func_8001DA8C(0x609);
            func_8001A008(0x15, 0, 0);
        }
        if (controller->f0C < 0x5B && !(D_80098A58 & 0x08000000)) {
            controller->f06++;
            func_8001DA8C(0x609);
        }
        break;
    case 11:
        if (Sce_flag_test(0x607) == 0) {
            break;
        }
        func_8001DCD0(0x607);
        func_80053A08(0, 0x37);
        controller->f06++;
        break;
    case 12:
        if (D_80098A58 & 0x08000000) {
            break;
        }
        func_8001F158();
        func_80103BA0();
        func_80103AB0(0xF);
        controller->f0C = 0x1E;
        controller->f06++;
        player->f00 |= 2;
        break;
    case 13:
        if (--controller->f0C >= 0) {
            break;
        }
        func_8001DA8C(0x609);
        controller->f0C = 0x14;
        controller->f06++;
        break;
    case 14:
        if (--controller->f0C >= 0) {
            break;
        }
        player->f448 = 1;
        controller->f0C = 0xC;
        controller->f06++;
        break;
    case 15:
        first_actor = PS1_P(u8, D_8011CB30[0]);
        turn_delta = func_80031BEC((SVECTOR *)&player->savedPos, (SVECTOR *)(first_actor + 0x14), player->savedRot.y, 0x50); /* PS1-layout */
        D_8011CA84 = turn_delta;
        player->savedRot.y = (player->savedRot.y + turn_delta) & 0xFFF;
        func_8002FF34(player, 0x200, 0, 0);
        if (--controller->f0C >= 0) {
            break;
        }
        func_80053A08(0, 0x39);
        player->f448 = 0x32;
        player->savedRot.y = 0x800;
        controller->f06++;
        break;
    case 16:
        if (Sce_flag_test(0x607) == 0) {
            break;
        }
        func_8001DCD0(0x607);
        func_80042314((u8 *)player);
        controller->f00 = 0;
        D_800A395C = 1;
        func_80039820();
        func_80103BA0();
        func_8001DA8C(6);
        func_8001DA8C(0xB);
        func_80103AB0(0x10);
        break;
    case 17:
        if (Sce_flag_test(0x607) == 0) {
            break;
        }
        func_8001DCD0(0x607);
        Camera_start_player();
        func_80042314((u8 *)player);
        controller->f00 = 0;
        func_80103BA0();
        func_8001DA8C(6);
        func_8001DA8C(0xB);
        func_80103AB0(0x10);
        break;
    }
    if ((u32)(controller->f06 - 3) < 0xD && PS1_P(u8, controller->cb)[0] != 0xFF) { /* c->cb is read twice, as the original does: cached in a local, the code differs in 64 lines (1980 -> 1968 B) */
        PS1_FN(StgHdlFn, PS1_P(u32, controller->cb)[1])((StgHdlRec *)controller);
    }
    if (controller->f06 < 0x10 && func_8001DE84() != 0) {
        func_8001DA8C(0x607);
        Moji_work_stop_all();
        func_80063BA8();
        Cd_enqueue_2(0, 1, 0);
        func_8001B314();
        func_8001A008(0x108, 0, 0);
        if (controller->f06 < 2) {
            controller->f06 = 0x11;
        } else {
            controller->f06 = 0x10;
        }
        player->kind = 3;
        player->f09 = 1;
        player->savedFix.x = 0x18820000;
        player->savedFix.y = 0xFFFF0000;
        player->fBD |= 0x10;
        player->savedFix.z = 0x510A0000;
        func_80030150(((PlSavedMotionArr *)player)->savedFix.values, ((PlSavedMotionArr *)player)->savedPos.values);
        player->savedRot.x = 0;
        player->savedRot.y = 0x800;
        player->savedRot.z = 0;
    }
}

extern u8 D_801162EC[], D_8011630C[], D_8011639C[];

/* A title controller's state handler (the same record as func_80101D54: f06 is the state, f0C a counter, cb the callback record whose byte 0 is 0xFF
 * when it is finished and whose word at 4 is its per-frame code): a sequence of 8 states (0 to 7, most fall into the next) that sets the player record's
 * draw vector for the stage's variant (Sce_flag_test(0x16)) and turns the player to the first object; the callback runs after it in states 1 to 4, and a
 * finished CD read (func_8001DE84) in states 1 to 6 jumps to state 7 with the draw vector set again. */
/* Start the area 2 officer scene at the current stage variant's position.
 * Turn the player toward the actor and mark the scene complete with flag 0x17. */
void Stg_step_officer_scene(StgRec *record) {
    TitleCtl *controller = (TitleCtl *)record;
    PL_WORK *player = (PL_WORK *)D_800B51B0;
    StgRec *actor = PS1_P(StgRec, D_8011CB30[0]);
    StgRec *first_actor = PS1_P(StgRec, D_8011CB30[0]); /* a second load of the same word: cc1 turns it into a copy of r, which the original keeps for state 3 */
    s32 turn_delta;

    switch (controller->f06) {
    case 0:
        if (func_80042238((u8 *)player) == 0) {
            break;
        }
        func_80103AB0(0xB);
        func_8001F1DC();
        func_8001E6C0(0, 0, 0);
        if (Sce_flag_test(0x16) != 0) {
            D_800BC7F0 = PS1_A(D_8011639C);
        } else {
            D_800BC7F0 = PS1_A(D_8011630C);
        }
        controller->cb = PS1_A(D_801162EC);
        controller->f06++;
        func_80053A08(0, 0x5E);
    case 1:
        player->kind = 3;
        player->f09 = 1;
        player->fBD |= 0x10;
        if (Sce_flag_test(0x16) != 0) {
            player->savedFix.x = 0x1CDC0000;
            player->savedFix.y = 0xFFFF0000;
            player->savedFix.z = 0x50400000;
            func_80030150(((PlSavedMotionArr *)player)->savedFix.values, ((PlSavedMotionArr *)player)->savedPos.values); /* PS1-layout */
            player->savedRot.y = 0x59C;
            /* the stores below are repeated in each arm: with a shared tail the constants get another register */
            player->savedRot.x = 0;
            player->savedRot.z = 0;
            controller->f0C = 0xA;
        } else {
            player->savedFix.x = 0x170B0000;
            player->savedFix.y = 0xFFFF0000;
            player->savedFix.z = 0x5E9F0000;
            func_80030150(((PlSavedMotionArr *)player)->savedFix.values, ((PlSavedMotionArr *)player)->savedPos.values); /* PS1-layout */
            player->savedRot.y = 0x1D1;
            player->savedRot.x = 0;
            player->savedRot.z = 0;
            controller->f0C = 0xC;
        }
        player->f448 = 0x30;
        controller->f06++;
        break;
    case 2:
        if (D_800C1B11 != 2) {
            break;
        }
        controller->f06++;
        player->f448 = 1;
    case 3:
        func_8002FF34(player, 0x200, 0, 0);
        if (controller->f0C == 5) {
            func_8001F158();
            first_actor->f09 = 3;
            STG_SET_BYTE_PAIR(first_actor->state, first_actor->f0B, 0, 0);
        }
        controller->f0C--;
        if (controller->f0C == 0) {
            player->f448 = 0x30;
            controller->f06++;
        }
        break;
    case 4:
        if (PS1_P(u8, controller->cb)[0] == 0xFF) {
            func_80053A08(0, 0x47);
            func_80103BA0();
            func_80103AB0(0xC);
            actor = PS1_P(StgRec, D_8011CB30[0]);
            if (Sce_flag_test(0x16) != 0) {
                actor->f56 = 0xBB8;
            } else {
                actor->f56 = 0x767;
            }
            actor = PS1_P(StgRec, D_8011CB30[1]);
            if (Sce_flag_test(0x16) != 0) {
                actor->f56 = 0x800;
            } else {
                actor->f56 = 0x727;
            }
            D_800A395C = 1;
            controller->f0C = 0x1E;
            controller->f06++;
        }
        break;
    case 5:
        controller->f0C--;
        if (controller->f0C == 0) {
            player->f448 = 0xD;
            controller->f06++;
        }
        break;
    case 6:
        turn_delta = func_80031BEC((SVECTOR *)&player->savedPos, (SVECTOR *)((u8 *)actor + 0x14), player->savedRot.y, 0x20); /* PS1-layout */
        player->savedRot.y = (player->savedRot.y + turn_delta) & 0xFFF;
        if (((u32)turn_delta << 16) == 0) {
            player->f448 = 0x31;
            controller->f0C = 0x1E;
            controller->f06++;
        }
        break;
    case 7:
        if ((controller->f0C == 0 || --controller->f0C == 0) && !(D_80098A58 & 0x08000000)) {
            func_80042314((u8 *)player);
            controller->f00 = 0;
            func_8001DA8C(0x17);
        }
        break;
    }
    if (controller->f06 != 0) {
        if (controller->f06 < 5 && PS1_P(u8, controller->cb)[0] != 0xFF) {
            PS1_FN(TitleFn, PS1_P(u32, controller->cb)[1])(controller);
        }
        if (controller->f06 != 0 && controller->f06 < 7 && func_8001DE84() != 0) {
            if (controller->f06 < 5) {
                D_800A395C = 1;
            }
            Moji_work_stop_all();
            func_80063BA8();
            Cd_enqueue_2(0, 1, 0);
            func_8001B314();
            func_8001A008(0x108, 0, 0);
            controller->f06 = 7;
            controller->f0C = 0;
            player->kind = 3;
            player->f09 = 1;
            player->fBD |= 0x10;
            if (Sce_flag_test(0x16) != 0) {
                player->savedFix.x = 0x1BDA0000;
                player->savedFix.y = 0xFFFF0000;
                player->savedFix.z = 0x50FD0000;
                func_80030150(((PlSavedMotionArr *)player)->savedFix.values, ((PlSavedMotionArr *)player)->savedPos.values); /* PS1-layout */
                player->savedRot.y = 0x315;
            } else {
                player->savedFix.x = 0x16100000;
                player->savedFix.y = 0xFFFF0000;
                player->savedFix.z = 0x5D7D0000;
                func_80030150(((PlSavedMotionArr *)player)->savedFix.values, ((PlSavedMotionArr *)player)->savedPos.values); /* PS1-layout */
                player->savedRot.y = 0xFCF;
            }
            player->savedRot.x = 0;
            player->savedRot.z = 0;
            func_80103BA0();
            func_80103AB0(0xC);
            actor = PS1_P(StgRec, D_8011CB30[0]);
            if (Sce_flag_test(0x16) != 0) {
                actor->f56 = 0xBB8;
            } else {
                actor->f56 = 0x767;
            }
            actor = PS1_P(StgRec, D_8011CB30[1]);
            if (Sce_flag_test(0x16) != 0) {
                actor->f56 = 0x800;
            } else {
                actor->f56 = 0x727;
            }
        }
    }
}

/* Calls func_8001EC0C() then func_8001F070(); the argument is not used. */
void func_80103A88(StgHdlRec *scene) {
    func_8001EC0C();
    func_8001F070();
}

extern StgEnt8 D_80116578[];
extern u32 D_8011536C;

/* D_8011536C = 0. With e = D_80116578[(s8)arg0]: for i in 0..e->f0 - 1, p = the byte record at e->f4 + i * 20 (PS1 address), idx = *p; func_8001EAE8(p);
 * D_8011CB30[idx] = D_800C4C6C[idx]; mask 0x20 of byte 6 of that record is cleared; D_8011536C |= 0x80000000 >> idx. */
void func_80103AB0(s32 entry_index) {
    StgEnt8 *e = &D_80116578[(s8)entry_index];
    s16 i; /* asm: `sll v0,s1,16; sra v0,v0,16` narrows the counter (s1/v0) that an addiu steps */
    s32 idx;
    u32 rec;
    D_8011536C = 0;
    i = 0;
    if (e->f0 != 0) {
        do {
            u8 *p = PS1_P(u8, i * 20 + e->f4);
            idx = *p;
            func_8001EAE8(p);
            i++;
            rec = D_8011CB30[idx] = D_800C4C6C[idx];
            PS1_P(u8, rec)[6] &= 0xDF;
            D_8011536C |= (1u << 31) >> idx;
        } while ((u32)i < e->f0);
    }
}

s32 func_8002FE74(u32 arg0);

/* Runs the handlers of the objects queued in the bit set D_8011536C (bit 31 - n for the record D_8011CB30[n]) and clears each bit: the class of the record
 * (func_8002FE74 of the byte +1) 0x20 picks the handler from the scratchpad table at +0x58 by the bytes +2 and +4, 0x60 from the one at +0x60 by the byte +2;
 * either sets the byte +8 to 2 and calls the handler with the record. Any other class only clears the bit. */
void func_80103BA0(void) {
    s32 i = 0;

    if (D_8011536C != 0) {
        do {
            if (D_8011536C & ((1u << 31) >> i)) {
                /* PS1-layout: a stage object record, bytes +1 (class), +2 (kind), +4 (sub), +8 (state) */
                u8 *p = PS1_P(u8, D_8011CB30[i]);

                switch (func_8002FE74(p[1])) {
                case 0x20:
                    p[8] = 2;
                    PS1_FN(ObjCall, PS1_P(u32, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)))[p[2]])[p[4]])((ObjHdr *)p);
                    break;
                case 0x60:
                    p[8] = 2;
                    PS1_FN(ObjCall, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)))[p[2]])((ObjHdr *)p);
                    break;
                }
                D_8011536C &= ~((1u << 31) >> i);
            }
            i++;
        } while (D_8011536C != 0);
    }
}

/* Runs the handler of the one object record D_8011CB30[n] if its bit (31 - n) is set in D_8011536C, the way func_80103BA0 does for every set bit,
 * and clears the bit. */
/* Required for matching: the narrow s8 parameter (changing n to s32 changes 13 listing lines and shrinks the function from 256 to 248 bytes). */
void func_80103CC4(s8 n) {
    if (D_8011536C & ((1u << 31) >> n)) {
        u8 *p = PS1_P(u8, D_8011CB30[n]);

        /* PS1-layout: a stage object record, bytes +1 (class), +2 (kind), +4 (sub), +8 (state) */
        switch (func_8002FE74(p[1])) {
        case 0x20:
            p[8] = 2; /* PS1-layout */
            PS1_FN(ObjCall, PS1_P(u32, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)))[p[2]])[p[4]])((ObjHdr *)p); /* PS1-layout */
            break;
        case 0x60:
            p[8] = 2; /* PS1-layout */
            PS1_FN(ObjCall, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)))[p[2]])((ObjHdr *)p); /* PS1-layout */
            break;
        }
        D_8011536C &= ~((1u << 31) >> n);
    }
}

extern s16 D_800C0F9A;
extern u16 D_800C0F96[];
extern s8 D_8011CA88;

/* Title state: once the player record is free (func_80042238), spawn the sprite object (kind 1, type 0x24, sub 4) at (0x1884, -1, 0x5CDF) and
 * keep it in the controller's obj field, clear the halfwords D_800C0F9A and D_800C0F96[0] and the byte D_8011CA88, set bit 0x20 and clear bit 0x40 of the
 * player's flag byte fBD, reset the sub-state counters and go to the next state. */
void func_80103DC4(StgRec *h) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    StgRec *r;

    if (func_80042238((u8 *)pl) != 0) {
        r = (StgRec *)func_80031418();
        if (r != NULL) {
            r->f00 = 1;
            r->f02 = 0x24;
            r->f04 = 4;
            r->pos.x = 0x1884;
            r->pos.y = -1;
            r->pos.z = 0x5CDF;
            r->f03 = 0;
            r->f56 = 0;
            r->f0E = 0;
            r->f1C = (s32)((u32)r->pos.x << 16);
            r->f20 = (s32)((u32)r->pos.y << 16);
            r->f24 = (s32)((u32)r->pos.z << 16);
            ((TitleCtl *)h)->obj = PS1_A(r);
        }
        D_800C0F9A = 0;
        D_800C0F96[0] = 0;
        D_8011CA88 = 0;
        pl->fBD = (pl->fBD | 0x20) & 0xBF;
        ((TitleCtl *)h)->sub = 0;
        ((TitleCtl *)h)->f06 = 0;
        *((u8 *)h + 7) = 0; /* PS1-layout */
        ((TitleCtl *)h)->state++;
    }
}

extern u8 D_800BC730[]; /* an object record (PS1-layout) */
void func_80053AA4(s32);

/* Title-flow step: c = the control record (sub, state, obj), pl = the player record, obj = D_800BC730. Sub 0: func_80053A08(0, 0x6D), sub++. Sub 1, once D_80098A58 has no
 * 0x08000000: the c->obj record gets f44 = 0x320, f0D = 1, f0E = 2; D_800C0F96[0] = pl->f12A when pl rot.y is below 0x800, else pl->f128; sub++. Sub 2: obj f44 = 0 when its
 * pos.z is below 0x4588; D_800C0F96[0] is cleared when D_800C0F96[0] & pl->f128 is non-zero and rot.y <= 0x800, or when that AND is zero and rot.y >= 0x800; when D_800C0F96[0] is then 0 and obj f44 is 0: obj f0D = 1,
 * f0E = 0, sub++. Sub 3: pl saved pos (0x1884, -1, 0x407E), saved fix = pos << 16, saved rot.y 0x800, rot.x and rot.z 0, kind = 3, f09 = 1, f448 = 0x30, fBD |= 0x10; obj f0D = 1,
 * f0E = 8, pos.z = 0x413C, f24 = 0x413C0000; func_8001E6C0(0, 0, 0); six constant words at +0x10, +0x14, +0x18, +0x40, +0x44, +0x48 of D_800BC730's record; func_80053A08(0, 0x68),
 * sub++ and falls into sub 4. Sub 4, once D_80098A58 has no 0x08000000: sub = 0, state++. After the switch, when func_8001DE84() is non-zero and state is 1: func_80053AA4(0),
 * D_8011CA88 = 1, sub = 0, state++. */
void func_80103EBC(StgRec *rec) {
    TitleCtl *c = (TitleCtl *)rec;
    u8 *obj = D_800BC730; /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    StgRec *r;

    switch (c->sub) {
    case 0:
        func_80053A08(0, 0x6D);
        c->sub++;
        break;
    case 1:
        if (!(D_80098A58 & 0x08000000)) {
            PS1_P(StgRec, c->obj)->f44 = 0x320;
            PS1_P(StgRec, c->obj)->f0D = 1;
            PS1_P(StgRec, c->obj)->f0E = 2;
            if (pl->rot.y < 0x800) {
                D_800C0F96[0] = pl->f12A;
            } else {
                D_800C0F96[0] = pl->f128;
            }
            c->sub++;
        }
        break;
    case 2:
        r = PS1_P(StgRec, c->obj);
        if (r->pos.z < 0x4588) {
            r->f44 = 0;
        }
        if (D_800C0F96[0] & pl->f128) {
            if (pl->rot.y < 0x801) {
                D_800C0F96[0] = 0;
            }
        } else if (pl->rot.y >= 0x800) {
            D_800C0F96[0] = 0;
        }
        if (D_800C0F96[0] == 0) {
            r = PS1_P(StgRec, c->obj);
            if (r->f44 == 0) {
                r->f0D = 1;
                PS1_P(StgRec, c->obj)->f0E = 0;
                c->sub++;
            }
        }
        break;
    case 3:
        pl->kind = 3;
        pl->savedPos.x = 0x1884;
        pl->savedPos.y = -1;
        pl->savedPos.z = 0x407E;
        pl->savedRot.y = 0x800;
        pl->f448 = 0x30;
        pl->f09 = 1;
        pl->savedRot.x = 0;
        pl->savedRot.z = 0;
        pl->fBD |= 0x10;
        pl->savedFix.x = (u32)(s32)pl->savedPos.x << 16;
        pl->savedFix.y = (u32)(s32)pl->savedPos.y << 16;
        pl->savedFix.z = (u32)(s32)pl->savedPos.z << 16;
        PS1_P(StgRec, c->obj)->f0D = 1;
        PS1_P(StgRec, c->obj)->f0E = 8;
        PS1_P(StgRec, c->obj)->pos.z = 0x413C;
        PS1_P(StgRec, c->obj)->f24 = 0x413C0000;
        func_8001E6C0(0, 0, 0);
        *(u32 *)(obj + 0x10) = 0x19A10000; /* PS1-layout */
        *(u32 *)(obj + 0x14) = 0xFF740000; /* PS1-layout */
        *(u32 *)(obj + 0x18) = 0x41B20000; /* PS1-layout */
        *(u32 *)(obj + 0x40) = 0x0A8E0000; /* PS1-layout */
        *(u32 *)(obj + 0x44) = 0x00400000; /* PS1-layout */
        *(u32 *)(obj + 0x48) = 0; /* PS1-layout */
        func_80053A08(0, 0x68);
        c->sub++;
    case 4:
        if (!(D_80098A58 & 0x08000000)) {
            c->sub = 0;
            c->state++;
        }
        break;
    }
    if (func_8001DE84() != 0 && c->state == 1) {
        func_80053AA4(0);
        D_8011CA88 = 1;
        c->sub = 0;
        c->state++;
    }
}

void func_80039820(void);

/* Title-flow step: sub 0 (once D_8011CA88 is set) stores the saved player position/fix/rotation, sets bit 4 of fBD and moves the
 * sprite object to z 0x413C, then puts the object into mode 0x69 (f0D, f08 and f04 cleared) and clears the two halfwords
 * D_800C0F9A and D_800C0F96[0]; sub 1 resets the player, queues the scene (D_800A395C) and clears the controller's byte 0. */
void func_801041C8(StgRec *rec) {
    TitleCtl *c = (TitleCtl *)rec;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (c->sub) {
    case 0:
        if (*(u8 *)&D_8011CA88 != 0) { /* the original reads the flag unsigned (lbu); the file declares it s8 for func_80103DC4 */
            pl->savedPos.x = 0x1884;
            pl->savedPos.y = -1;
            pl->savedPos.z = 0x407E;
            pl->savedFix.x = 0x18840000;
            pl->savedFix.y = 0xFFFF0000;
            pl->savedFix.z = 0x407E0000;
            pl->savedRot.x = 0;
            pl->savedRot.y = 0x800;
            pl->savedRot.z = 0;
            pl->fBD |= 0x10;
            /* c->obj is reread at every store (the original reloads 0x24(s0) each time): caching it in a local changes 31 lines
             * and shrinks the function from 352 to 316 bytes (formlint) */
            PS1_P(StgRec, c->obj)->pos.z = 0x413C;
            PS1_P(StgRec, c->obj)->f24 = 0x413C0000;
        }
        PS1_P(StgRec, c->obj)->f0C = 0x69;
        PS1_P(StgRec, c->obj)->f0D = 0;
        PS1_P(StgRec, c->obj)->f08 = 0;
        PS1_P(StgRec, c->obj)->f04 = 0;
        D_800C0F9A = 0;
        D_800C0F96[0] = 0;
        c->sub++;
        break;
    case 1:
        func_80042314((u8 *)pl);
        D_800A395C = 1;
        func_80039820();
        c->f00 = 0;
        break;
    }
}

extern u32 D_801166A8[];

/* Runs the handler of a stage record: calls the function that the table D_801166A8 holds at the record's byte f04 (offset 0x04), with the record as its argument. */
void func_80104328(StgRec *obj) {
    PS1_FN(StgFn, D_801166A8[obj->f04])(obj);
}

/* One 0x3C0-byte slot of the 16-slot object pool at D_8009F108 (PS1-layout): the signed byte at 0 (zero when the slot is free), the
 * kind byte at 2 and the byte at 4; the rest is not understood yet. */
typedef struct {
    s8 f0;
    u8 f1;
    u8 f2;
    u8 f3;
    u8 f4;
    u8 pad5[0x3BB];
} StgPoolSlot0;
PS1_LAYOUT(StgPoolSlot0, 0x3C0);

extern StgPoolSlot0 D_8009F108[];
extern s32 D_800BC740, D_800BC744, D_800BC748, D_800BC770, D_800BC774, D_800BC778;
extern s8 D_8011CA90;

/* Title state: once the player record is free (func_80042238), find the first pool slot in use of kind 9 with byte 4 == 2 (or the
 * slot past the pool) and keep it as the controller's obj; set bit 4 of the player's fBD, clear the scene flag D_8011CA90, save
 * the player's position (as halfwords and 16.16) and its y rotation (x and z zero), reset the sub-state counters and go to the
 * next state. */
void func_80104364(StgRec *rec) {
    TitleCtl *c = (TitleCtl *)rec;
    StgPoolSlot0 *p;
    s32 i;
    u16 x, y, z; /* narrow copies as the original keeps them: widening any one of them to s32 or u32 changes one listing line */

    /* The player's fields are spelled through the record's address each time: a `pl` local is kept in a saved
     * register across the call and the loop by cc1 and the fields become register-relative; the original addresses
     * each field absolutely. */
    if (func_80042238(D_800B51B0) != 0) {
        p = D_8009F108;
        for (i = 0; i < 16; i++, p++) {
            if (p->f0 != 0 && p->f2 == 9 && p->f4 == 2) {
                break;
            }
        }
        c->obj = PS1_A(p);
        ((PL_WORK *)D_800B51B0)->fBD |= 0x10;
        x = ((PL_WORK *)D_800B51B0)->pos.x;
        y = ((PL_WORK *)D_800B51B0)->pos.y;
        z = ((PL_WORK *)D_800B51B0)->pos.z;
        ((PL_WORK *)D_800B51B0)->savedRot.x = 0;
        ((PL_WORK *)D_800B51B0)->savedRot.z = 0;
        D_8011CA90 = 0;
        ((PL_WORK *)D_800B51B0)->savedPos.x = x;
        ((PL_WORK *)D_800B51B0)->savedPos.y = y;
        ((PL_WORK *)D_800B51B0)->savedPos.z = z;
        ((PL_WORK *)D_800B51B0)->savedFix.x = (u32)x << 0x10;
        ((PL_WORK *)D_800B51B0)->savedFix.y = (u32)y << 0x10;
        ((PL_WORK *)D_800B51B0)->savedFix.z = (u32)z << 0x10;
        ((PL_WORK *)D_800B51B0)->savedRot.y = ((PL_WORK *)D_800B51B0)->rot.y;
        c->sub = 0;
        c->f06 = 0;
        *((u8 *)c + 7) = 0; /* PS1-layout: the frame counter at 7 (TitleScn f07), unnamed in TitleCtl */
        c->state++;
    }
}

/* Title-flow step: c = the control record, pl = the player record. Sub 0: func_80053A08(0, 0x70); c->obj f0D = 1, f0E = 8; pl saved pos (-0xB12, -1, -0x5289), saved fix
 * (0xF4EE0000, 0xFFFF0000, 0xAD770000), saved rot.x 0, fBD |= 0x10, saved rot.y = func_80031198(saved pos, obj pos), rot.z 0; func_8001E6C0(0, 0, 0); six constant words at
 * D_800BC740, D_800BC744, D_800BC748, D_800BC770, D_800BC774, D_800BC778; pl->f00 mask 0x02 cleared; sub++. Sub 1, once D_80098A58 has no 0x08000000: pl->f00 |= 2, obj f0D = 1,
 * f0E = 2, f44 = 0x320, D_800A395C = 1, func_80039820(), sub++. Sub 2: when obj f56 is 0x800: fBD |= 0x10, rot.y = func_80031198(pl pos, obj pos), and f56 = 0xC00 once obj pos.z
 * is -0x3B23 or more; else when obj pos.x is 0x12D or more, func_80031824(obj). When the object's f00 byte is 0: sub = 0, state++. After the switch, when func_8001DE84() is
 * non-zero and state is 1: D_8011CA90 = 1, func_80053AA4(0), sub = 0, state++. */
void func_801044A4(StgRec *rec) {
    TitleCtl *c = (TitleCtl *)rec;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    StgRec *r;
    StgRec *r2;

    switch (c->sub) {
    case 0:
        func_80053A08(0, 0x70);
        PS1_P(StgRec, c->obj)->f0D = 1;
        PS1_P(StgRec, c->obj)->f0E = 8;
        pl->savedPos.x = -0xB12;
        pl->savedPos.y = -1;
        pl->savedPos.z = -0x5289;
        pl->savedFix.x = 0xF4EE0000;
        pl->savedFix.y = 0xFFFF0000;
        pl->savedFix.z = 0xAD770000;
        pl->savedRot.x = 0;
        pl->fBD |= 0x10;
        pl->savedRot.y = func_80031198((SVECTOR *)&pl->savedPos, (SVECTOR *)&PS1_P(StgRec, c->obj)->pos);
        pl->savedRot.z = 0;
        func_8001E6C0(0, 0, 0);
        D_800BC740 = 0xF6400000;
        D_800BC744 = 0xFF7C0000;
        D_800BC748 = 0xAEB90000;
        D_800BC770 = 0x08000000;
        D_800BC774 = 0;
        D_800BC778 = 0;
        pl->f00 &= 0xFD;
        c->sub++;
        break;
    case 1:
        if (!(D_80098A58 & 0x08000000)) {
            pl->f00 |= 2;
            PS1_P(StgRec, c->obj)->f0D = 1;
            PS1_P(StgRec, c->obj)->f0E = 2;
            *(s16 *)(PS1_P(u8, c->obj) + 0x44) = 0x320; /* PS1-layout: StgRec f44 as a plain access, so it stays ordered before the global store */
            D_800A395C = 1;
            func_80039820();
            c->sub++;
        }
        break;
    case 2:
        r = PS1_P(StgRec, c->obj);
        if (r->f56 == 0x800) {
            pl->fBD |= 0x10;
            pl->savedRot.y = func_80031198((SVECTOR *)&pl->pos, (SVECTOR *)&PS1_P(StgRec, c->obj)->pos);
            r2 = PS1_P(StgRec, c->obj); /* a second pointer: reusing r keeps the object in a0, the original reloads it into v1 */
            if (r2->pos.z >= -0x3B23) {
                r2->f56 = 0xC00;
            }
        } else if (r->pos.x >= 0x12D) {
            func_80031824((u8 *)r);
        }
        if ((s8)PS1_P(StgRec, c->obj)->f00 == 0) {
            c->sub = 0;
            c->state++;
        }
        break;
    }
    if (func_8001DE84() != 0 && c->state == 1) {
        D_8011CA90 = 1;
        func_80053AA4(0);
        c->sub = 0;
        c->state++;
    }
}

void func_8001D974(void);

/* Title-flow step: sub 0 (once D_8011CA90 is set) stores the saved player position/fix/rotation, flags the player
 * (f00 bit 1, fBD bit 4), starts the object's script and queues the scene (D_800A395C); sub 1 resets the player and
 * clears the controller's byte 0. */
void func_80104778(StgRec *rec) {
    TitleCtl *c = (TitleCtl *)rec;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (c->sub) {
    case 0:
        if (*(u8 *)&D_8011CA90 != 0) { /* the original reads the flag unsigned (lbu); the file declares it s8 for func_801044A4 */
            pl->savedPos.x = -0xB12;
            pl->savedPos.y = -1;
            pl->savedPos.z = -0x5289;
            pl->savedFix.x = 0xF4EE0000;
            pl->savedFix.y = 0xFFFF0000;
            pl->savedFix.z = 0xAD770000;
            pl->savedRot.x = 0;
            pl->savedRot.y = 0x800;
            pl->savedRot.z = 0;
            pl->f00 |= 2;
            pl->fBD |= 0x10;
            func_80031824(PS1_P(u8, c->obj));
            D_800A395C = 1;
            func_80039820();
        }
        c->sub++;
        break;
    case 1:
        func_80042314((u8 *)pl);
        func_8001D974();
        c->f00 = 0;
        break;
    }
}

extern u32 D_801166B4[];

/* Runs the handler of a stage record: calls the function that the table D_801166B4 holds at the record's byte f04 (offset 0x04), with the record as its argument. */
void func_8010489C(StgRec *obj) {
    PS1_FN(StgFn, D_801166B4[obj->f04])(obj);
}

/* No-op handler; leaves the supplied record unchanged. */
void func_801048D8(StgHdlRec *scene) {}

INCLUDE_RODATA("asm/us/ovl/st03/nonmatchings/text", D_80100108);
