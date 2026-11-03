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
extern u8 D_80123908[];
extern u8 D_8012391C[];
void func_8005D7C0(void);

/* Advances the stage intro state, coordinating player setup, effects, CD requests and the next stage.
 * The active state is f04; gates and callees decide when it advances. */
/* FUNCTIONAL: assembly-derived test in src/pc/functest/st06_func_80103438.c. */
#ifdef NON_MATCHING
void func_80103438(StgRec *rec) {
    PL_WORK *player = (PL_WORK *)D_800B51B0;
    switch (rec->f04) {
    case 0:
        func_8010338C(rec);
        rec->f04++;
        break;
    case 1:
        if (func_80042238((u8 *)player)) {
            player->kind = 3;
            player->f09 = 0;
            player->f448 = 0;
            func_8001EAE8(D_80123908);
            func_8001EAE8(PS1_P(u8, PS1_A(D_80123908) + 0x28));
            Cd_enqueue_4_id(0x2000000B);
            rec->f04++;
        }
        break;
    case 2:
        if (func_8001D878()) {
            rec->state |= 1;
            func_8005D7C0();
            *(u32 *)((u8 *)rec + 0xC) /* PS1-layout */ = 0;
            rec->f04++;
        }
        break;
    case 3:
        *(u32 *)((u8 *)rec + 0xC) /* PS1-layout */ += 1;
        if (*(u32 *)((u8 *)rec + 0xC) /* PS1-layout */ == 0x20) {
            rec->f04++;
            player->f00 ^= 2;
            func_8001EAE8(D_8012391C);
        }
        break;
    case 4:
        if (rec->f08 == 0xFF) {
            rec->f04++;
        } else if (func_8001DE84() && rec->state == 1 && !D_80098A72 && !D_80098788) {
            func_80017C30(10);
            rec->f04++;
        } else {
            func_801033F8((StgHdlRec *)rec);
            func_8001EC0C();
            func_8001F070();
        }
        break;
    case 5:
        if (!D_80098A72 && !D_80098788) {
            D_800A395C = 1;
            func_80039820();
            rec->f04++;
            if (!Sce_flag_test(0x629)) func_8001E3F0(0x12);
        }
        break;
    case 6:
        if (!(D_80098A58 & 0x08000000)) {
            Cd_enqueue_2(0, 1, 0);
            player->f09++;
            func_80039820();
            func_8002EE90(0x56, 0x80);
            D_800C356C = -1;
            D_800C356E = 6;
            D_800C356F = 5;
            D_800C356D = 0;
            D_800C3571 = 0xFF;
            D_800C3570 = 2;
            player->f76 = 0;
            player->f00 &= 0xFC;
            rec->f00 = 0;
        }
        break;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_80103438", func_80103438);
#endif

/* Runs the handler of a stage record: calls the function that the table D_801239E8 holds at the record's byte f04 (offset 0x04), with the record as its argument. */
void func_80103710(StgRec *obj) {
    PS1_FN(StgFn, D_801239E8[obj->f04])(obj);
}

void Cd_enqueue_6(s32);
s32 Cd_is_busy(void);
extern u8 D_801239F4[];
extern u8 D_80123A30[];
extern u8 D_80123A80[];
extern u8 D_80123E70[];
extern u8 D_80123E80[];
extern u8 D_80123EF0[6]; /* byte, halfword at +2, halfword at +4 */

/* Four steps on f05 (+0x05); each step forward adds 1 to f05. Step 0: func_8001E6C0(0, 0, 0), state = 0x80, word +0x0C = 0, D_800BC7F0 = D_80123A30,
 * fA4 = D_80123E70, func_8001EAE8(D_801239F4), copies D_80123EF0 (byte, halfwords at +2 and +4) to D_800BBA90, D_800BBAB0 and D_800BBAB2. Step 1:
 * func_80017C30(3), Cd_enqueue_6(0x62). Step 2: when D_80098A72 is 0 and Cd_is_busy() is 0, Cd_enqueue_4_id(0x20000007). Step 3: when func_8001D878()
 * is not 0: func_8001F1DC(), D_800BC7F0 = D_80123A80, fA4 = D_80123E80, f05 = 0, state keeps only mask 0x01, f04 += 1. Then state |= 1 when
 * func_8001DE84() is not 0; ends with func_8001EC0C() and func_8001F070(). */
void func_8010374C(StgRec *r) {
    StgHdlRec *h = (StgHdlRec *)r;
    u8 next; /* u8 as in the original: a u32/s32 local differs in 5 lines */

    switch (r->f05) {
    case 0:
        func_8001E6C0(0, 0, 0);
        r->state = 0x80;
        *(u32 *)((u8 *)r + 0xC) = 0; /* PS1-layout */
        D_800BC7F0 = PS1_A(D_80123A30);
        h->fA4 = PS1_A(D_80123E70);
        func_8001EAE8(D_801239F4);
        D_800BBA90[0] = D_80123EF0[0];
        *(u16 *)D_800BBAB0 = *(u16 *)(D_80123EF0 + 2);
        *(u16 *)D_800BBAB2 = *(u16 *)(D_80123EF0 + 4);
        r->f05 = r->f05 + 1;
        break;
    case 1:
        func_80017C30(3);
        Cd_enqueue_6(0x62);
        r->f05 = r->f05 + 1;
        break;
    case 2:
        if (D_80098A72 == 0 && Cd_is_busy() == 0) {
            Cd_enqueue_4_id(0x20000007);
            r->f05 = r->f05 + 1;
        }
        break;
    case 3:
        if (func_8001D878() != 0) {
            func_8001F1DC();
            D_800BC7F0 = PS1_A(D_80123A80);
            next = r->f04 + 1; /* read before the fA4 store, as the original does; the plain increment after the stores loads f04 later (3 lines differ) */
            h->fA4 = PS1_A(D_80123E80);
            r->f05 = 0;
            r->state = r->state & 1;
            r->f04 = next;
        }
        break;
    }
    if (func_8001DE84() != 0) {
        r->state = r->state | 1;
    }
    func_8001EC0C();
    func_8001F070();
}

/* If f08 (+0x08) is 0xFF: func_80017C30(0x14), f05 = 0 and f04 (+0x04) steps. Otherwise calls the handler at word 1 of the
 * table at fA4 (+0xA4); when func_8001DE84() is non-zero or state (+0x0A) is 1, func_80017C30(8), f05 = 0 and f04 steps.
 * Ends with func_8001EC0C() and func_8001F070(). */
void func_80103904(StgRec *r) {
    u32 var_a0;

    if (r->f08 == 0xFF) {
        var_a0 = 0x14;
    } else {
        PS1_FN(StgHdlFn, PS1_P(u32, ((StgHdlRec *)r)->fA4)[1])((StgHdlRec *)r);
        if (func_8001DE84() == 0 && r->state != 1) {
            goto skip_reset;
        }
        var_a0 = 8;
    }
    func_80017C30(var_a0);
    r->f05 = 0;
    r->f04 = (u8) (r->f04 + 1);
skip_reset:
    func_8001EC0C();
    func_8001F070();
}

/* While D_80098A72 is zero, switches on f05 (+0x05). Step 0: Cd_enqueue_2(0, 1, 0), func_8002EE90(0x7E, 0x80),
 * func_8003697C(), D_800A395C = 1, func_80039820(), func_80103ED0(2), D_800C356C = 2 and f05 += 1. Step 1: ORs 3 into
 * D_800BBA90[0] and sets arg0->f00 = 0. Regardless of D_80098A72, when state (+0x0A) is non-zero calls func_8001EC0C()
 * and func_8001F070(). */
void func_80103998(StgRec *r) {
    u8 temp_v1;

    if (D_80098A72 == 0) {
        temp_v1 = r->f05;
        switch (temp_v1) {
        case 0:
            Cd_enqueue_2(0, 1, 0);
            func_8002EE90(0x7E, 0x80);
            func_8003697C();
            D_800A395C = 1;
            func_80039820();
            func_80103ED0(2);
            D_800C356C = 2;
            r->f05 = r->f05 + 1;
            break;
        case 1:
            D_800BBA90[0] |= 3;
            r->f00 = 0;
            break;
        }
    }
    if (r->state != 0) {
        func_8001EC0C();
        func_8001F070();
    }
}

/* Empty: the body does nothing. */
void func_80103A84(StgHdlRec *h) {}

/* At f10 (+0x10) == 0: D_800BBA90[0] = 0, func_80031824(f24 record), func_8001EAE8(D_80123A08), func_80103ED0(3). At
 * f10 == 1: sets f09 (+0x09) = 1 and state (+0x0A) = 0 on the record at f28 (+0x28). */
void func_80103A8C(StgHdlRec *h) {
    StgRec *temp_v1;

    if (((StgRec *)h)->f10 == 0) {
        D_800BBA90[0] = 0;
        func_80031824(PS1_P(u8, ((StgRec *)h)->f24));
        func_8001EAE8(D_80123A08);
        func_80103ED0(3);
    }
    if (((StgRec *)h)->f10 == 1) {
        temp_v1 = PS1_P(StgRec, ((StgRec *)h)->f28);
        temp_v1->f09 = 1;
        temp_v1->state = 0;
    }
}

/* Timed script on f10 (+0x10), acting on the record at f28 (+0x28): 0x00: f05 = 0 on this record, f09 = 2, state = 0; 0x32:
 * f0D = 0; 0x78: f09 = 3, state = 0, f0D = 0; 0x1C2: f09 = 4, state = 0, f0D = 0. */
void func_80103B0C(StgHdlRec *h) {
    StgRec *temp_v1;

    if (((StgRec *)h)->f10 == 0) {
        ((StgRec *)h)->f05 = 0;
        temp_v1 = PS1_P(StgRec, ((StgRec *)h)->f28);
        temp_v1->f09 = 2;
        temp_v1->state = 0;
    }
    if (((StgRec *)h)->f10 == 0x32) {
        temp_v1 = PS1_P(StgRec, ((StgRec *)h)->f28);
        temp_v1->f0D = 0;
    }
    if (((StgRec *)h)->f10 == 0x78) {
        temp_v1 = PS1_P(StgRec, ((StgRec *)h)->f28);
        temp_v1->f09 = 3;
        temp_v1->state = 0;
        temp_v1->f0D = 0;
    }
    if (((StgRec *)h)->f10 == 0x1C2) {
        temp_v1 = PS1_P(StgRec, ((StgRec *)h)->f28);
        temp_v1->f09 = 4;
        temp_v1->state = 0;
        temp_v1->f0D = 0;
    }
}

/* Timed script on f10 (+0x10), acting on the record at f28 (+0x28): 0x00: f09 = 5, state (+0x0A) = 0; 0x1E: f0D = 0. */
void func_80103B98(StgHdlRec *h) {
    StgRec *temp_v1;

    if (((StgRec *)h)->f10 == 0) {
        temp_v1 = PS1_P(StgRec, ((StgRec *)h)->f28);
        temp_v1->f09 = 5;
        temp_v1->state = 0;
    }
    if (((StgRec *)h)->f10 == 0x1E) {
        temp_v1 = PS1_P(StgRec, ((StgRec *)h)->f28);
        temp_v1->f0D = 0;
    }
}

/* Empty: the body does nothing. */
void func_80103BDC(StgHdlRec *h) {}

/* Timed script on f10 (+0x10), acting on the record at f28 (+0x28): 0x00: f09 = 6, state = 0, f0D = 0; 0x1E: f09 = 7,
 * state = 0, f0D = 0. */
void func_80103BE4(StgHdlRec *h) {
    StgRec *temp_v1;

    if (((StgRec *)h)->f10 == 0) {
        temp_v1 = PS1_P(StgRec, ((StgRec *)h)->f28);
        temp_v1->f09 = 6;
        temp_v1->state = 0;
        temp_v1->f0D = 0;
    }
    if (((StgRec *)h)->f10 == 0x1E) {
        temp_v1 = PS1_P(StgRec, ((StgRec *)h)->f28);
        temp_v1->f09 = 7;
        temp_v1->state = 0;
        temp_v1->f0D = 0;
    }
}

/* At f10 (+0x10) == 0: func_8001EAE8(D_80123A1C); sets f09 = 8 and state = 0 on the record at f28 (+0x28); then for the
 * four 0x38-byte entries 1..4 of D_800BBA90 copies a byte and two halfwords (at +0x20 and +0x22, from D_800BBAB0 and
 * D_800BBAB2) from the 6-byte table D_80123EF6. */
void func_80103C34(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    s32 idx;
    s32 n;
    u8 *src;
    StgRec *obj;

    if (arg0->f10 == 0) {
        func_8001EAE8(&D_80123A1C);
        n = 1;
        src = D_80123EF6;
        idx = 0x38;
        obj = PS1_P(StgRec, arg0->f28);
        obj->f09 = 8;
        obj->state = 0;
        do {
            D_800BBA90[idx] = src[0];
            *(u16 *)(D_800BBAB0 + idx) = *(u16 *)(src + 2);
            n += 1;
            *(u16 *)(D_800BBAB2 + idx) = *(u16 *)(src + 4);
            idx += 0x38;
        } while (n < 5);
    }
}

/* Timed script on f10 (+0x10). At 0x00: func_80031824(f2C record), clears byte 0 of D_800BBA90 entries 1..4 (0x38 apart),
 * and on the record at f28 sets f09 = 9, state = 0 and adds 1 to f0D. At 0x6E: f0D = 0. At 0xBE: f09 = 0xA, state = 0,
 * f0D = 0. At 0xFA: f09 = 0xB, state = 0, f0D = 0. */
void func_80103CD8(StgHdlRec *h) {
    s32 i;
    s32 off;
    StgRec *t;

    if (((StgRec *)h)->f10 == 0) {
        func_80031824(PS1_P(u8, ((StgRec *)h)->f2C));
        i = 1;
        off = 0x38;
        do {
            D_800BBA90[off] = 0;
            i += 1;
            off += 0x38;
        } while (i < 5);
        t = PS1_P(StgRec, ((StgRec *)h)->f28);
        t->f09 = 9;
        t->state = 0;
        *(u8 *)&t->f0D = *(u8 *)&t->f0D + 1;
    }
    if (((StgRec *)h)->f10 == 0x6E) {
        t = PS1_P(StgRec, ((StgRec *)h)->f28);
        t->f0D = 0;
    }
    if (((StgRec *)h)->f10 == 0xBE) {
        t = PS1_P(StgRec, ((StgRec *)h)->f28);
        t->f09 = 0xA;
        t->state = 0;
        t->f0D = 0;
    }
    if (((StgRec *)h)->f10 == 0xFA) {
        t = PS1_P(StgRec, ((StgRec *)h)->f28);
        t->f09 = 0xB;
        t->state = 0;
        t->f0D = 0;
    }
}

/* Empty: the body does nothing. */
void func_80103DC0(StgHdlRec *h) {}

/* At f10 (+0x10) == 0: on the record at f28 (+0x28) sets f09 = 0xC, state = 0, f0D = 0. */
void func_80103DC8(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    StgRec *obj;

    if (arg0->f10 == 0) {
        obj = PS1_P(StgRec, arg0->f28);
        obj->f09 = 0xC;
        obj->state = 0;
        obj->f0D = 0;
    }
}

/* At f10 (+0x10) == 0: on the record at f28 (+0x28) sets f09 = 0xD, state = 0, f0D = 0. */
void func_80103DF4(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    StgRec *obj;

    if (arg0->f10 == 0) {
        obj = PS1_P(StgRec, arg0->f28);
        obj->f09 = 0xD;
        obj->state = 0;
        obj->f0D = 0;
    }
}

/* Timed script on f10 (+0x10): at 0x00, 0x168, 0x190 and 0x1E0 sets f09 of the record at f28 (+0x28) to 0xE, 0xF, 0x10
 * and 0x11 and clears its state and f0D. */
void func_80103E20(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    s8 var_v0;
    StgRec *temp_a0;

    switch (arg0->f10) {
    case 0x0:
        temp_a0 = PS1_P(StgRec, arg0->f28);
        var_v0 = 0xE;
        break;
    case 0x168:
        temp_a0 = PS1_P(StgRec, arg0->f28);
        var_v0 = 0xF;
        break;
    case 0x190:
        temp_a0 = PS1_P(StgRec, arg0->f28);
        var_v0 = 0x10;
        break;
    case 0x1E0:
        temp_a0 = PS1_P(StgRec, arg0->f28);
        var_v0 = 0x11;
        break;
    default:
        return;
    }
    temp_a0->f09 = var_v0;
    temp_a0->state = 0;
    temp_a0->f0D = 0;
}

/* At f10 (+0x10) == 0x50: on the record at f28 (+0x28) sets f09 = 0x12, state = 0, f0D = 0. */
void func_80103EA4(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    StgRec *obj;

    if (arg0->f10 == 0x50) {
        obj = PS1_P(StgRec, arg0->f28);
        obj->f09 = 0x12;
        obj->state = 0;
        obj->f0D = 0;
    }
}

/* Resets the D_800C356x block: D_800C356C = -1, D_800C356E = 6, D_800C356F = arg0, D_800C3560/62/64/6A/6D = 0 and
 * D_800C3570/71 = 0xFF. */
void func_80103ED0(s8 arg0) {
    D_800C356C = -1;
    D_800C356E = 6;
    D_800C356F = arg0;
    D_800C3560 = 0;
    D_800C3562 = 0;
    D_800C3564 = 0;
    D_800C356A = 0;
    D_800C356D = 0;
    D_800C3571 = 0xFF;
    D_800C3570 = 0xFF;
}

/* Empty: the body does nothing. */
void func_80103F34(StgHdlRec *h) {}

/* Timed script on f10 (+0x10): at 1 calls func_80053A08(0, 1) and sets D_800B55F8 = 0x35; whenever mask 0x08000000 of
 * D_80098A58 is clear calls func_8001F158(). */
void func_80103F3C(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f10 == 1) {
        func_80053A08(0, 1);
        D_800B55F8 = 0x35;
    }
    if (!(D_80098A58 & 0x08000000)) {
        func_8001F158();
    }
}

/* Timed script on f10 (+0x10): at 0x1F calls func_80053A08(0, 5); at 0x29 sets D_800B55F8 = 0x2D; from 0x34 on calls
 * func_8001F158(). */
void func_80103F98(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0x1F) {
        func_80053A08(0, 5);
    }
    if (((StgRec *)h)->f10 == 0x29) {
        D_800B55F8 = 0x2D;
    }
    if (((StgRec *)h)->f10 >= 0x34) {
        func_8001F158();
    }
}

/* At f10 (+0x10) == 0x1E: func_8001EAE8(D_80123EFC), then on the record at f24 (+0x24) sets f03 = 0, f0E = 0, f0D = 1 and
 * f56 (+0x56) = 0x800, and calls func_8001F158(). */
void func_8010400C(StgHdlRec *h) {
    StgRec *r = (StgRec *)h;

    if (r->f10 == 0x1E) {
        func_8001EAE8(D_80123EFC);
        PS1_P(StgRec, r->f24)->f03 = 0;
        PS1_P(StgRec, r->f24)->f0E = 0;
        PS1_P(StgRec, r->f24)->f0D = 1;
        PS1_P(StgRec, r->f24)->f56 = 0x800;
        func_8001F158();
    }
}

/* Timed script on f10 (+0x10), acting on the record at f24 (+0x24). At 1: f44 = 0x140, f0E = 2, f0D = 1, f08 = 2. At 0x5B:
 * f44 = 0. From 0x5B on, once mask 0x08000000 of D_80098A58 is clear: sets the Player_work saved position to (0x329, -0x301,
 * 0x498) with its 16.16 copy, saved rot.y = 0x4F6 and f448 = 0x30; puts the f24 record at (0x2CE, -0x301, 0x4C0) with its
 * 16.16 copies, f56 = 0xCF6, f0E = 0, f0D = 1, f44 = 0; calls func_8001F158(). */
void func_80104084(StgHdlRec *h) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    if (((StgRec *)h)->f10 == 1) {
        PS1_P(StgRec, ((StgRec *)h)->f24)->f44 = 0x140;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f0E = 2;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f0D = 1;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f08 = 2;
    }
    if (((StgRec *)h)->f10 == 0x5B) {
        PS1_P(StgRec, ((StgRec *)h)->f24)->f44 = 0;
    }
    if (((StgRec *)h)->f10 >= 0x5B && !(D_80098A58 & 0x08000000)) {
        pl->savedPos.x = 0x329;
        pl->savedPos.y = -0x301;
        pl->savedPos.z = 0x498;
        pl->savedFix.x = 0x03290000;
        pl->savedFix.y = 0xFCFF0000;
        pl->savedFix.z = 0x04980000;
        pl->savedRot.y = 0x4F6;
        pl->f448 = 0x30;
        PS1_P(StgRec, ((StgRec *)h)->f24)->pos.x = 0x2CE;
        PS1_P(StgRec, ((StgRec *)h)->f24)->pos.y = -0x301;
        PS1_P(StgRec, ((StgRec *)h)->f24)->pos.z = 0x4C0;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f1C = 0x02CE0000;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f20 = 0xFCFF0000;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f24 = 0x04C00000;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f56 = 0xCF6;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f0E = 0;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f0D = 1;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f44 = 0;
        func_8001F158();
    }
}

/* Per-frame step of a cutscene: on frame 0x1F it readies the bound object and requests sound 6; from frame 0x33 on, unless
 * the skip flag is set, it places the player (saved position, fixed-point copy, facing, counter) and the bound object at
 * their scripted spots and moves the handler on. */
void func_801041FC(StgHdlRec *h) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    if (((StgRec *)h)->f10 == 0x1F) {
        PS1_P(StgRec, ((StgRec *)h)->f24)->f0E = 8;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f0D = 1;
        func_80053A08(0, 6U);
    }
    if (((StgRec *)h)->f10 >= 0x33 && !(D_80098A58 & 0x08000000)) {
        pl->savedPos.x = 0x269;
        pl->savedPos.y = -0x301;
        pl->savedPos.z = 0x382;
        pl->savedFix.x = 0x02690000;
        pl->savedFix.y = 0xFCFF0000;
        pl->savedFix.z = 0x03820000;
        pl->savedRot.y = 0x800;
        pl->f448 = 0xC;
        PS1_P(StgRec, ((StgRec *)h)->f24)->pos.x = 0x1A1;
        PS1_P(StgRec, ((StgRec *)h)->f24)->pos.y = -0x301;
        PS1_P(StgRec, ((StgRec *)h)->f24)->pos.z = 0x385;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f1C = 0x01A10000;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f20 = 0xFCFF0000;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f24 = 0x03850000;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f56 = 0x800;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f0E = 1;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f0D = 1;
        func_8001F158();
    }
}

/* Moves the player's saved position 5 units along z each frame (16.16 copy and integer copy); sets f44 of the
 * linked record on frame 1 and on frame 0x96 requests stage 6, entry 1 and resets the handler. The request stores
 * follow the order func_80103438 and func_80103ED0 use (func_80106A44 orders them differently); the unsigned addition
 * keeps the wrapping position update defined. */
void Stg_advance_player_entry1(StgHdlRec *hdr) {
    PL_WORK *player = (PL_WORK *)D_800B51B0;

    if (((StgRec *)hdr)->f10 == 1) {
        PS1_P(StgRec, ((StgRec *)hdr)->f24)->f44 = 0x40;
    }
    player->savedFix.z = (u32)player->savedFix.z + 0x50000u;
    player->savedPos.z = player->savedFix.z >> 16; /* integer copy read back from the stored 16.16 field */
    if (((StgRec *)hdr)->f10 == 0x96) {
        D_800C356C = 1;
        D_800C356E = 6;
        D_800C356F = 1;
        D_800C356D = 0;
        D_800C3571 = 0xA;
        D_800C3570 = 0xFF;
        ((StgRec *)hdr)->f0B = 1;
        ((StgRec *)hdr)->state = 0;
        func_8001F158();
    }
}

/* Empty: the body does nothing. */
void func_801043F4(StgHdlRec *h) {}

/* At f10 (+0x10) == 0: sets the Player_work saved position to (-0x4E, -1, -0x51) with its 16.16 copy, saved rot.y = 0x800
 * and f448 = 0x30; calls func_8001EAE8(D_80123EFC); sets up the record at f24 (+0x24) (f03 = 0,
 * position (0x51, -1, -0x51) with its 16.16 copies, f56 = 0x800, f0E = 0, f0D = 1, f44 = 0); calls func_8001EAE8 on the
 * three 0x14-byte records after D_80123EFC; then sets f56 and f44 on the records at f28, f2C (both 0) and f30
 * (f56 = 0x800, f44 = 0). */
void func_801043FC(StgHdlRec *h) {
    StgRec *r = (StgRec *)h;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    if (r->f10 == 0) {
        pl->savedPos.x = -0x4E;
        pl->savedPos.y = -1; /* store order kept for the match: with savedFix.x right after savedPos.x the -1/-0x51 constants load after the first store */
        pl->savedPos.z = -0x51;
        pl->savedFix.x = -0x4E0000;
        pl->savedFix.y = -0x10000;
        pl->savedFix.z = -0x510000;
        pl->savedRot.y = 0x800;
        pl->f448 = 0x30;
        func_8001EAE8(D_80123EFC);
        PS1_P(StgRec, r->f24)->f03 = 0;
        PS1_P(StgRec, r->f24)->pos.x = 0x51;
        PS1_P(StgRec, r->f24)->pos.y = -1;
        PS1_P(StgRec, r->f24)->pos.z = -0x51;
        PS1_P(StgRec, r->f24)->f1C = 0x510000;
        PS1_P(StgRec, r->f24)->f20 = 0xFFFF0000;
        PS1_P(StgRec, r->f24)->f24 = 0xFFAF0000;
        PS1_P(StgRec, r->f24)->f56 = 0x800;
        PS1_P(StgRec, r->f24)->f0E = 0;
        PS1_P(StgRec, r->f24)->f0D = 1;
        PS1_P(StgRec, r->f24)->f44 = 0;
        func_8001EAE8(D_80123EFC + 0x14); /* PS1-layout: spawn record 1 of 0x14 bytes */
        func_8001EAE8(D_80123EFC + 0x28); /* PS1-layout: spawn record 2 of 0x14 bytes */
        func_8001EAE8(D_80123EFC + 0x3C); /* PS1-layout: spawn record 3 of 0x14 bytes */
        PS1_P(StgRec, r->f28)->f56 = 0;
        PS1_P(StgRec, r->f28)->f44 = 0;
        PS1_P(StgRec, r->f2C)->f56 = 0;
        PS1_P(StgRec, r->f2C)->f44 = 0;
        PS1_P(StgRec, r->f30)->f56 = 0x800;
        PS1_P(StgRec, r->f30)->f44 = 0;
    }
}

/* Empty: the body does nothing. */
void func_801045AC(StgHdlRec *h) {}

/* When the f28 (+0x28) record has f08 == 1, sets f08 = 2 on the f28, f2C and f30 records. At f10 (+0x10) == 0x3D calls
 * func_8001F158() and clears mask 0x02 in Player_work f00 and in byte 0 of the f24 record. */
void func_801045B4(StgHdlRec *h) {
    StgRec *temp_a0;
    u8 *temp_v1;
    s32 mask = ~2;

    temp_a0 = PS1_P(StgRec, ((StgRec *)h)->f28);
    if (temp_a0->f08 == 1) {
        temp_a0->f08 = 2;
        PS1_P(StgRec, ((StgRec *)h)->f2C)->f08 = 2;
        PS1_P(StgRec, ((StgRec *)h)->f30)->f08 = 2;
    }
    if (((StgRec *)h)->f10 == 0x3D) {
        func_8001F158();
        ((PL_WORK *)D_800B51B0)->f00 &= mask;
        temp_v1 = PS1_P(u8, ((StgRec *)h)->f24);
        *temp_v1 &= mask;
    }
}

/* Timed script on f10 (+0x10): at 0x1F sets f0E = 8 and f0D = 1 on the record at f28 (+0x28) and calls func_80053A08(0,
 * 0x37); from 0x33 on, once mask 0x08000000 of D_80098A58 is clear, calls func_8001F158(). */
void func_80104654(StgHdlRec *h) {
    StgRec *temp_v1;

    if (((StgRec *)h)->f10 == 0x1F) {
        temp_v1 = PS1_P(StgRec, ((StgRec *)h)->f28);
        temp_v1->f0E = 8;
        temp_v1 = PS1_P(StgRec, ((StgRec *)h)->f28);
        temp_v1->f0D = 1;
        func_80053A08(0, 0x37);
    }
    if ((((StgRec *)h)->f10 >= 0x33) && !(D_80098A58 & 0x08000000)) {
        func_8001F158();
    }
}

/* Timed script on f10 (+0x10): at 1 ORs 2 into byte 0 of the record at f24 (+0x24); at 0x10 sets f0E = 8 and f0D = 1
 * on that record and calls func_80053A08(0, 0x38); from 0x20 on, once mask 0x08000000 of D_80098A58 is clear, calls
 * func_8001F158(). */
void func_801046DC(StgHdlRec *h) {
    StgRec *temp_v1;

    if (((StgRec *)h)->f10 == 1) {
        temp_v1 = PS1_P(StgRec, ((StgRec *)h)->f24);
        temp_v1->f00 = (u8) (temp_v1->f00 | 2);
    }
    if (((StgRec *)h)->f10 == 0x10) {
        PS1_P(StgRec, ((StgRec *)h)->f24)->f0E = 8;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f0D = 1;
        func_80053A08(0, 0x38);
    }
    if ((((StgRec *)h)->f10 >= 0x20) && !(D_80098A58 & 0x08000000)) {
        func_8001F158();
    }
}

/* Timed script on f10 (+0x10): at 1 ORs 2 into Player_work f00; at 0x10 sets f0E = 8 and f0D = 1 on the record at f2C
 * (+0x2C) and calls func_80053A08(0, 0x39); from 0x20 on, once mask 0x08000000 of D_80098A58 is clear, calls
 * func_8001F158(). */
void func_8010478C(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 1) {
        ((PL_WORK *)D_800B51B0)->f00 |= 2;
    }
    if (((StgRec *)h)->f10 == 0x10) {
        PS1_P(StgRec, ((StgRec *)h)->f2C)->f0E = 8;
        PS1_P(StgRec, ((StgRec *)h)->f2C)->f0D = 1;
        func_80053A08(0, 0x39U);
    }
    if ((((StgRec *)h)->f10 >= 0x20) && !(D_80098A58 & 0x08000000)) {
        func_8001F158();
    }
}

/* Timed script on f10 (+0x10): at 0x10 sets f0E = 8 and f0D = 1 on the record at f28 (+0x28) and calls func_80053A08(0,
 * 0x3A); from 0x20 on, once mask 0x08000000 of D_80098A58 is clear, calls func_8001F158(). */
void func_8010483C(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0x10) {
        PS1_P(StgRec, ((StgRec *)h)->f28)->f0E = 8;
        PS1_P(StgRec, ((StgRec *)h)->f28)->f0D = 1;
        func_80053A08(0, 0x3AU);
    }
    if ((((StgRec *)h)->f10 >= 0x20) && !(D_80098A58 & 0x08000000)) {
        func_8001F158();
    }
}

/* Timed script on f10 (+0x10): at 0x10 sets fE = 8 and fD = 1 on the record at f2C (+0x2C) and calls func_80053A08(0,
 * 0x3B); from 0x20 on, once mask 0x08000000 of D_80098A58 is clear, calls func_8001F158(). */
void func_801048C4(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0x10) {
        PS1_P(StgInitA, ((StgRec *)h)->f2C)->fE = 8;
        PS1_P(StgInitA, ((StgRec *)h)->f2C)->fD = 1;
        func_80053A08(0, 0x3BU);
    }
    if ((((StgRec *)h)->f10 >= 0x20) && !(D_80098A58 & 0x08000000)) {
        func_8001F158();
    }
}

/* Timed script on f10 (+0x10). At 0x10: func_8001A008(0x18C, 0, 0). At 0x1F: func_8001A008(0x18D, 0, 0), f0E = 8 and f0D =
 * 1 on the record at f30 (+0x30), func_80053A08(0, 0x3C), f0E = 1 and f0D = 1 on the f24 record, Player_work f448 = 0xC.
 * For f10 in 0x20..0x3E each call adds 0x40 to the Player_work saved rot.y (D_800B55F2) and subtracts 0x40 from f56 of
 * the f24 record. At 0x3F: f24 record f0E = 0, f0D = 1, Player_work f448 = 0x30. From 0x4A on, once mask 0x08000000 of
 * D_80098A58 is clear, calls func_8001F158(). */
void func_8010494C(StgHdlRec *h) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    if (((StgRec *)h)->f10 == 0x10) {
        func_8001A008(0x18C, 0, 0);
    }
    if (((StgRec *)h)->f10 == 0x1F) {
        func_8001A008(0x18D, 0, 0);
        PS1_P(StgRec, ((StgRec *)h)->f30)->f0E = 8;
        PS1_P(StgRec, ((StgRec *)h)->f30)->f0D = 1;
        func_80053A08(0, 0x3C);
        PS1_P(StgRec, ((StgRec *)h)->f24)->f0E = 1;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f0D = 1;
        pl->f448 = 0xC;
    }
    if ((u32)(((StgRec *)h)->f10 - 0x20) < 0x1FU) {
        /* matching: kept as the Player_work alias symbol (savedRot.y, u16 view of the s16): the original holds the symbol address in a register across the add, any PL_WORK-based form (field, pointer, StgPos view) folds it into lui/%lo and changes 17 lines */
        *(u16 *)&D_800B55F2 += 0x40;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f56 -= 0x40;
    }
    if (((StgRec *)h)->f10 == 0x3F) {
        PS1_P(StgRec, ((StgRec *)h)->f24)->f0E = 0;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f0D = 1;
        pl->f448 = 0x30;
    }
    if ((((StgRec *)h)->f10 >= 0x4A) && !(D_80098A58 & 0x08000000)) {
        func_8001F158();
    }
}

/* Timed script on f10 (+0x10), acting on the record at f30 (+0x30): at 0x10 f0E = 1, f0D = 1, f44 = 0x3C and
 * func_80053A08(0, 0x3D); from 0x56 on f0E = 0, f0D = 1, f44 = 0; from 0x57 on, once mask 0x08000000 of D_80098A58 is clear,
 * func_8001F158(). */
void func_80104AAC(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0x10) {
        PS1_P(StgRec, ((StgRec *)h)->f30)->f0E = 1;
        PS1_P(StgRec, ((StgRec *)h)->f30)->f0D = 1;
        PS1_P(StgRec, ((StgRec *)h)->f30)->f44 = 0x3C;
        func_80053A08(0, 0x3D);
    }
    if (((StgRec *)h)->f10 >= 0x56) {
        PS1_P(StgRec, ((StgRec *)h)->f30)->f0E = 0;
        PS1_P(StgRec, ((StgRec *)h)->f30)->f0D = 1;
        PS1_P(StgRec, ((StgRec *)h)->f30)->f44 = 0;
    }
    if ((((StgRec *)h)->f10 >= 0x57) && !(D_80098A58 & 0x08000000)) {
        func_8001F158();
    }
}

/* Timed script on f10 (+0x10): at 0x10 sets f0E = 8 and f0D = 1 on the record at f2C (+0x2C) and calls func_80053A08(0,
 * 0x3E); from 0x20 on, once mask 0x08000000 of D_80098A58 is clear, calls func_8001F158(). */
void func_80104B74(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0x10) {
        PS1_P(StgRec, ((StgRec *)h)->f2C)->f0E = 8;
        PS1_P(StgRec, ((StgRec *)h)->f2C)->f0D = 1;
        func_80053A08(0, 0x3E);
    }
    if ((((StgRec *)h)->f10 >= 0x20) && !(D_80098A58 & 0x08000000)) {
        func_8001F158();
    }
}

/* Timed script on f10 (+0x10): at 0x10 sets f0E = 8 and f0D = 1 on the record at f28 (+0x28) and calls func_80053A08(0,
 * 0x3F); from 0x20 on, once mask 0x08000000 of D_80098A58 is clear, clears mask 0x02 in Player_work f00 and calls
 * func_8001F158(). */
void func_80104BFC(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0x10) {
        PS1_P(StgRec, ((StgRec *)h)->f28)->f0E = 8;
        PS1_P(StgRec, ((StgRec *)h)->f28)->f0D = 1;
        func_80053A08(0, 0x3F);
    }
    if ((((StgRec *)h)->f10 >= 0x20) && !(D_80098A58 & 0x08000000)) {
        ((PL_WORK *)D_800B51B0)->f00 &= 0xFD;
        func_8001F158();
    }
}

/* Timed script on f10 (+0x10): at 0x10 sets f0E = 8 and f0D = 1 on the record at f2C (+0x2C) and calls func_80053A08(0,
 * 0x40); from 0x20 on, once mask 0x08000000 of D_80098A58 is clear, calls func_8001F158(). */
void func_80104C98(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0x10) {
        PS1_P(StgRec, ((StgRec *)h)->f2C)->f0E = 8;
        PS1_P(StgRec, ((StgRec *)h)->f2C)->f0D = 1;
        func_80053A08(0, 0x40);
    }
    if ((((StgRec *)h)->f10 >= 0x20) && !(D_80098A58 & 0x08000000)) {
        func_8001F158();
    }
}

/* Empty: the body does nothing. */
void func_80104D20(StgHdlRec *h) {}

/* At f10 (+0x10) == 1 sets D_800B55F8 = 0x82 and calls func_80053A08(0, 2); whenever mask 0x08000000 of D_80098A58 is
 * clear calls func_8001F158(). */
void func_80104D28(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f10 == 1) {
        D_800B55F8 = 0x82;
        func_80053A08(0, 2);
    }
    if (!(D_80098A58 & 0x08000000)) {
        func_8001F158();
    }
}

/* Timed script on f10 (+0x10): at 0x1F calls func_80053A08(0, 7); at 0x29 sets D_800B55F8 = 0x2D; from 0x34 on calls
 * func_8001F158(). */
void func_80104D84(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0x1F) {
        func_80053A08(0, 7);
    }
    if (((StgRec *)h)->f10 == 0x29) {
        D_800B55F8 = 0x2D;
    }
    if (((StgRec *)h)->f10 >= 0x34) {
        func_8001F158();
    }
}

/* At f10 (+0x10) == 0x1E: func_8001EAE8(D_80123EFC), then on the record at f24 (+0x24) sets f03 = 0, f0E = 0, f0D = 1 and
 * f56 (+0x56) = 0x800, and calls func_8001F158(). */
void func_80104DF8(StgHdlRec *h) {
    StgRec *r = (StgRec *)h;

    if (r->f10 == 0x1E) {
        func_8001EAE8(D_80123EFC);
        PS1_P(StgRec, r->f24)->f03 = 0;
        PS1_P(StgRec, r->f24)->f0E = 0;
        PS1_P(StgRec, r->f24)->f0D = 1;
        PS1_P(StgRec, r->f24)->f56 = 0x800;
        func_8001F158();
    }
}

/* Timed script on f10 (+0x10), acting on the record at f24 (+0x24). At 1: f44 = 0x140, f0E = 2, f0D = 1, f08 = 2. At 0x5B:
 * f44 = 0. From 0x5B on, once mask 0x08000000 of D_80098A58 is clear: sets the Player_work saved position to (0x329, -0x301,
 * 0x498) with its 16.16 copy, saved rot.y = 0x4F6 and f448 = 0x30; puts the f24 record at (0x2CE, -0x301, 0x4C0) with its
 * 16.16 copies, f56 = 0xCF6, f0E = 0, f0D = 1, f44 = 0; calls func_8001F158(). */
void func_80104E70(StgHdlRec *h) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    if (((StgRec *)h)->f10 == 1) {
        PS1_P(StgRec, ((StgRec *)h)->f24)->f44 = 0x140;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f0E = 2;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f0D = 1;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f08 = 2;
    }
    if (((StgRec *)h)->f10 == 0x5B) {
        PS1_P(StgRec, ((StgRec *)h)->f24)->f44 = 0;
    }
    if (((StgRec *)h)->f10 >= 0x5B && !(D_80098A58 & 0x08000000)) {
        pl->savedPos.x = 0x329;
        pl->savedPos.y = -0x301;
        pl->savedPos.z = 0x498;
        pl->savedFix.x = 0x03290000;
        pl->savedFix.y = 0xFCFF0000;
        pl->savedFix.z = 0x04980000;
        pl->savedRot.y = 0x4F6;
        pl->f448 = 0x30;
        PS1_P(StgRec, ((StgRec *)h)->f24)->pos.x = 0x2CE;
        PS1_P(StgRec, ((StgRec *)h)->f24)->pos.y = -0x301;
        PS1_P(StgRec, ((StgRec *)h)->f24)->pos.z = 0x4C0;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f1C = 0x02CE0000;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f20 = 0xFCFF0000;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f24 = 0x04C00000;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f56 = 0xCF6;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f0E = 0;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f0D = 1;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f44 = 0;
        func_8001F158();
    }
}

/* Timed script on f10 (+0x10): at 0x1F sets fE = 8 and fD = 1 on the record at f24 (+0x24) and calls func_80053A08(0, 8);
 * from 0x33 on, once mask 0x08000000 of D_80098A58 is clear, calls func_8001F158(). */
void func_80104FE8(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0x1F) {
        PS1_P(StgInitA, ((StgRec *)h)->f24)->fE = 8;
        PS1_P(StgInitA, ((StgRec *)h)->f24)->fD = 1;
        func_80053A08(0, 8U);
    }
    if ((((StgRec *)h)->f10 >= 0x33) && !(D_80098A58 & 0x08000000)) {
        func_8001F158();
    }
}

/* Timed script on f10 (+0x10): at 0x1F sets D_800B55F8 = 0x32 and calls func_80053A08(0, 9); from 0x33 on, once mask
 * 0x08000000 of D_80098A58 is clear, calls func_8001F158(). */
void func_80105070(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f10 == 0x1F) {
        D_800B55F8 = 0x32;
        func_80053A08(0, 9U);
    }
    if ((arg0->f10 >= 0x33) && !(D_80098A58 & 0x08000000)) {
        func_8001F158();
    }
}

/* Timed script on f10 (+0x10), acting on the record at f24 (+0x24). At 0x1F: f0E = 0x12, f0D = 1, func_80053A08(0, 0xA).
 * From 0x33 on, once mask 0x08000000 of D_80098A58 is clear: sets the Player_work saved position to (0x269, -0x301, 0x382)
 * with its 16.16 copy, saved rot.y = 0x800 and f448 = 0xC; puts the f24 record at (0x1A1, -0x301, 0x385) with its 16.16
 * copies, f56 = 0x800, f0E = 1, f0D = 1; calls func_8001F158(). */
void func_801050EC(StgHdlRec *h) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    if (((StgRec *)h)->f10 == 0x1F) {
        PS1_P(StgRec, ((StgRec *)h)->f24)->f0E = 0x12;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f0D = 1;
        func_80053A08(0, 0xA);
    }
    if (((StgRec *)h)->f10 >= 0x33 && !(D_80098A58 & 0x08000000)) {
        pl->savedPos.x = 0x269;
        pl->savedPos.y = -0x301;
        pl->savedPos.z = 0x382;
        pl->savedFix.x = 0x02690000;
        pl->savedFix.y = 0xFCFF0000;
        pl->savedFix.z = 0x03820000;
        pl->savedRot.y = 0x800;
        pl->f448 = 0xC;
        PS1_P(StgRec, ((StgRec *)h)->f24)->pos.x = 0x1A1;
        PS1_P(StgRec, ((StgRec *)h)->f24)->pos.y = -0x301;
        PS1_P(StgRec, ((StgRec *)h)->f24)->pos.z = 0x385;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f1C = 0x01A10000;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f20 = 0xFCFF0000;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f24 = 0x03850000;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f56 = 0x800;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f0E = 1;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f0D = 1;
        func_8001F158();
    }
}

/* Twin of Stg_advance_player_entry1 that requests entry 4: moves the player's saved position 5 units along z
 * each frame, sets f44 of the linked record on frame 1 and on frame 0x96 requests stage 6, entry 4. */
void Stg_advance_player_entry4(StgHdlRec *hdr) {
    PL_WORK *player = (PL_WORK *)D_800B51B0;

    if (((StgRec *)hdr)->f10 == 1) {
        PS1_P(StgRec, ((StgRec *)hdr)->f24)->f44 = 0x40;
    }
    player->savedFix.z = (u32)player->savedFix.z + 0x50000u;
    player->savedPos.z = player->savedFix.z >> 16; /* integer copy read back from the stored 16.16 field */
    if (((StgRec *)hdr)->f10 == 0x96) {
        D_800C356C = 1;
        D_800C356E = 6;
        D_800C356F = 4;
        D_800C356D = 0;
        D_800C3571 = 0xA;
        D_800C3570 = 0xFF;
        ((StgRec *)hdr)->f0B = 1;
        ((StgRec *)hdr)->state = 0;
        func_8001F158();
    }
}

/* Empty: the body does nothing. */
void func_801052E8(StgHdlRec *h) {}

/* At f10 (+0x10) == 0: sets the Player_work saved position to (-0x4E, -1, -0x51) with its 16.16 copy, saved rot.y = 0x800
 * and f448 = 0x30; calls func_8001EAE8(D_80123EFC); sets up the record at f24 (+0x24) (f03 = 0,
 * position (0x51, -1, -0x51) with its 16.16 copies, f56 = 0x800, f0E = 0, f0D = 1, f44 = 0); calls func_8001EAE8 on the
 * three 0x14-byte records after D_80123EFC; then sets f56 and f44 on the records at f28, f2C (both 0) and f30
 * (f56 = 0x800, f44 = 0). */
void func_801052F0(StgHdlRec *h) {
    StgRec *r = (StgRec *)h;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    if (r->f10 == 0) {
        pl->savedPos.x = -0x4E;
        pl->savedPos.y = -1; /* store order kept for the match: with savedFix.x right after savedPos.x the -1/-0x51 constants load after the first store */
        pl->savedPos.z = -0x51;
        pl->savedFix.x = -0x4E0000;
        pl->savedFix.y = -0x10000;
        pl->savedFix.z = -0x510000;
        pl->savedRot.y = 0x800;
        pl->f448 = 0x30;
        func_8001EAE8(D_80123EFC);
        PS1_P(StgRec, r->f24)->f03 = 0;
        PS1_P(StgRec, r->f24)->pos.x = 0x51;
        PS1_P(StgRec, r->f24)->pos.y = -1;
        PS1_P(StgRec, r->f24)->pos.z = -0x51;
        PS1_P(StgRec, r->f24)->f1C = 0x510000;
        PS1_P(StgRec, r->f24)->f20 = 0xFFFF0000;
        PS1_P(StgRec, r->f24)->f24 = 0xFFAF0000;
        PS1_P(StgRec, r->f24)->f56 = 0x800;
        PS1_P(StgRec, r->f24)->f0E = 0;
        PS1_P(StgRec, r->f24)->f0D = 1;
        PS1_P(StgRec, r->f24)->f44 = 0;
        func_8001EAE8(D_80123EFC + 0x14); /* PS1-layout: spawn record 1 of 0x14 bytes */
        func_8001EAE8(D_80123EFC + 0x28); /* PS1-layout: spawn record 2 of 0x14 bytes */
        func_8001EAE8(D_80123EFC + 0x3C); /* PS1-layout: spawn record 3 of 0x14 bytes */
        PS1_P(StgRec, r->f28)->f56 = 0;
        PS1_P(StgRec, r->f28)->f44 = 0;
        PS1_P(StgRec, r->f2C)->f56 = 0;
        PS1_P(StgRec, r->f2C)->f44 = 0;
        PS1_P(StgRec, r->f30)->f56 = 0x800;
        PS1_P(StgRec, r->f30)->f44 = 0;
    }
}

/* Empty: the body does nothing. */
void func_801054A0(void) {}

/* When the f28 (+0x28) record has f08 == 1, sets f08 = 2 on the f28, f2C and f30 records. At f10 (+0x10) == 0x3D calls
 * func_8001F158() and clears mask 0x02 in Player_work f00 and in byte 0 of the f24 record. */
void func_801054A8(StgHdlRec *h) {
    StgRec *temp_a0;
    u8 *temp_v1;
    s32 mask = ~2;

    temp_a0 = PS1_P(StgRec, ((StgRec *)h)->f28);
    if (temp_a0->f08 == 1) {
        temp_a0->f08 = 2;
        PS1_P(StgRec, ((StgRec *)h)->f2C)->f08 = 2;
        PS1_P(StgRec, ((StgRec *)h)->f30)->f08 = 2;
    }
    if (((StgRec *)h)->f10 == 0x3D) {
        func_8001F158();
        ((PL_WORK *)D_800B51B0)->f00 &= mask;
        temp_v1 = PS1_P(u8, ((StgRec *)h)->f24);
        *temp_v1 &= mask;
    }
}

/* Timed script on f10 (+0x10): at 0x1F sets f0E = 8 and f0D = 1 on the record at f28 (+0x28) and calls func_80053A08(0,
 * 0x37); from 0x33 on, once mask 0x08000000 of D_80098A58 is clear, calls func_8001F158(). */
void func_80105548(StgHdlRec *h) {
    StgRec *temp_v1;

    if (((StgRec *)h)->f10 == 0x1F) {
        temp_v1 = PS1_P(StgRec, ((StgRec *)h)->f28);
        temp_v1->f0E = 8;
        temp_v1 = PS1_P(StgRec, ((StgRec *)h)->f28);
        temp_v1->f0D = 1;
        func_80053A08(0, 0x37);
    }
    if ((((StgRec *)h)->f10 >= 0x33) && !(D_80098A58 & 0x08000000)) {
        func_8001F158();
    }
}

/* Timed script on f10 (+0x10): at 1 ORs 2 into byte 0 of the record at f24 (+0x24); at 0x10 sets f0E = 8 and f0D = 1 on
 * that record and calls func_80053A08(0, 0x38); from 0x20 on, once mask 0x08000000 of D_80098A58 is clear, calls
 * func_8001F158(). */
void func_801055D0(StgHdlRec *h) {
    StgRec *temp_v1;

    if (((StgRec *)h)->f10 == 1) {
        temp_v1 = PS1_P(StgRec, ((StgRec *)h)->f24);
        temp_v1->f00 = (u8) (temp_v1->f00 | 2);
    }
    if (((StgRec *)h)->f10 == 0x10) {
        PS1_P(StgRec, ((StgRec *)h)->f24)->f0E = 8;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f0D = 1;
        func_80053A08(0, 0x38);
    }
    if ((((StgRec *)h)->f10 >= 0x20) && !(D_80098A58 & 0x08000000)) {
        func_8001F158();
    }
}

/* Timed script on f10 (+0x10): at 1 ORs 2 into Player_work f00; at 0x10 sets f0E = 8 and f0D = 1 on the record at f2C
 * (+0x2C) and calls func_80053A08(0, 0x41); from 0x20 on, once mask 0x08000000 of D_80098A58 is clear, calls
 * func_8001F158(). */
void func_80105680(StgRec *r) {
    if (r->f10 == 1) {
        ((PL_WORK *)D_800B51B0)->f00 |= 2;
    }
    if (r->f10 == 0x10) {
        PS1_P(StgRec, r->f2C)->f0E = 8;
        PS1_P(StgRec, r->f2C)->f0D = 1;
        func_80053A08(0, 0x41U);
    }
    if ((r->f10 >= 0x20) && !(D_80098A58 & 0x08000000)) {
        func_8001F158();
    }
}

/* Timed script on f10 (+0x10): at 0x10 sets fE = 8 and fD = 1 on the record at f28 (+0x28) and calls func_80053A08(0,
 * 0x42); from 0x20 on, once mask 0x08000000 of D_80098A58 is clear, calls func_8001F158(). */
void func_80105730(StgRec *r) {
    if (r->f10 == 0x10) {
        PS1_P(StgInitA, r->f28)->fE = 8;
        PS1_P(StgInitA, r->f28)->fD = 1;
        func_80053A08(0, 0x42U);
    }
    if ((r->f10 >= 0x20) && !(D_80098A58 & 0x08000000)) {
        func_8001F158();
    }
}

/* Timed script on f10 (+0x10): at 0x10 sets fE = 8 and fD = 1 on the record at f2C (+0x2C) and calls func_80053A08(0,
 * 0x43); from 0x20 on, once mask 0x08000000 of D_80098A58 is clear, calls func_8001F158(). */
void func_801057B8(StgRec *r) {
    if (r->f10 == 0x10) {
        PS1_P(StgInitA, r->f2C)->fE = 8;
        PS1_P(StgInitA, r->f2C)->fD = 1;
        func_80053A08(0, 0x43U);
    }
    if ((r->f10 >= 0x20) && !(D_80098A58 & 0x08000000)) {
        func_8001F158();
    }
}

/* Timed script on f10 (+0x10). At 0x10: func_8001A008(0x18C, 0, 0). At 0x1F: func_8001A008(0x18D, 0, 0), f0E = 8 and f0D =
 * 1 on the record at f30 (+0x30), func_80053A08(0, 0x3C), f0E = 1 and f0D = 1 on the f24 record, Player_work f448 = 0xC.
 * For f10 in 0x20..0x3E each call adds 0x40 to the Player_work saved rot.y (D_800B55F2) and subtracts 0x40 from f56 of
 * the f24 record. At 0x3F: f24 record f0E = 0, f0D = 1, Player_work f448 = 0x30. From 0x4A on, once mask 0x08000000 of
 * D_80098A58 is clear, calls func_8001F158(). */
void func_80105840(StgHdlRec *h) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    if (((StgRec *)h)->f10 == 0x10) {
        func_8001A008(0x18C, 0, 0);
    }
    if (((StgRec *)h)->f10 == 0x1F) {
        func_8001A008(0x18D, 0, 0);
        PS1_P(StgRec, ((StgRec *)h)->f30)->f0E = 8;
        PS1_P(StgRec, ((StgRec *)h)->f30)->f0D = 1;
        func_80053A08(0, 0x3C);
        PS1_P(StgRec, ((StgRec *)h)->f24)->f0E = 1;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f0D = 1;
        pl->f448 = 0xC;
    }
    if ((u32)(((StgRec *)h)->f10 - 0x20) < 0x1FU) {
        /* matching: kept as the Player_work alias symbol (savedRot.y, u16 view of the s16): the original holds the symbol address in a register across the add, any PL_WORK-based form (field, pointer, StgPos view) folds it into lui/%lo and changes 17 lines */
        *(u16 *)&D_800B55F2 += 0x40;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f56 -= 0x40;
    }
    if (((StgRec *)h)->f10 == 0x3F) {
        PS1_P(StgRec, ((StgRec *)h)->f24)->f0E = 0;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f0D = 1;
        pl->f448 = 0x30;
    }
    if ((((StgRec *)h)->f10 >= 0x4A) && !(D_80098A58 & 0x08000000)) {
        func_8001F158();
    }
}

/* Timed script on f10 (+0x10), acting on the record at f30 (+0x30): at 0x10 f0E = 1, f0D = 1, f44 = 0x3C and
 * func_80053A08(0, 0x3D); from 0x56 on f0E = 0, f0D = 1, f44 = 0; from 0x57 on, once mask 0x08000000 of D_80098A58 is clear,
 * func_8001F158(). */
void func_801059A0(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0x10) {
        PS1_P(StgRec, ((StgRec *)h)->f30)->f0E = 1;
        PS1_P(StgRec, ((StgRec *)h)->f30)->f0D = 1;
        PS1_P(StgRec, ((StgRec *)h)->f30)->f44 = 0x3C;
        func_80053A08(0, 0x3D);
    }
    if (((StgRec *)h)->f10 >= 0x56) {
        PS1_P(StgRec, ((StgRec *)h)->f30)->f0E = 0;
        PS1_P(StgRec, ((StgRec *)h)->f30)->f0D = 1;
        PS1_P(StgRec, ((StgRec *)h)->f30)->f44 = 0;
    }
    if ((((StgRec *)h)->f10 >= 0x57) && !(D_80098A58 & 0x08000000)) {
        func_8001F158();
    }
}

/* Timed script on f10 (+0x10): at 0x10 sets f0E = 8 and f0D = 1 on the record at f2C (+0x2C) and calls func_80053A08(0,
 * 0x3E); from 0x20 on, once mask 0x08000000 of D_80098A58 is clear, calls func_8001F158(). */
void func_80105A68(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0x10) {
        PS1_P(StgRec, ((StgRec *)h)->f2C)->f0E = 8;
        PS1_P(StgRec, ((StgRec *)h)->f2C)->f0D = 1;
        func_80053A08(0, 0x3E);
    }
    if ((((StgRec *)h)->f10 >= 0x20) && !(D_80098A58 & 0x08000000)) {
        func_8001F158();
    }
}

/* Timed script on f10 (+0x10): at 0x10 sets f0E = 8 and f0D = 1 on the record at f28 (+0x28) and calls func_80053A08(0,
 * 0x3F); from 0x20 on, once mask 0x08000000 of D_80098A58 is clear, clears mask 0x02 in Player_work f00 and calls
 * func_8001F158(). */
void func_80105AF0(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0x10) {
        PS1_P(StgRec, ((StgRec *)h)->f28)->f0E = 8;
        PS1_P(StgRec, ((StgRec *)h)->f28)->f0D = 1;
        func_80053A08(0, 0x3F);
    }
    if ((((StgRec *)h)->f10 >= 0x20) && !(D_80098A58 & 0x08000000)) {
        ((PL_WORK *)D_800B51B0)->f00 &= 0xFD;
        func_8001F158();
    }
}

/* Timed script on f10 (+0x10): at 0x10 sets f0E = 8 and f0D = 1 on the record at f2C (+0x2C) and calls func_80053A08(0,
 * 0x40); from 0x20 on, once mask 0x08000000 of D_80098A58 is clear, calls func_8001F158(). */
void func_80105B8C(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0x10) {
        PS1_P(StgRec, ((StgRec *)h)->f2C)->f0E = 8;
        PS1_P(StgRec, ((StgRec *)h)->f2C)->f0D = 1;
        func_80053A08(0, 0x40);
    }
    if ((((StgRec *)h)->f10 >= 0x20) && !(D_80098A58 & 0x08000000)) {
        func_8001F158();
    }
}

/* Calls func_8001F158(). */
void func_80105C14(void) {
    func_8001F158();
}

/* Empty: the body does nothing. */
void func_80105C34(void) {}

/* Calls func_8001E6C0(0, 0, 0). If Sce_flag_test(0x629) is set, D_800BC7F0 = &D_8012411C, the handler-table pointer fA4
 * (+0xA4) = &D_80124374 and func_8001E390(0x2E1) is called; otherwise D_800BC7F0 = &D_80123F74 and fA4 = &D_801242C4.
 * Then clears f0B, the state byte (+0x0A) and the word at +0x0C, and calls func_8001DA8C(0x52C). */
void func_80105C3C(StgRec *r) {
    func_8001E6C0(0, 0, 0);
    if (Sce_flag_test(0x629U) != 0) {
        D_800BC7F0 = PS1_A(&D_8012411C);
        ((StgHdlRec *)r)->fA4 = PS1_A(&D_80124374);
        func_8001E390(0x2E1);
    } else {
        D_800BC7F0 = PS1_A(&D_80123F74);
        ((StgHdlRec *)r)->fA4 = PS1_A(&D_801242C4);
    }
    r->f0B = 0;
    r->state = 0;
    *(u32 *)((u8 *)r + 0xC) = 0; /* PS1-layout */
    r->f0B = 0;
    r->state = 0;
    func_8001DA8C(0x52CU);
}

/* Unless f08 (+0x08) is 0xFF, calls the handler stored as word 1 of the table at fA4 (+0xA4) with the record. */
void func_80105CE0(StgHdlRec *h) {
    if (h->f08 != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, h->fA4)[1])(h);
    }
}
