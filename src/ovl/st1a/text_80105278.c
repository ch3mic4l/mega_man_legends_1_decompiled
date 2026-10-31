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

void func_80105278(StgRec *h) {
    TitleCtl *arg0 = (TitleCtl *)h; /* PS1-layout: the title controller record */
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (arg0->sub) {
    case 0:
        if (func_80042238((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 0;
            arg0->sub++;
        }
        break;
    case 1:
        if ((D_80098A72 == 0) && (D_80098788 == 0)) {
            func_8001F580(0xC0, 1, 1);
            func_8005D7C0();
            arg0->f0A = 0x80;
            arg0->sub++;
        }
        break;
    case 2:
        if (Cd_is_busy() == 0) {
            Cd_enqueue_4_id(0x2000001F);
            arg0->sub++;
        }
        break;
    case 3:
        if (func_8001D878() != 0) {
            func_8001E6C0(0, 0, 0);
            D_800BC7F0 = PS1_A(D_80130674);
            arg0->cb = PS1_A(D_80131270);
            arg0->f0C = 0;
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
            func_80106FBC(0);
            func_80106FF4(0);
            func_8001EC0C();
            func_8001F070();
            arg0->sub++;
        }
        break;
    case 4:
        func_80017C30(6);
        func_8010702C();
        func_8001EC0C();
        func_8001F070();
        arg0->state = 1;
        arg0->sub = 0;
        arg0->f06 = 0;
        arg0->pad7 = 0;
        break;
    }
    if (func_8001DE84() != 0) {
        arg0->f0A |= 1;
    }
}

/* A step of the title controller (called as StgRec * from the table D_80130514; the TitleCtl view): sub 1 runs the callback
 * (second word of the cb record); sub 0 and 2 run it too, and sub 2 with f08 0xFF goes straight to state 2. Once the flag byte
 * f0A has bit 1 set and bit 0x80 clear after a callback, func_80017C30 plays 8 and state becomes 2 (sub 0). Sets f0A bit 1
 * when func_8001DE84 reports an input; ends with func_8010702C, func_8001EC0C and func_8001F070. */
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
    func_8010702C();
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
 * step 1 calls func_80106FBC(0xD) when f10 is 0x5A and, once f10 reaches 0x78, calls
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
            func_80106FBC(0xD);
        }
        if (rec->f10 >= 0x78) {
            func_8001EAE8(D_80130520);
            rec->f06 = 0;
            func_8001F158();
        }
        break;
    }
}

void func_8010578C(StgRec *arg0) {}

void func_80105794(StgRec *arg0) {}

void func_8010579C(StgRec *arg0) {
    s32 mask;
    u8 *temp_v1;

    mask = ~2;
    if (arg0->f10 == 0) {
        ((PL_WORK *)D_800B51B0)->f00 &= mask;
        temp_v1 = PS1_P(u8, arg0->f24);
        *temp_v1 &= mask;
        func_8001EAE8(D_80130534);
        D_800BBB38 = 3;
        func_80106F38(0xD);
    }
    func_80107110(3);
}

void func_80105818(StgRec *arg0) {
    s8 temp_v0;
    s8 var_s0;

    if (arg0->f10 == 0) {
        *PS1_P(u8, arg0->f28) &= 0xFD;
        var_s0 = 2;
        do {
            func_8001EAE8(D_80130520 + (var_s0 * 0x14));
            temp_v0 = var_s0 + 1;
            var_s0 = temp_v0;
        } while (temp_v0 < 0xB);
        D_80139734 = 0;
        arg0->f06 = 0;
    }
    if (arg0->f06 == 0) {
        if (func_80107110(0) != 0) {
            arg0->f06 = (u8)(arg0->f06 + 1);
        }
    } else {
        func_80107110(1);
    }
}

void func_801058F8(StgRec *h) {
    func_80107110(0x1);
}

void func_80105918(StgRec *arg0) {
    s8 i; /* asm: `sll v0,a1,24; sra v0,v0,24` narrows the counter (a1/v0) that an addiu steps */
    u8 *base;
    s32 mask;

    base = (u8 *)arg0;
    if (arg0->f10 == 0) {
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

void func_8010599C(StgRec *arg0) {
    if (arg0->f10 == 0) {
        *PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x50)) &= 0xFD; /* PS1-layout: a word over f50 and pad52 */
        ((PL_WORK *)D_800B51B0)->f00 |= 2;
        *PS1_P(u8, arg0->f24) |= 2;
        func_80106F38(0xF);
    }
}

void func_80105A10(StgRec *arg0) {
    PL_WORK *pl;
    StgRec *obj;

    switch (arg0->f10) {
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
        func_80106FBC(0);
        func_80106FF4(1);
        obj = PS1_P(StgRec, arg0->f24);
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
        func_80106FBC(1);
        func_80106FF4(0xB);
        break;
    case 30:
        ((PL_WORK *)D_800B51B0)->f448 = 0x81;
        func_80106FF4(0xB);
        break;
    case 25:
        func_80106FF4(1);
        break;
    case 60:
        func_80106FF4(1);
        break;
    }
}

void func_80105BA8(StgRec *arg0) {}

void func_80105BB0(StgRec *arg0) {
    if (arg0->f10 == 0) {
        ((PL_WORK *)D_800B51B0)->f00 &= 0xFD;
    }
}

void func_80105BE0(StgRec *arg0) {
    if (arg0->f10 == 0) {
        ((PL_WORK *)D_800B51B0)->f00 |= 2;
    }
}

void func_80105C10(StgRec *arg0) {
    switch (arg0->f10) {
    case 0x0:
        func_80106FBC(0);
        func_80106FF4(0);
        ((PL_WORK *)D_800B51B0)->f448 = 0x82;
        break;
    case 0x32:
        ((PL_WORK *)D_800B51B0)->f448 = 0x83;
        func_80106FBC(0xE);
        func_80106FF4(0xC);
        break;
    case 0x15E:
    case 0xBE:
        func_80106FBC(0xF);
        break;
    case 0x1F4:
        ((PL_WORK *)D_800B51B0)->f448 = 0x84;
        func_80106FBC(3);
        func_80106FF4(0xD);
        break;
    case 0x208:
        func_80106FF4(0xD);
        break;
    case 0x1FE:
    case 0x21E:
        func_80106FF4(3);
        break;
    }
}

void func_80105D30(StgRec *arg0) {
    switch (arg0->f10) {                            /* irregular */
    case 0x32:
        D_800B55F8 = 0x85;
        func_80106FBC(0x16);
        func_80106FF4(0xE);
        return;
    case 0x78:
        D_800B55F8 = 0x86;
        func_80106FBC(0x17);
        func_80106FF4(0x14);
        return;
    }
}

void func_80105DA0(StgRec *arg0) {
    if (arg0->f10 == 0) {
        func_8001EAE8(D_80130610);
    }
}

/* One-shot (f10 == 0): sets D_800B55F8 to 0x30 and D_800BBB38 to 3, clears bit 1 of the player's f00 and of the byte at the
 * address held at +0x54, sets bit 1 of the byte at the address in f28 and calls func_80106F38 with 0xD. Every call runs func_80107110(3). */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with the constant -3 parked in a local (D4) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_80105DD8(StgRec *rec) {
    PL_WORK *pl;
    s32 mask;

    if (rec->f10 == 0) {
        pl = (PL_WORK *)D_800B51B0;
        D_800B55F8 = 0x30;
        mask = -3;
        pl->f00 &= mask;
        *PS1_P(u8, *(u32 *)((u8 *)rec + 0x54)) &= mask; /* PS1-layout: a word over f54 and f56 */
        *PS1_P(u8, rec->f28) |= 2;
        D_800BBB38 = 3;
        func_80106F38(0xD);
    }
    func_80107110(3);
}
#else
INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80105278", func_80105DD8);
#endif

void func_80105E70(StgRec *arg0) {
    s8 temp_v0;
    s8 var_a1;
    u8 *temp_a0;

    if (arg0->f10 == 0) {
        var_a1 = 2;
        do {
            temp_a0 = PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x24 + 4 * var_a1)); /* PS1-layout */
            temp_v0 = var_a1 + 1;
            var_a1 = temp_v0;
            *temp_a0 |= 2;
        } while (temp_v0 < 0xB);
        D_80139734 = 0;
        arg0->f06 = 0;
    }
    if ((arg0->f06 == 0) && (func_80107110(2) != 0)) {
        arg0->f06 = arg0->f06 + 1;
    }
}

void func_80105F18(StgRec *arg0) {
    if (arg0->f10 == 0) {
        D_80139734 = 0;
        arg0->f06 = 0U;
    }
    if ((arg0->f06 == 0) && (func_80107110(2) != 0)) {
        arg0->f06 = (u8) (arg0->f06 + 1);
    }
}

void func_80105F88(StgRec *arg0) {
    s8 i; /* narrow on purpose: widening it changes 18 lines and shrinks the function from 136 to 120 bytes; asm: `sll v0,a1,24; sra v0,v0,24` narrows the counter (a1/v0) that an addiu steps */
    u8 *base;
    u8 *p;
    s32 mask; /* the -3 held in a register: the plain `&= ~2` compiles to andi 0xFD (5 lines differ) */

    base = (u8 *)arg0;
    if (arg0->f10 == 0) {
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

void func_80106010(StgRec *arg0) {}

void func_80106018(StgRec *arg0) {
    s8 i; /* asm: `sll v0,v0,24; sra v0,v0,24` narrows the counter (v0/v0) that an addiu steps */

    if (arg0->f10 == 0) {
        func_80031824(PS1_P(u8, arg0->f24));
        func_80031A4C(PS1_P(u8, arg0->f28));
        func_80031824(PS1_P(u8, arg0->f2C));
        func_80031824(PS1_P(u8, arg0->f30));
        i = 4;
        do {
            func_800318D8(PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x24 + 4 * i))); /* PS1-layout */
            i++;
        } while (i < 10);
        i = 0;
        func_80031824(PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x4C))); /* PS1-layout */
        func_80031824(PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x50))); /* PS1-layout */
        func_80031824(PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x54))); /* PS1-layout */
        do {
            *(u32 *)((u8 *)arg0 + 0x24 + 4 * i) = 0; /* PS1-layout */
            i++;
        } while (i < 13);
        func_8001EAE8(D_80130624);
        PS1_P(StgRec, arg0->f24)->f09 = 2;
        *(u32 *)&PS1_P(StgRec, arg0->f24)->f48 = 0x500; /* PS1-layout */
        D_800BBB00 = 3;
        D_800BBB0C = 0;
        D_800BBB0E = 0;
        D_800BBB04 = 0;
        D_800BBB08 = 0;
        Cd_enqueue_2(0, 1, 0);
        arg0->f06 = 0;
        arg0->state |= 0x80;
        func_80106F38(0xE);
    } else {
        *(s32 *)&PS1_P(StgRec, arg0->f24)->f48 -= 8; /* PS1-layout */
    }
    switch (arg0->f06) {
    case 0:
        if (arg0->f10 == 0xA) {
            Cd_enqueue_6(0xC1);
            arg0->f05 = 1;
            arg0->f06++;
        }
        return;
    case 1:
        if (Cd_is_busy() != 0) {
            return;
        }
        arg0->f06++;
        return;
    case 2:
        if (arg0->f10 >= 0xA0) {
            Cd_enqueue_4_id(0x20000021);
            arg0->f06++;
        }
        break;
    case 3:
        if (func_8001D878() != 0) {
            arg0->f05 = 2;
            arg0->f06 = 0;
            func_8001F158();
        }
        break;
    }
}

extern u8 D_80130638[0x14]; /* a 0x14-byte spawn record */

void func_80106278(StgRec *arg0) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (arg0->f10) {
    case 1:
        arg0->state &= 0x7F;
        func_80031A4C(PS1_P(u8, arg0->f24));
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
        func_80106FBC(4);
        func_80106FF4(4);
        pl->f448 = 0x87;
        func_8001EAE8(D_80130638);
        func_80106F38(0xF);
        break;
    case 0x2D:
        func_80106FF4(0xF);
        break;
    case 0x37:
        func_80106FF4(4);
        break;
    case 0x78:
        func_80106FBC(0x10);
        break;
    }
}

void func_80106400(StgRec *arg0) {
    s32 var_a0;

    switch (arg0->f10) {                            /* irregular */
    case 0x0:
        func_80106FBC(4);
        var_a0 = 4;
        break;
    case 0x1E:
        func_80106FBC(0x10);
        return;
    case 0x2D:
        var_a0 = 0xF;
        break;
    case 0x46:
        D_800B55F8 = 0x88;
        return;
    case 0x5F:
        var_a0 = 4;
        break;
    default:
        return;
    }
    func_80106FF4(var_a0);
}

void func_801064A8(StgRec *arg0) {
    if (arg0->f10 == 0) {
        ((PL_WORK *)D_800B51B0)->f00 &= 0xFD;
    }
}

void func_801064D8(StgRec *arg0) {
    s32 var_a0;
    PL_WORK *temp_a1;

    temp_a1 = (PL_WORK *)D_800B51B0;
    switch (arg0->f10) {
    case 0x0:
        temp_a1->f00 |= 2;
        func_80106FBC(4);
        var_a0 = 4;
        break;
    case 0x136:
    case 0x1EA:
    case 0x78:
        func_80106FBC(0x10);
        return;
    case 0x262:
        D_800B55F8 = 0x89;
        func_80106FBC(0x11);
        var_a0 = 0x10;
        break;
    default:
        return;
    }
    func_80106FF4(var_a0);
}

void func_8010658C(StgRec *arg0) {
    switch (arg0->f10) {
    case 0:
        func_80106FBC(5);
        func_80106FF4(5);
        return;
    case 15:
        D_800B55F8 = 0x8A;
        func_80106FBC(0x12);
        return;
    case 20:
        func_80106FBC(0xC);
        func_80106FF4(6);
        return;
    }
}

void func_80106620(StgRec *arg0) {}

void func_80106628(StgRec *arg0) {
    u8 *temp_v1;
    s32 mask;

    mask = ~2;
    if (arg0->f10 == 0) {
        ((PL_WORK *)D_800B51B0)->f00 &= mask;
        temp_v1 = PS1_P(u8, arg0->f24);
        *temp_v1 &= mask;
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
        func_80106FBC(6);
        func_80106FF4(7);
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
        func_80106FBC(0x13);
        break;
    case 0xFA:
        player->f448 = 0x8B;
        break;
    case 0xFE:
        func_80106FBC(7);
        break;
    case 0x104:
        func_80106FBC(8);
        break;
    case 0x124:
        func_80106FF4(0x11);
        break;
    case 0x13B:
        func_80106FF4(7);
        break;
    case 0x14A:
        func_80106FBC(0x14);
        func_80106FF4(0x11);
        break;
    case 0x159:
        func_80106FF4(7);
        break;
    case 0x168:
        func_80106FF4(0x11);
        break;
    case 0x186:
        func_80106FF4(7);
        break;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80105278", func_801066A0);
#endif

/* One-shot (f10 == 0): clears bit 1 of the player's f00 and of the byte at the address in f24, sets bit 1 of the bytes at the
 * addresses in f28 and f2C, and calls func_80106F38 with 0x10. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with the constant -3 parked in a local (D4) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_8010693C(StgRec *rec) {
    PL_WORK *pl;
    s32 mask; /* the -3 held in a register: the plain `&= ~2` changes 11 lines (andi 0xFD) */

    if (rec->f10 == 0) {
        pl = (PL_WORK *)D_800B51B0;
        mask = -3;
        pl->f00 &= mask;
        *PS1_P(u8, rec->f24) &= mask;
        *PS1_P(u8, rec->f28) |= 2;
        *PS1_P(u8, rec->f2C) |= 2;
        func_80106F38(0x10);
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80105278", func_8010693C);
#endif

/* A stage-event step keyed on the timer f10: at 0 it frees the two records at f28 and f2C (clearing both), sets bit 1 of the player's
 * flag byte, starts 6/8 through func_80106FBC/func_80106FF4, sets the player's f448 to 0x80, sets bit 1 of the byte at f24 and calls
 * func_80106F38(2); at 0x2D/0x4B and 0x3C/0x5F it starts 0x11 or 8 through func_80106FF4, at 0x69 0x13 through func_80106FBC. */
void func_801069CC(StgRec *rec) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (rec->f10) {
    case 0:
        func_8003187C(PS1_P(u8, rec->f28));
        func_80031824(PS1_P(u8, rec->f2C));
        rec->f28 = 0;
        rec->f2C = 0;
        pl->f00 |= 2;
        func_80106FBC(6);
        func_80106FF4(8);
        pl->f448 = 0x80;
        *PS1_P(u8, rec->f24) |= 2;
        func_80106F38(2);
        break;
    case 0x2D:
    case 0x4B:
        func_80106FF4(0x11);
        break;
    case 0x3C:
    case 0x5F:
        func_80106FF4(8);
        break;
    case 0x69:
        func_80106FBC(0x13);
        break;
    }
}

void func_80106AFC(StgRec *arg0) {
    switch (arg0->f10) {
    case 1:
        func_80106FBC(9);
        func_80106FF4(9);
        ((PL_WORK *)D_800B51B0)->f448 = 0x80;
        break;
    case 0x14:
        ((PL_WORK *)D_800B51B0)->f448 = 0x8C;
        break;
    }
}

void func_80106B50(StgRec *arg0) {
    StgMove *c;

    if (arg0->f10 == 0) {
        ((PL_WORK *)D_800B51B0)->f00 &= ~2;
        c = PS1_P(StgMove, arg0->f24);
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
        func_80106FBC(0x14);
        func_80106FF4(0x12);
        break;
    case 0x1E:
        func_80106FBC(0xA);
        func_80106FF4(0xA);
        break;
    case 0x3E:
        pl->f448 = 0x8E;
        break;
    case 0x50:
        func_80106FBC(0x15);
        break;
    case 0x8C:
        func_80106FBC(0x15);
        func_80106FF4(0x13);
        break;
    case 0x98:
        func_80106FF4(0xA);
        break;
    case 0xA4:
        func_80106FBC(0xB);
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

void func_80106E1C(StgRec *arg0) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    StgRec *obj = PS1_P(StgRec, arg0->f24);

    if (arg0->f10 == 2) {
        D_800B55F8 = 1;
    }
    if (arg0->f10 == 0x5A) {
        func_80017C30(0xA);
        arg0->state |= 0x80;
    }
    if (arg0->f10 >= 0x5A) {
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
    obj->pos.y = D_801315A0[(arg0->f10 - 2) & 0xF] - 0xC1;
    obj->f20 = (u32)obj->pos.y << 16;
    obj->pos.z -= 0x10;
    obj->f24 = (u32)obj->pos.z << 16;
}

extern u16 D_800B55EA; /* u16 here (lhu); the stage init in text_80103CB8.c stores -1 through an s16 view */

void func_80106F38(s8 arg0) {
    D_800C356F = arg0;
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

void func_80106FBC(s32 arg0) {
    u32 *p = &D_801314EC[arg0];

    D_80139724.f0A = 0;
    D_80139724.f09 = 0;
    D_80139724.f08 = 0;
    D_80139724.data0 = *p;
}

void func_80106FF4(s32 arg0) {
    u32 *p = &D_8013154C[arg0];

    D_80139724.f0D = 0;
    D_80139724.f0C = 0;
    D_80139724.f0B = 0;
    D_80139724.data1 = *p;
}

extern s8 D_800B5318;
extern s8 D_800B5319;

void func_8010702C(void) {
    SeqPair *q = &D_80139724;
    s8 b; /* narrow: an s32 local changes 20 lines and shrinks the function from 228 to 224 bytes */
    s32 v;

    /* q->data0 is read twice, as the original does: caching it in a local changes 8 lines and shrinks the function from 228 to 224 bytes */
    b = *PS1_P(s8, q->f0A + q->data0 + 1);
    if (b != 0x7E) {
        if (b == 0x7F) {
            q->f0A = 0;
        } else {
            q->f0A = q->f0A + 1;
        }
    }
    q->f09 = q->f08 = *PS1_P(u8, q->data0 + q->f0A);
    /* q->data1 read twice, as the original does: caching it changes 7 lines and shrinks the function from 228 to 224 bytes */
    b = *PS1_P(s8, q->f0D + q->data1 + 1);
    if (b != 0x7E) {
        if (b == 0x7F) {
            q->f0D = 0;
        } else {
            q->f0D = q->f0D + 1;
        }
    }
    v = *PS1_P(u8, q->data1 + q->f0D);
    q->f0B = v;
    D_800B5318 = q->f08;
    q->f0C = v;
    D_800B5319 = q->f0B;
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

void func_801074DC(StgRec *arg0) {
    StgGrp328 *s;
    s32 v;
    s32 y;

    arg0->f54 = 0;
    arg0->f58 = 0;
    *(u32 *)((u8 *)arg0 + 0x64) = 0; /* PS1-layout: f64 as u32 */
    ((StgMove *)arg0)->ang.x = 0;
    ((StgMove *)arg0)->ang.y = 0;
    arg0->f00 |= 2;
    func_8002F9C4((u8 *)arg0, 0);
    arg0->f158 = 0x02000200;
    *(u32 *)((u8 *)arg0 + 0x15C) = 0x200; /* PS1-layout: a word over f15C and f15E, f15E is set below */
    s = (StgGrp328 *)((u8 *)arg0 + 0x328); /* PS1-layout: the sub-record at +0x328, viewed as StgGrp328 */
    if (arg0->f03 & 0x20) {
        s->f00 = 0;
    } else {
        s->f00 = 0xE;
    }
    *(u32 *)((u8 *)s + 4) = 0; /* PS1-layout: a word over f04 and f06 */
    if (arg0->f0C & 0x10) {
        s->f06 = 1;
    }
    *(u32 *)((u8 *)s + 8) = 0; /* PS1-layout: a word over f08 and f0A */
    s->f14 = 0;
    s->f18 = 0;
    func_80036478((u8 *)s + 0x24 /* PS1-layout: the address of +0x24 of the sub-record at +0x328 passed to func_80036478 as a byte pointer */, PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[s->f06 * 16 + 0xF], -0x60);
    s->f34 = 0;
    s->f36 = 0;
    s->f38 = 4;
    s->f3A = (u16)arg0->pos.w;
    s->f40 = 0;
    s->f44 = 0;
    s->f48 = 0;
    v = (PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[s->f06 * 16 + 8] << 4) * ((arg0->f0F & 0x7F) + 1);
    arg0->f10 = 0;
    arg0->f78 = PS1_A(D_801315F8);
    arg0->f6E = v;
    arg0->fB0 = v;
    arg0->fB2 = v;
    if (arg0->f03 & 0x40) {
        arg0->f08 = 1;
        arg0->f09 = 8;
        ((StgStateHw *)arg0)->state_f0B = 0; /* PS1-layout: the halfword over state and f0B */
        ((StgMove *)arg0)->pos.y += 0x20;
        ((StgMove *)arg0)->fix.y = ((u32)((StgMove *)arg0)->pos.y) << 16;
        func_800322A8((u8 *)arg0, 0xC, 0);
    } else {
        y = func_80048E6C((u8 *)arg0);
        ((StgMove *)arg0)->pos.y = y;
        ((StgMove *)arg0)->fix.y = (u32)y << 16;
        arg0->f08 = 1;
        arg0->f09 = 0;
        ((StgStateHw *)arg0)->state_f0B = 0; /* PS1-layout: a halfword over state and f0B */
        func_800322A8((u8 *)arg0, 0, 0);
    }
    arg0->f15E = 0x4210;
}

void func_801076CC(StgRec *arg0) {
    StgGrp328 *s = (StgGrp328 *)((u8 *)arg0 + 0x328); /* PS1-layout: the sub-record at +0x328, viewed as StgGrp328 */
    StgFx *fx;

    if (!(arg0->f03 & 0x20) && func_8003648C((u8 *)arg0 + 0x34C, (u8 *)arg0) != 0) { /* PS1-layout */
        arg0->f328 |= 0x10;
    } else {
        s->f00 &= 0xFFEF;
    }
    if (s->f00 & 2) {
        func_8010927C(arg0);
    }
    PS1_FN(StgFn, D_801315CC[arg0->f09])(arg0);
    if (s->f00 & 1) {
        switch (arg0->f09) {
        case 1:
            arg0->f09 = arg0->f0E;
            break;
        case 6:
            if (arg0->f6E < 0x33) {
                arg0->f09 = 5;
            } else if (s->f00 & 0x10) {
                arg0->f09 = 9;
            } else {
                func_80109078(arg0);
            }
            break;
        default:
            if (s->f00 & 0x10) {
                arg0->f09 = 9;
            } else {
                func_80109078(arg0);
            }
            break;
        }
        ((StgStateHw *)arg0)->state_f0B = 0; /* PS1-layout: state and the byte after it */
        arg0->f03 &= 0xBF;
        s->f00 &= 0xFFFE;
    }
    if (s->f34 != 0) {
        s->f34 -= 1;
    }
    if (s->f36 != 0) {
        s->f36 -= 1;
    }
    if ((s16)s->f0A != 0) {
        s->f0A -= 1;
    }
    if (s->f00 & 0x40) {
        s->f38 -= 1;
        if ((s16)s->f38 < 0) {
            fx = (StgFx *)func_80031618();
            s->f40 = PS1_A(fx);
            if (fx != 0) {
                fx->kind = 5;
                PS1_P(StgFx, s->f40)->f2 = 0x80;
                PS1_P(StgFx, s->f40)->f3 = 0x41;
                PS1_P(StgFx, s->f40)->f38 = arg0->pos;
            }
            func_80031824((u8 *)arg0);
            func_80047228(arg0, (u8 *)&arg0->f180[0], s->f06);
            func_8001A050(0xA1, (StgPos *)&arg0->f180[0]);
        }
    }
}

void func_80107930(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    func_80031824(arg0);
}

void func_80107950(StgRec *arg0) {
    s32 var_v0;
    /* u16 kept: widening `temp_v0` to u32/s32 gives 1 differing line (formlint) */
    u16 temp_v0;
    StgGrp328 *temp_a0;

    temp_a0 = (StgGrp328 *)((u8 *)arg0 + 0x328); /* PS1-layout: the sub-record at +0x328, viewed as StgGrp328 */
    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        if (arg0->f03 & 0x80) {
            arg0->state = 2;
        }
        arg0->fAC = 0;
        arg0->f32C = 0x1E;
        arg0->f330 = 0;
        arg0->f03 = (arg0->f03 & 0x7F);
        /* fallthrough */
    case 1:
        temp_v0 = temp_a0->f04 - 1;
        temp_a0->f04 = temp_v0;
        if ((s16)temp_v0 < 0) {
            temp_a0->f00 |= 1;
            return;
        }
        return;
    case 2:
        arg0->f328 |= 0x20;
        if (arg0->f03 & 0x20) {
            var_v0 = Sce_flag_test((u32)(u16)arg0->f362);
            goto block_15;
        }
        if ((u32)arg0->f80 > 0x31FFFFU) {
            var_v0 = arg0->f33C & PSX_TAG_ADDR_MASK;
block_15:
            if (var_v0 != 0) {
                goto block_16;
            }
        } else {
block_16:
            arg0->f09 = 3;
            ((StgStateHw *)arg0)->state_f0B = 0;
        }
        break;
    }
}

void func_80107A80(StgRec *arg0) {
    StgGrp328 *s = (StgGrp328 *)((u8 *)arg0 + 0x328); /* PS1-layout: the sub-record at +0x328, viewed as StgGrp328 */
    s16 step;

    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 1;
        arg0->f66 = (u32)(func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) < 0 ? -func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800)
                                                                                      : func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800)) >> 3;
        s->f04 = 8;
        s->f08 = 0;
    case 1:
        s->f04 -= 1;
        if ((s16)(u16)s->f04 < 0) {
            s->f00 |= 1;
        }
        step = func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, arg0->f66);
        s->f44 = step;
        arg0->f56 = (arg0->f56 + step) & 0xFFF;
        break;
    }
}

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
