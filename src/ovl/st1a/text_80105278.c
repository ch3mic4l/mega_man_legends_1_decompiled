#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "psyq/libgpu.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "ovl/titlectl.h"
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
#include "gte.h"
#include "ovl/st1a_decls.h"

/* Advances the title-controller setup through player readiness and CD loads.
 * Sets the saved player pose, callback address and controller state, then
 * runs the sequence and scene helpers; f0A records func_8001DE84 input. */
void func_80105278(StgRec *header) {
    TitleCtl *ctl = (TitleCtl *)header; /* PS1-layout: the title controller record */
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (ctl->sub) {
    case 0:
        if (func_80042238((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 0;
            ctl->sub++;
        }
        break;
    case 1:
        if ((D_80098A72 == 0) && (D_80098788 == 0)) {
            func_8001F580(0xC0, 1, 1);
            func_8005D7C0();
            ctl->f0A = 0x80;
            ctl->sub++;
        }
        break;
    case 2:
        if (Cd_is_busy() == 0) {
            Cd_enqueue_4_id(0x2000001F);
            ctl->sub++;
        }
        break;
    case 3:
        if (func_8001D878() != 0) {
            func_8001E6C0(0, 0, 0);
            D_800BC7F0 = PS1_A(D_80130674);
            ctl->cb = PS1_A(D_80131270);
            ctl->f0C = 0;
            pl->kind = 3;
            pl->f09 = 1;
            pl->savedPos.x = 0x80;
            pl->savedPos.y = -1;
            pl->savedPos.z = 0x580;
            pl->savedFix.x = 0x800000;
            pl->savedFix.y = 0xFFFF0000;
            pl->savedFix.z = 0x05800000;
            pl->savedRot.y = 0x800;
            pl->savedRot.x = 0;
            pl->savedRot.z = 0;
            pl->f448 = 0x30;
            pl->f170 = 0;
            pl->fBD |= 0x10;
            Stg_sequence_pair_select_first(0);
            Stg_sequence_pair_select_second(0);
            func_8001EC0C();
            func_8001F070();
            ctl->sub++;
        }
        break;
    case 4:
        func_80017C30(6);
        Stg_sequence_pair_step();
        func_8001EC0C();
        func_8001F070();
        ctl->state = 1;
        ctl->sub = 0;
        ctl->f06 = 0;
        ctl->pad7 = 0;
        break;
    }
    if (func_8001DE84() != 0) {
        ctl->f0A |= 1;
    }
}

/* A step of the title controller (called as StgRec * from the table D_80130514; the TitleCtl view): sub 1 runs the callback
 * (second word of the cb record); sub 0 and 2 run it too, and sub 2 with f08 0xFF goes straight to state 2. Once the flag byte
 * f0A has mask 0x01 set and mask 0x80 clear after a callback, func_80017C30 plays 8 and state becomes 2 (sub 0). Sets f0A mask 0x01
 * when func_8001DE84 reports an input; ends with Stg_sequence_pair_step, func_8001EC0C and func_8001F070. */
void func_80105488(StgRec *h) {
    TitleCtl *ctl = (TitleCtl *)h; /* PS1-layout: the title controller record */
    u8 flags; /* a u8 local: as a u32 or an s32, 10 differing lines, size 272 -> 264 B (formlint) */

    switch (ctl->sub) {
    case 1:
        PS1_FN(StgFn, PS1_P(u32, ctl->cb)[1])((StgRec *)ctl);
        break;
    case 2:
        if (ctl->f08 == 0xFF) {
            ctl->state = 2;
            ctl->sub = 0;
            break;
        }
        /* fall through */
    case 0:
        /* the callback word is read in both arms: cached in a local, 9 differing lines, size 272 -> 264 B (formlint) */
        PS1_FN(StgFn, PS1_P(u32, ctl->cb)[1])((StgRec *)ctl);
        flags = ctl->f0A;
        if (!(flags & 0x80) && (flags & 1)) {
            func_80017C30(8);
            ctl->state = 2;
            ctl->sub = 0;
        }
        break;
    }
    if (func_8001DE84() != 0) {
        ctl->f0A |= 1;
    }
    Stg_sequence_pair_step();
    func_8001EC0C();
    func_8001F070();
}

extern s8 D_800B525C;
extern s8 D_800B5318;
extern s8 D_800B5319;
extern s16 D_800AD144[];

/* Two-step handler on f05. Step 0 waits for D_80098A72 to be 0, then takes hold of the player (func_80042314 on D_800B51B0), clears the
 * bytes D_800B525C, D_800B5318 and D_800B5319, sets D_800A395C to 1 and D_800AD144 to 0x7F, calls func_8002EE90(0x156, 0x80),
 * func_8003697C, func_80039820 and Cd_enqueue_2(0, 1, 0), and goes to step 1. Step 1 stores values into the D_800C3560..D_800C3571 bytes
 * (D_800C356C = 2, D_800C356E = 0x1B, D_800C356F = 1, D_800C3570 and D_800C3571 = 0xFF; the s16 globals D_800C3560, D_800C3562,
 * D_800C3564 and D_800C356A and the byte D_800C356D are cleared to 0; the bytes 0x800C3566..0x800C3569 are not stored here and stay
 * unspecified), calls func_8001D974 and clears f00. What those D_800C35xx bytes hold, and what the event is in the stage, was not
 * seen. */
void func_80105598(StgRec *event) {
    switch (event->f05) {
    case 0:
        if (D_80098A72 == 0) {
            func_8002EE90(0x156, 0x80);
            func_80042314(D_800B51B0);
            D_800B525C = 0;
            D_800B5318 = 0;
            D_800B5319 = 0;
            func_8003697C();
            D_800A395C = 1;
            func_80039820();
            Cd_enqueue_2(0, 1, 0);
            D_800AD144[0] = 0x7F;
            event->f05 = event->f05 + 1;
        }
        break;
    case 1:
        D_800C356C = 2;
        D_800C356E = 0x1B;
        D_800C356F = 1;
        D_800C3560 = 0;
        D_800C3562 = 0;
        D_800C3564 = 0;
        D_800C356A = 0;
        D_800C356D = 0;
        D_800C3571 = 0xFF;
        D_800C3570 = 0xFF;
        func_8001D974();
        event->f00 = 0;
        break;
    }
}

/* Stage-object handler (table caller not visible in C), two-step sequence on f06:
 * step 0 waits for D_80098A72 to be 0, then clears bit 7 of state and goes to step 1;
 * step 1 calls Stg_sequence_pair_select_first(0xD) when f10 is 0x5A and, once f10 reaches 0x78, calls
 * func_8001EAE8(D_80130520) and func_8001F158() and resets f06 to 0. */
void func_801056D4(StgRec *rec) {
    switch (rec->f06) {
    case 0:
        if (D_80098A72 == 0) {
            rec->state &= 0x7F;
            rec->f06++;
        }
        break;
    case 1:
        if (rec->f10 == 0x5A) {
            Stg_sequence_pair_select_first(0xD);
        }
        if (rec->f10 >= 0x78) {
            func_8001EAE8(D_80130520);
            rec->f06 = 0;
            func_8001F158();
        }
        break;
    }
}

/* Empty handler; its arguments are unused and it makes no calls.
 * The owning object is unidentified. */
void func_8010578C(StgRec *unused) {}

/* Empty handler; its arguments are unused and it makes no calls.
 * The owning object is unidentified. */
void func_80105794(StgRec *unused) {}

/* At age zero, clears mask 0x02 in the player and linked flag byte,
 * calls func_8001EAE8 and initializes shared event values. Draws fade mode 3
 * on every call; the event identity is unknown. */
void func_8010579C(StgRec *rec) {
    s32 mask;
    u8 *linked_flags;

    mask = ~2;
    if (rec->f10 == 0) {
        ((PL_WORK *)D_800B51B0)->f00 &= mask;
        linked_flags = PS1_P(u8, rec->f24);
        *linked_flags &= mask;
        func_8001EAE8(D_80130534);
        D_800BBB38 = 3;
        func_80106F38(0xD);
    }
    func_80107110(3);
}

/* At age zero, clears the linked flag mask 0x02, sends nine entries to
 * func_8001EAE8 and resets the fade counter. Runs fade mode 0 until complete,
 * then mode 1; the owning event is unknown. */
void func_80105818(StgRec *rec) {
    s8 next_index;
    s8 entry_index; /* NEEDED (formlint): local entry_index: s8 -> s32: 14 differing lines, size 224 -> 212 B. */

    if (rec->f10 == 0) {
        *PS1_P(u8, rec->f28) &= 0xFD;
        entry_index = 2;
        do {
            func_8001EAE8(D_80130520 + (entry_index * 0x14));
            next_index = entry_index + 1;
            entry_index = next_index;
        } while (next_index < 0xB);
        D_80139734 = 0;
        rec->f06 = 0;
    }
    if (rec->f06 == 0) {
        if (func_80107110(0) != 0) {
            rec->f06 = rec->f06 + 1;
        }
    } else {
        func_80107110(1);
    }
}

/* Draws fade mode 1 through func_80107110. The record is unused;
 * the owning event is unknown. */
void func_801058F8(StgRec *unused) {
    func_80107110(0x1);
}

/* At age zero, clears mask 0x02 in nine linked flag bytes, clears
 * D_800BBB38 and starts the entry and event helpers. The event is unknown. */
void func_80105918(StgRec *rec) {
    s8 i; /* asm: `sll v0,a1,24; sra v0,v0,24` narrows the counter (a1/v0) that an addiu steps */
    u8 *base;
    s32 mask;

    base = (u8 *)rec;
    if (rec->f10 == 0) {
        i = 2;
        mask = -3;
        do {
            *PS1_P(u8, *(u32 *)(base + 0x24 + 4 * i)) &= mask; /* PS1-layout */
            i++;
        } while (i < 0xB);
        D_800BBB38 = 0;
        func_8001EAE8(D_801305FC);
        func_80106F38(0xC);
    }
}

/* At age zero, clears mask 0x02 in the byte addressed at +0x50, sets
 * that mask in the player and f24 target, and calls func_80106F38(0xF).
 * The owning event is unknown. */
void func_8010599C(StgRec *rec) {
    if (rec->f10 == 0) {
        *PS1_P(u8, *(u32 *)((u8 *)rec + 0x50)) &= 0xFD; /* PS1-layout: a word over f50 and pad52 */
        ((PL_WORK *)D_800B51B0)->f00 |= 2;
        *PS1_P(u8, rec->f24) |= 2;
        func_80106F38(0xF);
    }
}

/* Initializes saved player and linked-record placement at age zero.
 * Later age milestones change the player field f448 and select the two
 * sequences; the event identity is unknown. */
void func_80105A10(StgRec *rec) {
    PL_WORK *pl;
    StgRec *obj;

    switch (rec->f10) {
    case 0:
        pl = (PL_WORK *)D_800B51B0;
        pl->kind = 3;
        pl->f09 = 1;
        ((PL_WORK *)D_800B51B0)->savedPos.x = 0x80; /* store order kept for the match: the 0x80 and 0x800000 constants are loaded at the first use */
        ((PL_WORK *)D_800B51B0)->savedPos.y = -1;
        ((PL_WORK *)D_800B51B0)->savedPos.z = 0x6C0;
        ((PL_WORK *)D_800B51B0)->savedFix.x = 0x800000;
        ((PL_WORK *)D_800B51B0)->savedFix.y = -0x10000;
        ((PL_WORK *)D_800B51B0)->savedFix.z = 0x06C00000;
        ((PL_WORK *)D_800B51B0)->savedRot.x = 0;
        ((PL_WORK *)D_800B51B0)->savedRot.y = 0x800;
        ((PL_WORK *)D_800B51B0)->savedRot.z = 0;
        pl->fBD |= 0x10;
        Stg_sequence_pair_select_first(0);
        Stg_sequence_pair_select_second(1);
        obj = PS1_P(StgRec, rec->f24);
        obj->pos.y = 8;
        obj->pos.z = 0x740;
        obj->f20 = 0x80000;
        obj->f24 = 0x07400000;
        obj->pos.x = 0x80;
        obj->f1C = 0x800000;
        obj->f58 = 0;
        obj->f54 = 0;
        obj->f56 = 0xCE0;
        break;
    case 10:
        ((PL_WORK *)D_800B51B0)->f448 = 0x80;
        Stg_sequence_pair_select_first(1);
        Stg_sequence_pair_select_second(0xB);
        break;
    case 30:
        ((PL_WORK *)D_800B51B0)->f448 = 0x81;
        Stg_sequence_pair_select_second(0xB);
        break;
    case 25:
        Stg_sequence_pair_select_second(1);
        break;
    case 60:
        Stg_sequence_pair_select_second(1);
        break;
    }
}

/* Empty handler; its arguments are unused and it makes no calls.
 * The owning object is unidentified. */
void func_80105BA8(StgRec *unused) {}

/* At age zero, clears mask 0x02 in the player flag byte.
 * The owning event is unknown. */
void func_80105BB0(StgRec *rec) {
    if (rec->f10 == 0) {
        ((PL_WORK *)D_800B51B0)->f00 &= 0xFD;
    }
}

/* At age zero, sets mask 0x02 in the player flag byte.
 * The owning event is unknown. */
void func_80105BE0(StgRec *rec) {
    if (rec->f10 == 0) {
        ((PL_WORK *)D_800B51B0)->f00 |= 2;
    }
}

/* At selected ages, changes the player field f448 and selects one
 * or both shared sequences. The owning event is unknown. */
void func_80105C10(StgRec *rec) {
    switch (rec->f10) {
    case 0x0:
        Stg_sequence_pair_select_first(0);
        Stg_sequence_pair_select_second(0);
        ((PL_WORK *)D_800B51B0)->f448 = 0x82;
        break;
    case 0x32:
        ((PL_WORK *)D_800B51B0)->f448 = 0x83;
        Stg_sequence_pair_select_first(0xE);
        Stg_sequence_pair_select_second(0xC);
        break;
    case 0x15E:
    case 0xBE:
        Stg_sequence_pair_select_first(0xF);
        break;
    case 0x1F4:
        ((PL_WORK *)D_800B51B0)->f448 = 0x84;
        Stg_sequence_pair_select_first(3);
        Stg_sequence_pair_select_second(0xD);
        break;
    case 0x208:
        Stg_sequence_pair_select_second(0xD);
        break;
    case 0x1FE:
    case 0x21E:
        Stg_sequence_pair_select_second(3);
        break;
    }
}

/* At ages 0x32 and 0x78, sets D_800B55F8 and selects both shared
 * sequences. The owning event is unknown. */
void func_80105D30(StgRec *rec) {
    switch (rec->f10) {                            /* irregular */
    case 0x32:
        D_800B55F8 = 0x85;
        Stg_sequence_pair_select_first(0x16);
        Stg_sequence_pair_select_second(0xE);
        return;
    case 0x78:
        D_800B55F8 = 0x86;
        Stg_sequence_pair_select_first(0x17);
        Stg_sequence_pair_select_second(0x14);
        return;
    }
}

/* At age zero, passes D_80130610 to func_8001EAE8.
 * The owning event is unknown. */
void func_80105DA0(StgRec *rec) {
    if (rec->f10 == 0) {
        func_8001EAE8(D_80130610);
    }
}

/* A stage-event step. On its first tick (f10 == 0) it sets D_800B55F8 = 0x30 and D_800BBB38 = 3, clears bit 1 of the player's
 * f00 and of the flag byte whose address is at +0x54, sets bit 1 of the byte at f28 and calls func_80106F38(0xD). Every tick
 * runs func_80107110(3). Which event this is, is not known. */
#ifdef NON_MATCHING
/* FUNCTIONAL: the PS1 build is INCLUDE_ASM. This body is byte-identical, but it reads the +0x54 word through a cast over the
 * s16 f54/f56 pair, which the 11-03 ruling refuses; typing the field means a union over thousands of halfword users
 * (review m7-lockmask1 r1). Equivalence proof: byte-identical at bafd29120; no functest. */
void func_80105DD8(StgRec *rec) {
    PL_WORK *pl;
    /* The asm holds ~2 in its own register for both masked stores; `const` folds it back to andi (user ruling 2026-11-03,
     * lock_clear mask local). */
    s32 lock_clear = ~2;

    if (rec->f10 == 0) {
        pl = (PL_WORK *)D_800B51B0;
        D_800B55F8 = 0x30;
        pl->f00 &= lock_clear;
        *PS1_P(u8, *(u32 *)((u8 *)rec + 0x54)) &= lock_clear; /* PS1-layout: a word over f54 and f56 */
        *PS1_P(u8, rec->f28) |= 2;
        D_800BBB38 = 3;
        func_80106F38(0xD);
    }
    func_80107110(3);
}
#else
INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80105278", func_80105DD8);
#endif

/* At age zero, sets mask 0x02 in nine linked bytes and resets the
 * fade counter and phase. Runs fade mode 2 until completion advances f06;
 * the owning event is unknown. */
void func_80105E70(StgRec *rec) {
    s8 next_index;
    s8 link_index; /* NEEDED (formlint): local link_index: s8 -> s32: 17 differing lines, size 168 -> 164 B. */
    u8 *linked_flags;

    if (rec->f10 == 0) {
        link_index = 2;
        do {
            linked_flags = PS1_P(u8, *(u32 *)((u8 *)rec + 0x24 + 4 * link_index)); /* PS1-layout */
            next_index = link_index + 1;
            link_index = next_index;
            *linked_flags |= 2;
        } while (next_index < 0xB);
        D_80139734 = 0;
        rec->f06 = 0;
    }
    if ((rec->f06 == 0) && (func_80107110(2) != 0)) {
        rec->f06 = rec->f06 + 1;
    }
}

/* At age zero, resets the fade counter and phase. Runs fade mode 2
 * until completion advances f06; the owning event is unknown. */
void func_80105F18(StgRec *rec) {
    if (rec->f10 == 0) {
        D_80139734 = 0;
        rec->f06 = 0U;
    }
    if ((rec->f06 == 0) && (func_80107110(2) != 0)) {
        rec->f06 = rec->f06 + 1;
    }
}

/* At age zero, clears mask 0x02 in ten linked flag bytes, sets it
 * in the byte addressed at +0x50, clears D_800BBB38 and starts event 0xC
 * through func_80106F38. The owning event is unknown. */
void func_80105F88(StgRec *rec) {
    s8 i; /* narrow on purpose: widening it changes 18 lines and shrinks the function from 136 to 120 bytes; asm: `sll v0,a1,24; sra v0,v0,24` narrows the counter (a1/v0) that an addiu steps */
    u8 *base;
    u8 *p;
    s32 mask; /* the -3 held in a register: the plain `&= ~2` compiles to andi 0xFD (5 lines differ) */

    base = (u8 *)rec;
    if (rec->f10 == 0) {
        i = 1;
        mask = -3;
        do {
            *PS1_P(u8, *(u32 *)(base + 0x24 + 4 * i)) &= mask; /* PS1-layout */
            i++;
        } while (i < 0xB);
        D_800BBB38 = 0;
        p = PS1_P(u8, *(u32 *)(base + 0x50)); /* PS1-layout */
        *p |= 2;
        func_80106F38(0xC);
    }
}

/* Empty handler; its arguments are unused and it makes no calls.
 * The owning object is unidentified. */
void func_80106010(StgRec *unused) {}

/* Releases linked records and initializes a replacement through
 * func_8001EAE8 at age zero. Moves its +0x48 word on later calls and advances
 * CD requests by age and readiness; the owning event is unknown. */
void func_80106018(StgRec *rec) {
    s8 i; /* asm: `sll v0,v0,24; sra v0,v0,24` narrows the counter (v0/v0) that an addiu steps */

    if (rec->f10 == 0) {
        func_80031824(PS1_P(u8, rec->f24));
        func_80031A4C(PS1_P(u8, rec->f28));
        func_80031824(PS1_P(u8, rec->f2C));
        func_80031824(PS1_P(u8, rec->f30));
        i = 4;
        do {
            func_800318D8(PS1_P(u8, *(u32 *)((u8 *)rec + 0x24 + 4 * i))); /* PS1-layout */
            i++;
        } while (i < 10);
        i = 0;
        func_80031824(PS1_P(u8, *(u32 *)((u8 *)rec + 0x4C))); /* PS1-layout */
        func_80031824(PS1_P(u8, *(u32 *)((u8 *)rec + 0x50))); /* PS1-layout */
        func_80031824(PS1_P(u8, *(u32 *)((u8 *)rec + 0x54))); /* PS1-layout */
        do {
            *(u32 *)((u8 *)rec + 0x24 + 4 * i) = 0; /* PS1-layout */
            i++;
        } while (i < 13);
        func_8001EAE8(D_80130624);
        PS1_P(StgRec, rec->f24)->f09 = 2;
        *(u32 *)&PS1_P(StgRec, rec->f24)->f48 = 0x500; /* PS1-layout */
        D_800BBB00 = 3;
        D_800BBB0C = 0;
        D_800BBB0E = 0;
        D_800BBB04 = 0;
        D_800BBB08 = 0;
        Cd_enqueue_2(0, 1, 0);
        rec->f06 = 0;
        rec->state |= 0x80;
        func_80106F38(0xE);
    } else {
        *(s32 *)&PS1_P(StgRec, rec->f24)->f48 -= 8; /* PS1-layout */
    }
    switch (rec->f06) {
    case 0:
        if (rec->f10 == 0xA) {
            Cd_enqueue_6(0xC1);
            rec->f05 = 1;
            rec->f06++;
        }
        return;
    case 1:
        if (Cd_is_busy() != 0) {
            return;
        }
        rec->f06++;
        return;
    case 2:
        if (rec->f10 >= 0xA0) {
            Cd_enqueue_4_id(0x20000021);
            rec->f06++;
        }
        break;
    case 3:
        if (func_8001D878() != 0) {
            rec->f05 = 2;
            rec->f06 = 0;
            func_8001F158();
        }
        break;
    }
}

extern u8 D_80130638[0x14]; /* a 0x14-byte spawn record */

/* Event handler on f10: at 1, clears mask 0x80 of state, passes f24 to func_80031A4C,
 * sets the player's kind, saved position/rotation and flag masks, selects sequence pair 4
 * and calls func_8001EAE8 and func_80106F38(0xF). Cases 0x2D, 0x37 and 0x78 each make
 * one Stg_sequence_pair_select_first/second call. */
void func_80106278(StgRec *rec) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (rec->f10) {
    case 1:
        rec->state &= 0x7F;
        func_80031A4C(PS1_P(u8, rec->f24));
        pl->kind = 3;
        pl->f09 = 1;
        pl->savedPos.x = 0x80;
        pl->savedPos.y = -1;
        pl->savedPos.z = 0x640;
        pl->savedFix.x = 0x800000;
        pl->savedFix.y = -0x10000;
        D_800BBB00 = 0;
        pl->savedFix.z = 0x06400000;
        pl->savedRot.x = 0;
        pl->savedRot.y = 0;
        pl->savedRot.z = 0;
        pl->f00 |= 2;
        pl->fBD |= 0x10;
        Stg_sequence_pair_select_first(4);
        Stg_sequence_pair_select_second(4);
        pl->f448 = 0x87;
        func_8001EAE8(D_80130638);
        func_80106F38(0xF);
        break;
    case 0x2D:
        Stg_sequence_pair_select_second(0xF);
        break;
    case 0x37:
        Stg_sequence_pair_select_second(4);
        break;
    case 0x78:
        Stg_sequence_pair_select_first(0x10);
        break;
    }
}

/* Selects shared sequences and writes D_800B55F8 at selected ages.
 * The owning event is unknown. */
void func_80106400(StgRec *rec) {
    s32 sequence_index;

    switch (rec->f10) {                            /* irregular */
    case 0x0:
        Stg_sequence_pair_select_first(4);
        sequence_index = 4;
        break;
    case 0x1E:
        Stg_sequence_pair_select_first(0x10);
        return;
    case 0x2D:
        sequence_index = 0xF;
        break;
    case 0x46:
        D_800B55F8 = 0x88;
        return;
    case 0x5F:
        sequence_index = 4;
        break;
    default:
        return;
    }
    Stg_sequence_pair_select_second(sequence_index);
}

/* At age zero, clears mask 0x02 in the player flag byte.
 * The owning event is unknown. */
void func_801064A8(StgRec *rec) {
    if (rec->f10 == 0) {
        ((PL_WORK *)D_800B51B0)->f00 &= 0xFD;
    }
}

/* Sets the player flag mask 0x02 at age zero; selected ages choose
 * shared sequences and write D_800B55F8. The owning event is unknown. */
void func_801064D8(StgRec *rec) {
    s32 sequence_index;
    PL_WORK *player;

    player = (PL_WORK *)D_800B51B0;
    switch (rec->f10) {
    case 0x0:
        player->f00 |= 2;
        Stg_sequence_pair_select_first(4);
        sequence_index = 4;
        break;
    case 0x136:
    case 0x1EA:
    case 0x78:
        Stg_sequence_pair_select_first(0x10);
        return;
    case 0x262:
        D_800B55F8 = 0x89;
        Stg_sequence_pair_select_first(0x11);
        sequence_index = 0x10;
        break;
    default:
        return;
    }
    Stg_sequence_pair_select_second(sequence_index);
}

/* At ages 0, 15 and 20, selects shared sequences; age 15 also writes
 * D_800B55F8. The owning event is unknown. */
void func_8010658C(StgRec *rec) {
    switch (rec->f10) {
    case 0:
        Stg_sequence_pair_select_first(5);
        Stg_sequence_pair_select_second(5);
        return;
    case 15:
        D_800B55F8 = 0x8A;
        Stg_sequence_pair_select_first(0x12);
        return;
    case 20:
        Stg_sequence_pair_select_first(0xC);
        Stg_sequence_pair_select_second(6);
        return;
    }
}

/* Empty handler; its arguments are unused and it makes no calls.
 * The owning object is unidentified. */
void func_80106620(StgRec *unused) {}

/* At age zero, clears mask 0x02 in the player and f24 target, passes
 * two entries to func_8001EAE8 and calls func_80106F38(0x10).
 * The owning event is unknown. */
void func_80106628(StgRec *rec) {
    u8 *linked_flags;
    s32 mask;

    mask = ~2;
    if (rec->f10 == 0) {
        ((PL_WORK *)D_800B51B0)->f00 &= mask;
        linked_flags = PS1_P(u8, rec->f24);
        *linked_flags &= mask;
        func_8001EAE8(&D_8013064C[0]);
        func_8001EAE8(&D_8013064C[0x14]);
        func_80106F38(0x10);
    }
}

#ifdef NON_MATCHING
/* Updates player and child placement on the cutscene age milestones.
 * Initializes their saved positions and rotation at age zero.
 * Calls the two track helpers and changes the player pose at later ages.
 * The child address is reloaded after the initial track calls. */
void func_801066A0(StgRec *record) {
    PL_WORK *player = (PL_WORK *)D_800B51B0;
    StgMove *child;

    switch (record->f10) {
    case 0:
        *PS1_P(u8, record->f28) &= ~2;
        *PS1_P(u8, record->f2C) &= ~2;
        player->kind = 3;
        player->f09 = 1;
        player->savedPos.z = 0x640;
        player->savedPos.x = 0x80;
        player->savedPos.y = -0xC1; /* PS1-layout: saved signed y halfword. */
        player->savedFix.x = 0x800000;
        player->savedFix.y = -0xC10000;
        player->savedFix.z = 0x06400000;
        player->savedRot.x = 0;
        player->savedRot.y = 0;
        player->savedRot.z = 0;
        player->f00 |= 2;
        player->fBD |= 0x10;
        Stg_sequence_pair_select_first(6);
        Stg_sequence_pair_select_second(7);
        player->f448 = 0x80;
        child = PS1_P(StgMove, record->f24);
        child->pos.z = 0x5C0;
        child->fix.z = 0x05C00000;
        child->pos.x = 0x80;
        child->pos.y = -0xC1;
        child->fix.x = 0x800000;
        child->fix.y = 0xFF3F0000;
        child->rot.z = 0;
        child->rot.x = 0;
        child->rot.y = 0x800;
        child->pad0[0] |= 2;
        func_80106F38(2);
        break;
    case 0xB4:
    case 0x46:
        Stg_sequence_pair_select_first(0x13);
        break;
    case 0xFA:
        player->f448 = 0x8B;
        break;
    case 0xFE:
        Stg_sequence_pair_select_first(7);
        break;
    case 0x104:
        Stg_sequence_pair_select_first(8);
        break;
    case 0x124:
        Stg_sequence_pair_select_second(0x11);
        break;
    case 0x13B:
        Stg_sequence_pair_select_second(7);
        break;
    case 0x14A:
        Stg_sequence_pair_select_first(0x14);
        Stg_sequence_pair_select_second(0x11);
        break;
    case 0x159:
        Stg_sequence_pair_select_second(7);
        break;
    case 0x168:
        Stg_sequence_pair_select_second(0x11);
        break;
    case 0x186:
        Stg_sequence_pair_select_second(7);
        break;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80105278", func_801066A0);
#endif

/* A stage-event step that acts only on its first tick (f10 == 0): it clears bit 1 of the player's f00 and of the flag byte at
 * f24, sets bit 1 of the bytes at f28 and f2C and calls func_80106F38(0x10). Which event this is, is not known. */
void func_8010693C(StgRec *rec) {
    PL_WORK *pl;
    /* The asm holds ~2 in its own register for both masked stores; `const` folds it back to andi (user ruling 2026-11-03,
     * lock_clear mask local). */
    s32 lock_clear = ~2;

    if (rec->f10 == 0) {
        pl = (PL_WORK *)D_800B51B0;
        pl->f00 &= lock_clear;
        *PS1_P(u8, rec->f24) &= lock_clear;
        *PS1_P(u8, rec->f28) |= 2;
        *PS1_P(u8, rec->f2C) |= 2;
        func_80106F38(0x10);
    }
}

/* A stage-event step keyed on the timer f10: at 0 it frees the two records at f28 and f2C (clearing both), sets bit 1 of the player's
 * flag byte, starts 6/8 through Stg_sequence_pair_select_first/Stg_sequence_pair_select_second, sets the player's f448 to 0x80, sets bit 1 of the byte at f24 and calls
 * func_80106F38(2); at 0x2D/0x4B and 0x3C/0x5F it starts 0x11 or 8 through Stg_sequence_pair_select_second, at 0x69 0x13 through Stg_sequence_pair_select_first. */
void func_801069CC(StgRec *rec) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (rec->f10) {
    case 0:
        func_8003187C(PS1_P(u8, rec->f28));
        func_80031824(PS1_P(u8, rec->f2C));
        rec->f28 = 0;
        rec->f2C = 0;
        pl->f00 |= 2;
        Stg_sequence_pair_select_first(6);
        Stg_sequence_pair_select_second(8);
        pl->f448 = 0x80;
        *PS1_P(u8, rec->f24) |= 2;
        func_80106F38(2);
        break;
    case 0x2D:
    case 0x4B:
        Stg_sequence_pair_select_second(0x11);
        break;
    case 0x3C:
    case 0x5F:
        Stg_sequence_pair_select_second(8);
        break;
    case 0x69:
        Stg_sequence_pair_select_first(0x13);
        break;
    }
}

/* At age 1, selects both shared sequences and sets player f448;
 * age 0x14 changes f448 again. The owning event is unknown. */
void func_80106AFC(StgRec *rec) {
    switch (rec->f10) {
    case 1:
        Stg_sequence_pair_select_first(9);
        Stg_sequence_pair_select_second(9);
        ((PL_WORK *)D_800B51B0)->f448 = 0x80;
        break;
    case 0x14:
        ((PL_WORK *)D_800B51B0)->f448 = 0x8C;
        break;
    }
}

/* At age zero, clears player flag mask 0x02 and initializes the
 * linked movement record position, rotation and flag mask 0x02.
 * The owning event is unknown. */
void func_80106B50(StgRec *rec) {
    StgMove *c;

    if (rec->f10 == 0) {
        ((PL_WORK *)D_800B51B0)->f00 &= ~2;
        c = PS1_P(StgMove, rec->f24);
        c->pos.y = -0xC1;
        c->pos.z = 0x620;
        c->fix.y = (s32)0xFF3F0000;
        c->fix.z = 0x06200000;
        c->pos.x = 0;
        c->fix.x = 0;
        c->rot.z = 0;
        c->rot.x = 0;
        c->rot.y = 0x800;
        c->pad0[0] |= 2;
    }
}

/* Initializes the saved player pose, then changes f448 and shared
 * sequences at selected ages. Once f06 is 1, moves the player saved position
 * and linked record along negative Z; the event identity is unknown. */
void func_80106BC8(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    StgMove *target;

    switch (obj->f10) {
    case 0:
        /* the stores keep the original's order (the match needs it): savedPos.y, .z, savedFix.y, savedPos.x, savedFix.x, .z */
        pl->kind = 3;
        pl->f09 = 1;
        pl->savedPos.y = -0xC1;
        pl->savedPos.z = 0x640;
        pl->savedFix.y = -0xC10000;
        pl->savedPos.x = 0;
        pl->savedFix.x = 0;
        pl->savedFix.z = 0x06400000;
        pl->savedRot.x = 0;
        pl->savedRot.y = 0;
        pl->savedRot.z = 0;
        pl->f00 |= 2;
        pl->fBD |= 0x10;
        obj->f06 = 0;
        break;
    case 0xB:
        pl->f448 = 0x8D;
        break;
    case 0x14:
        Stg_sequence_pair_select_first(0x14);
        Stg_sequence_pair_select_second(0x12);
        break;
    case 0x1E:
        Stg_sequence_pair_select_first(0xA);
        Stg_sequence_pair_select_second(0xA);
        break;
    case 0x3E:
        pl->f448 = 0x8E;
        break;
    case 0x50:
        Stg_sequence_pair_select_first(0x15);
        break;
    case 0x8C:
        Stg_sequence_pair_select_first(0x15);
        Stg_sequence_pair_select_second(0x13);
        break;
    case 0x98:
        Stg_sequence_pair_select_second(0xA);
        break;
    case 0xA4:
        Stg_sequence_pair_select_first(0xB);
        pl->f448 = 0x8F;
        break;
    case 0xA9:
        obj->f06 = 1;
        break;
    }
    if (obj->f06 == 1) {
        pl->savedPos.z -= 0x10;
        pl->savedFix.z = (u32)(s32)pl->savedPos.z << 16;
        target = PS1_P(StgMove, obj->f24);
        target->pos.z -= 0x10;
        target->fix.z = (u32)(s32)target->pos.z << 16;
    }
}

extern u16 D_801315A0[];

/* Moves the saved player and linked record along negative Z; a table
 * supplies the linked Y position. From age 0x5A, reduces D_800AD144[0]
 * toward zero; the owning event is unknown. */
void func_80106E1C(StgRec *rec) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    StgRec *obj = PS1_P(StgRec, rec->f24);

    if (rec->f10 == 2) {
        D_800B55F8 = 1;
    }
    if (rec->f10 == 0x5A) {
        func_80017C30(0xA);
        rec->state |= 0x80;
    }
    if (rec->f10 >= 0x5A) {
        s16 *p = D_800AD144; /* the original keeps the global's address in a register: read, store and clear all go through it; plain D_800AD144 reloads the address with lui at before each store */
        s16 v = *p; /* s16: an s32 local changes 19 lines and shrinks the function from 284 to 272 bytes */
        if (v > 0) {
            v -= 5;
            *p = v;
            if (v < 0) {
                *p = 0;
            }
        }
    }
    pl->savedPos.z -= 0x10;
    pl->savedFix.z = (u32)pl->savedPos.z << 16;
    obj->pos.y = D_801315A0[(rec->f10 - 2) & 0xF] - 0xC1;
    obj->f20 = (u32)obj->pos.y << 16;
    obj->pos.z -= 0x10;
    obj->f24 = (u32)obj->pos.z << 16;
}

extern u16 D_800B55EA; /* u16 here (lhu); the stage init in text_80103CB8.c stores -1 through an s16 view */

/* Called by event handlers to fill the D_800C3560 scene request fields.
 * Stores event_index and fixed control bytes at D_800C356C..D_800C3571,
 * and copies the halfwords D_800B55E8, D_800B55EA, D_800B55EC
 * and D_800B55F2 into the request. Makes no calls. */
void func_80106F38(s8 event_index) {
    D_800C356F = event_index;
    D_800C356C = -1;
    D_800C356E = 0x17;
    D_800C356D = 0;
    D_800C3571 = 0xFF;
    D_800C3570 = 0xFF;
    D_800C3560 = D_800B55E8;
    D_800C3562 = D_800B55EA;
    D_800C3564 = D_800B55EC;
    D_800C356A = D_800B55F2;
}

/* Selects the first SeqPair byte sequence by table index and clears
 * its cursor and two output bytes. Called by the title and event handlers. */
void Stg_sequence_pair_select_first(s32 sequence_index) {
    u32 *entry = &D_801314EC[sequence_index];

    D_80139724.f0A = 0;
    D_80139724.f09 = 0;
    D_80139724.f08 = 0;
    D_80139724.data0 = *entry;
}

/* Selects the second SeqPair byte sequence by table index and clears
 * its cursor and two output bytes. Called by the title and event handlers. */
void Stg_sequence_pair_select_second(s32 sequence_index) {
    u32 *entry = &D_8013154C[sequence_index];

    D_80139724.f0D = 0;
    D_80139724.f0C = 0;
    D_80139724.f0B = 0;
    D_80139724.data1 = *entry;
}

extern s8 D_800B5318;
extern s8 D_800B5319;

/* Steps both SeqPair cursors: next-byte marker 0x7E holds and 0x7F
 * wraps to zero. Copies each current byte to its pair outputs and the player
 * bytes D_800B5318 / D_800B5319; called by title-controller steps. */
void Stg_sequence_pair_step(void) {
    SeqPair *pair = &D_80139724;
    s8 next_byte; /* narrow: an s32 local changes 20 lines and shrinks the function from 228 to 224 bytes */
    s32 current_byte;

    /* pair->data0 is read twice, as the original does: caching it in a local changes 8 lines and shrinks the function from 228 to 224 bytes */
    next_byte = *PS1_P(s8, pair->f0A + pair->data0 + 1);
    if (next_byte != 0x7E) {
        if (next_byte == 0x7F) {
            pair->f0A = 0;
        } else {
            pair->f0A = pair->f0A + 1;
        }
    }
    pair->f09 = pair->f08 = *PS1_P(u8, pair->data0 + pair->f0A);
    /* pair->data1 read twice, as the original does: caching it changes 7 lines and shrinks the function from 228 to 224 bytes */
    next_byte = *PS1_P(s8, pair->f0D + pair->data1 + 1);
    if (next_byte != 0x7E) {
        if (next_byte == 0x7F) {
            pair->f0D = 0;
        } else {
            pair->f0D = pair->f0D + 1;
        }
    }
    current_byte = *PS1_P(u8, pair->data1 + pair->f0D);
    pair->f0B = current_byte;
    D_800B5318 = pair->f08;
    pair->f0C = current_byte;
    D_800B5319 = pair->f0B;
}

/* A full-screen fade: a TILE (0x140 x 0xF0, semi-transparent) and the DR_MODE after it, linked into the display buffer's ordering table. Mode 0 fades in to
 * grey 0x32 over 0x19 frames, 2 fades out, 1 and 3 hold a level, any other mode leaves the colour as it is; the result is 1 once a fade is over. */
s32 func_80107110(s32 mode) {
    TILE *tile;
    DR_MODE *dm;
    StgDB *db;
    s32 done;
    s32 level;

    tile = PS1_P(TILE, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
    setlen(tile, 3);
    tile->code = 0x60;
    tile->w = 0x140;
    tile->y0 = 0;
    tile->x0 = 0;
    tile->h = 0xF0;
    tile->code |= 2;
    done = 0;
    switch (mode) {
    case 0:
        if ((u8)D_80139734 < 0x19) {
            level = (u8)D_80139734 * 2;
        } else {
            done = 1;
            level = 0x32;
        }
        tile->b0 = level;
        tile->g0 = level;
        tile->r0 = level;
        if ((u8)D_80139734 < 0xFF) {
            D_80139734 = (u8)D_80139734 + 1;
        }
        break;
    case 1:
        tile->b0 = 0x32;
        tile->g0 = 0x32;
        tile->r0 = 0x32;
        break;
    case 2:
        if ((u8)D_80139734 < 0x19) {
            level = 0x32 - (u8)D_80139734 * 2;
            tile->b0 = level;
            tile->g0 = level;
            tile->r0 = level;
        } else {
            done = 1;
            tile->b0 = 0;
            tile->g0 = 0;
            tile->r0 = 0;
        }
        if ((u8)D_80139734 < 0xFF) {
            D_80139734 = (u8)D_80139734 + 1;
        }
        break;
    case 3:
        tile->b0 = 0x30;
        tile->g0 = 0x30;
        tile->r0 = 0x30;
        break;
    default:
        break;
    }
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) += 0x28;
    dm = PS1_P(DR_MODE, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
    if (mode != 3) {
        SetDrawMode(dm, 0, 0, 0x4F, 0);
    } else {
        SetDrawMode(dm, 0, 0, 0x2F, 0);
    }
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) += 0x28;
    db = PS1_P(StgDB, D_80098934[0]);
    addPrim(&db->ot, tile);
    addPrim(&db->ot, dm);
    return done;
}

extern u32 D_801315C0[];

/* Per-frame step of a stage object (an outer ObjCall handler; kind not shown): copies fAC to fAD, saves the previous position,
 * fixed-point position and rotation, sets f15E to 0x4210 and a random halfword at f32A, runs the state handler
 * D_801315C0[f08], restarts the animation when fAC changed or steps it, calls func_8002C8CC with 0x30 when f00 bit 1 is set,
 * and with f00 bit 0 and group flag 4 fires func_800341BC (0x50) from the group at +0x328. The group word +0x14 is cleared
 * every frame. */
void func_80107338(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    StgGrp328 *grp;
    obj->fAD = obj->fAC;
    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    obj->f15E = 0x4210;
    obj->f32A = rand();
    PS1_FN(StgFn, D_801315C0[obj->f08])(obj);
    grp = (StgGrp328 *)((u8 *)obj + 0x328); /* PS1-layout: the sub-record at +0x328, viewed as StgGrp328 */
    if (obj->fAD != *(u8 *)&obj->fAC) {
        func_800322A8((u8 *)obj, *(u8 *)&obj->fAC, 0);
    } else {
        func_80032488(obj);
    }
    if (obj->f00 & 2) {
        func_8002C8CC((u8 *)obj, 0x30, 0x200, 0);
    }
    if ((obj->f00 & 1) && (grp->f00 & 4)) {
        *(SVECTOR *)((u8 *)grp + 0xC) = obj->f180[0]; /* PS1-layout */
        func_800341BC((u8 *)grp + 0xC /* PS1-layout */, 0x50, 0, 0x8000, obj->f01, (u8 *)grp + 0x14 /* PS1-layout */, (u16)grp->f08 | 0x4880000, 0x800000, 0);
    }
    grp->f14 = 0;
}

/* Initializes the actor motion, group at +0x328, type-derived fields
 * and animation. Mask 0x40 selects the raised-position setup; otherwise
 * func_80048E6C supplies height. The actor identity is unknown. */
#ifdef NON_MATCHING
void func_801074DC(StgRec *rec) {
    StgGrp328 *group;
    s32 type_value;
    s32 height;

    rec->f54 = 0;
    rec->f58 = 0;
    *(u32 *)((u8 *)rec + 0x64) = 0; /* PS1-layout: f64 as u32 */
    ((StgMove *)rec)->ang.x = 0;
    ((StgMove *)rec)->ang.y = 0;
    rec->f00 |= 2;
    func_8002F9C4((u8 *)rec, 0);
    rec->f158 = 0x02000200;
    /* device: cast word store at +0x15C, refused 2026-11-04 */
    *(u32 *)((u8 *)rec + 0x15C) = 0x200; /* PS1-layout: a word over f15C and f15E, f15E is set below */
    group = (StgGrp328 *)((u8 *)rec + 0x328); /* PS1-layout: the sub-record at +0x328, viewed as StgGrp328 */
    if (rec->f03 & 0x20) {
        group->f00 = 0;
    } else {
        group->f00 = 0xE;
    }
    *(u32 *)((u8 *)group + 4) = 0; /* PS1-layout: a word over f04 and f06 */
    if (rec->f0C & 0x10) {
        group->f06 = 1;
    }
    *(u32 *)((u8 *)group + 8) = 0; /* PS1-layout: a word over f08 and f0A */
    group->f14 = 0;
    group->f18 = 0;
    /* NEEDED (formlint): reread rec->f02 x2 cached in a new local of the field's own type: 74 differing lines; reread group->f06 x2 cached in a new local of the field's own type: 78 differing lines, size 496 -> 500 B. */
    func_80036478((u8 *)group + 0x24 /* PS1-layout: the address of +0x24 of the sub-record at +0x328 passed to func_80036478 as a byte pointer */, PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[group->f06 * 16 + 0xF], -0x60);
    group->f34 = 0;
    group->f36 = 0;
    group->f38 = 4;
    group->f3A = rec->pos.w;
    group->f40 = 0;
    group->f44 = 0;
    group->f48 = 0;
    type_value = (PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[group->f06 * 16 + 8] << 4) * ((rec->f0F & 0x7F) + 1);
    rec->f10 = 0;
    rec->f78 = PS1_A(D_801315F8);
    rec->f6E = type_value;
    rec->fB0 = type_value;
    rec->fB2 = type_value;
    if (rec->f03 & 0x40) {
        rec->f08 = 1;
        rec->f09 = 8;
        ((StgStateHw *)rec)->state_f0B = 0; /* PS1-layout: the halfword over state and f0B */
        ((StgMove *)rec)->pos.y += 0x20;
        ((StgMove *)rec)->fix.y = ((u32)((StgMove *)rec)->pos.y) << 16;
        func_800322A8((u8 *)rec, 0xC, 0);
    } else {
        height = func_80048E6C((u8 *)rec);
        ((StgMove *)rec)->pos.y = height;
        ((StgMove *)rec)->fix.y = (u32)height << 16;
        rec->f08 = 1;
        rec->f09 = 0;
        ((StgStateHw *)rec)->state_f0B = 0; /* PS1-layout: a halfword over state and f0B */
        func_800322A8((u8 *)rec, 0, 0);
    }
    rec->f15E = 0x4210;
}
#else
INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80105278", func_801074DC);
#endif

/* Updates group flags, dispatches D_801315CC[f09] and handles
 * completion transitions and countdowns. A group flag triggers an effect,
 * record release and burst calls; the actor identity is unknown. */
void func_801076CC(StgRec *rec) {
    StgGrp328 *group = (StgGrp328 *)((u8 *)rec + 0x328); /* PS1-layout: the sub-record at +0x328, viewed as StgGrp328 */
    StgFx *fx;

    if (!(rec->f03 & 0x20) && func_8003648C((u8 *)rec + 0x34C, (u8 *)rec) != 0) { /* PS1-layout */
        rec->f328 |= 0x10;
    } else {
        group->f00 &= 0xFFEF;
    }
    if (group->f00 & 2) {
        func_8010927C(rec);
    }
    PS1_FN(StgFn, D_801315CC[rec->f09])(rec); /* NEEDED (formlint): reread rec->f09 x2 cached in a new local of the field's own type: 24 differing lines. */
    if (group->f00 & 1) {
        switch (rec->f09) {
        case 1:
            rec->f09 = rec->f0E;
            break;
        case 6:
            if (rec->f6E < 0x33) {
                rec->f09 = 5;
            } else if (group->f00 & 0x10) {
                rec->f09 = 9;
            } else {
                func_80109078(rec);
            }
            break;
        default:
            if (group->f00 & 0x10) {
                rec->f09 = 9;
            } else {
                func_80109078(rec);
            }
            break;
        }
        ((StgStateHw *)rec)->state_f0B = 0; /* PS1-layout: state and the byte after it */
        rec->f03 &= 0xBF;
        group->f00 &= 0xFFFE;
    }
    if (group->f34 != 0) {
        group->f34 -= 1;
    }
    if (group->f36 != 0) {
        group->f36 -= 1;
    }
    if ((s16)group->f0A != 0) {
        group->f0A -= 1;
    }
    if (group->f00 & 0x40) {
        group->f38 -= 1;
        if ((s16)group->f38 < 0) {
            fx = (StgFx *)func_80031618();
            group->f40 = PS1_A(fx);
            if (fx != 0) {
                fx->kind = 5;
                PS1_P(StgFx, group->f40)->f2 = 0x80; /* NEEDED (formlint): reread group->f40 x3 cached in a new local of the field's own type: 8 differing lines, size 612 -> 604 B. */
                PS1_P(StgFx, group->f40)->f3 = 0x41;
                PS1_P(StgFx, group->f40)->f38 = rec->pos;
            }
            func_80031824((u8 *)rec);
            func_80047228(rec, (u8 *)&rec->f180[0], group->f06);
            func_8001A050(0xA1, (StgPos *)&rec->f180[0]);
        }
    }
}

/* Passes the record to func_80031824 for release.
 * The owning object is unknown. */
void func_80107930(StgRec *header) {
    u8 *record = (u8 *)header;
    func_80031824(record);
}

/* Initializes a wait or scene/proximity test selected by mask 0x80.
 * Counts down the group timer or selects f09 = 3 when the checks allow it;
 * the actor identity is unknown. */
void func_80107950(StgRec *rec) {
    s32 test_result;
    /* u16 kept: widening `remaining` to u32/s32 gives 1 differing line (formlint) */
    u16 remaining;
    StgGrp328 *group;

    group = (StgGrp328 *)((u8 *)rec + 0x328); /* PS1-layout: the sub-record at +0x328, viewed as StgGrp328 */
    switch (rec->state) {
    case 0:
        rec->state = 1;
        if (rec->f03 & 0x80) {
            rec->state = 2;
        }
        rec->fAC = 0;
        rec->f32C = 0x1E;
        rec->f330 = 0;
        rec->f03 = (rec->f03 & 0x7F);
        /* fallthrough */
    case 1:
        remaining = group->f04 - 1;
        group->f04 = remaining;
        if ((s16)remaining < 0) {
            group->f00 |= 1;
            return;
        }
        return;
    case 2:
        rec->f328 |= 0x20;
        if (rec->f03 & 0x20) {
            test_result = Sce_flag_test((u32)(u16)rec->f362);
            goto block_15;
        }
        if ((u32)rec->f80 > 0x31FFFFU) {
            test_result = rec->f33C & PSX_TAG_ADDR_MASK;
block_15:
            if (test_result != 0) {
                goto block_16;
            }
        } else {
block_16:
            rec->f09 = 3;
            ((StgStateHw *)rec)->state_f0B = 0;
        }
        break;
    }
}

/* Initializes an eight-step turn toward the player, then updates
 * heading through func_80031BEC and sets group completion after the timer.
 * The actor identity is unknown. */
void func_80107A80(StgRec *rec) {
    StgGrp328 *s = (StgGrp328 *)((u8 *)rec + 0x328); /* PS1-layout: the sub-record at +0x328, viewed as StgGrp328 */
    s32 step;

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->fAC = 1;
        rec->f66 = (u32)(func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)D_800B51C4, rec->f56, 0x800) < 0 ? -func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)D_800B51C4, rec->f56, 0x800)
                                                                                      : func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)D_800B51C4, rec->f56, 0x800)) >> 3;
        s->f04 = 8;
        s->f08 = 0;
    case 1:
        s->f04 -= 1;
        if ((s16)(u16)s->f04 < 0) {
            s->f00 |= 1;
        }
        step = func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)D_800B51C4, rec->f56, rec->f66);
        s->f44 = step;
        rec->f56 = (rec->f56 + step) & 0xFFF;
        break;
    }
}

/* Turns and moves the record, queries collision and ground height,
 * and restores the previous pose on a large height change. Collision or
 * group flags select the next handler; the actor identity is unknown. */
void func_80107BAC(StgRec *rec) {
    u8 *group = (u8 *)rec + 0x328; /* PS1-layout */
    s32 height;

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->fAC = 1;
        *(s16 *)((u8 *)rec + 0x330) = 0; /* PS1-layout */
    case 1:
        if (rec->fA6 == 1) {
            func_8001A050(0xB0, &rec->pos);
        }
        rec->f56 = (rec->f56 + rec->f66) & 0xFFF;
        func_8002FEA4((u8 *)rec, 0x34, 0, 0);
        *(s32 *)(group + 0x48) = func_8004B414((u8 *)rec); /* PS1-layout */
        height = func_80048E6C((u8 *)rec);
        rec->pos.y = height;
        ((StgMove *)rec)->fix.y = (u32)height << 16;
        if (rec->pos.y - ((StgMove *)rec)->pos2.y >= 0 ? rec->pos.y - ((StgMove *)rec)->pos2.y >= 0x21 : ((StgMove *)rec)->pos2.y - rec->pos.y >= 0x21) {
            ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
            ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
            rec->f09 = 1;
            *(u16 *)((u8 *)rec + 0xA) = 0; /* PS1-layout; matching: the combined state/f0B halfword clear (two named byte clears change nine listing lines and grow the function by 8 bytes) */
            if (*(u16 *)group & 0x10) {
                rec->f0E = 4;
            } else {
                rec->f0E = 2;
            }
        } else if (*(s32 *)(group + 0x48) & 0xF00) { /* PS1-layout; the arms of the height jump above and of these bits are two copies of the same stores, as the asm has them (not merged into one tail) */
            rec->f09 = 1;
            *(u16 *)((u8 *)rec + 0xA) = 0; /* PS1-layout; matching: the combined state/f0B halfword clear (two named byte clears change nine listing lines and grow the function by 8 bytes) */
            if (*(u16 *)group & 0x10) {
                rec->f0E = 4;
            } else {
                rec->f0E = 2;
            }
        } else if (*(u16 *)group & 0x10) {
            *(u16 *)group |= 1;
        }
        break;
    }
}
