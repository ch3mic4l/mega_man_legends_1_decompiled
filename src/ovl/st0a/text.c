#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "objhdr.h"

#include "psyq/libc.h"
#include "memmap.h"
#include "scene.h"
#include "playerpos.h"
#include "plwork.h"
#include "nearobj.h"
#include "actorhelpers.h"
#include "stgqueue.h"
#include "ovl/stgrect.h"

void func_80113A68(StgRec *);
void func_80113AA4(StgRec *);

void func_80113988(StgRec *);

void func_8010BB90(StgRec *);

s16 func_80107330(StgRec *, s32);

void Moji_work_stop_all(void);
s32 func_80053A08(s32, s32);
extern s8 D_800C1B10;

void func_8010CB1C(StgRec *arg0);

void func_80031988(u8 *arg0);

void func_800318D8(u8 *arg0);

void func_80031824(u8 *arg0);

extern u8 D_801146A8[];
extern u8 D_801147E8[];
extern u8 D_80114818[];
extern u8 D_801148D8[];
extern u8 D_80114918[];
extern u8 D_80114950[];
void func_80100314(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(D_801146A8);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(D_801147E8);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(D_80114818);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(D_801148D8);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(D_80114918);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(D_80114950);
}

void func_801004E4(void);
extern s8 D_800C356D[];
extern u32 D_8011499C[], D_801149C8[], D_80114A14[], D_80114AD8[];
extern u32 D_80114A18[], D_80114A40[]; /* 40-byte and 8-byte records, passed on by address */

/* Draw set-up of the title entry D_800C1B61 selects: its rectangle (the stage rectangle table, include/ovl/stgrect.h) goes to
 * scratchpad 0x40..0x47 and its word to 0x48, the clear area to 0x4C, a word of the entry's table to 0x50; then the spawn list and
 * the block and record the entry's tables name are started (as st01's Stg_entry_setup). */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with a comment that justifies the code by the compiler's output (D10) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_8010037C(void) {
    s32 off;
    s32 x, y, w, h;
    s32 entry, entry2;
    u32 *extra;

    func_80022FD4(PS1_P(u32, D_8011499C[D_800C1B61[0]]));
    entry = D_800C1B61[0];
    off = entry * 8;
    w = STAGE_RECT_W(off);
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x44)) = w;
    h = STAGE_RECT_H(off);
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x46)) = h;
    x = STAGE_RECT_X(off);
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x40)) = x;
    y = STAGE_RECT_Y(off);
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x42)) = w + x;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x41)) = y;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x43)) = h + y;
    off = STAGE_RECT_WORD(off);
    ((PL_WORK *)D_800B51B0)->f44E = 1;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)) = STAGE_CLEAR_FIRST;
    extra = &D_80114A14[entry]; /* the 0x50 word through a pointer made before the 0x48 store: read in place it is hoisted above the stores */
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x48)) = off;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x50)) = *extra;
    func_8002EA50(PS1_P(void, D_801149C8[entry]), D_800C356D[0]);
    entry2 = D_800C1B61[0]; /* a second local: reusing `entry` keeps its register and the registers of the whole function shift */
    func_800371A0((u8 *)&D_80114A40[D_80114AD8[entry2] * 2], (u8 *)&D_80114A18[entry2 * 10]);
    func_8005DC10(0);
    func_801004E4();
}
#else
INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_8010037C);
#endif

void func_8001DEE4(void);
void func_8001E4C4(u8 *arg0, u8 *arg1);
extern s32 D_800989FC;
extern s32 D_80114EE8;
extern s32 D_80114EF0;
extern s8 D_800C1B62[];

void func_801004E4(void) {
    func_8001DEE4();
    D_800989FC = 0;
    func_8001E4C4((u8 *)&D_80114EE8, (u8 *)&D_80114EF0 + D_800C1B62[0] * 8);
}

extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 D_80114B08[];
extern u8 D_800989F8[];
void func_80100530(void) {
    PS1_FN(StgFn, PS1_P(u32, D_80114B08[D_800C1B62[0]])[*(s8 *)&D_800C1B61])((StgRec *)D_800989F8);
}

void func_80100584(StgRec *arg0) {}

void func_8001DF10(void *);
s32 Sce_flag_test(u32 arg0);
void func_8001E460(s32 arg0, s32 arg1, s32 arg2);
u8 *func_800316BC(void);
extern u8 D_80114EB8[];

void func_8010058C(StgRec *arg0) {
    u8 *rec;

    switch (arg0->f04) {
    case 0:
        if (Sce_flag_test(0x26) == 0) {
            func_8001DF10(D_80114EB8);
            rec = func_800316BC();
            if (rec != NULL) {
                rec[0] = 1;
                rec[2] = 0xD;
                rec[4] = 0;
                rec[3] = 0;
            }
            arg0->f04 = 1;
        } else {
            arg0->f04 = 0xFF;
        }
        break;
    case 1:
        if (Sce_flag_test(0x26) != 0) {
            func_8001DDE4(0x14);
            func_8001E460(1, 1, 1);
            arg0->f04 = 2;
        }
        break;
    case 2:
        if (Sce_flag_test(0x10) != 0) {
            func_8001DDE4(0x15);
            func_8001E460(1, 0, 0);
            arg0->f04 = 3;
        }
        break;
    case 3:
        rec = func_800316BC();
        if (rec != NULL) {
            rec[0] = 1;
            rec[2] = 0xD;
            rec[4] = 0;
            rec[3] = 1;
        }
        arg0->f04 = 0xFF;
        break;
    }
}

void func_801006D4(StgRec *arg0) {}

void func_801006DC(StgRec *arg0) {}

void func_801006E4(StgRec *arg0) {}

void func_801006EC(StgRec *arg0) {}

void func_8001DF10(void *);
extern u8 D_80114EC8[];

/* Once-only spawn: while the record's byte f04 (offset 0x04) is 0, spawns the objects of the list D_80114EC8 with func_8001DF10, then sets f04 to 0xFF so it does not run again. */
void func_801006F4(StgRec *obj) {
    if (obj->f04 == 0) {
        func_8001DF10(D_80114EC8);
        obj->f04 = 0xFF;
    }
}

extern u8 D_80114ED0[];

/* Once-only spawn: while the record's byte f04 (offset 0x04) is 0, spawns the objects of the list D_80114ED0 with func_8001DF10, then sets f04 to 0xFF so it does not run again. */
void func_80100740(StgRec *obj) {
    if (obj->f04 == 0) {
        func_8001DF10(D_80114ED0);
        obj->f04 = 0xFF;
    }
}

extern u8 D_80114ED8[];

/* Once-only spawn: while the record's byte f04 (offset 0x04) is 0, spawns the objects of the list D_80114ED8 with func_8001DF10, then sets f04 to 0xFF so it does not run again. */
void func_8010078C(StgRec *obj) {
    if (obj->f04 == 0) {
        func_8001DF10(D_80114ED8);
        obj->f04 = 0xFF;
    }
}

extern u8 D_80114EE0[];

/* Once-only spawn: while the record's byte f04 (offset 0x04) is 0, spawns the objects of the list D_80114EE0 with func_8001DF10, then sets f04 to 0xFF so it does not run again. */
void func_801007D8(StgRec *obj) {
    if (obj->f04 == 0) {
        func_8001DF10(D_80114EE0);
        obj->f04 = 0xFF;
    }
}

extern u32 D_80114F50[];

/* Runs the handler of a stage record: calls the function that the table D_80114F50 holds at the record's byte f04 (offset 0x04), with the record as its argument. */
void func_80100824(StgRec *obj) {
    PS1_FN(StgFn, D_80114F50[obj->f04])(obj);
}

void func_8001EC0C(void);
void func_8001F070(void);
void func_8002EE90(s32 a, s32 b);
u8 *func_8001EAE8(u8 *arg0);
void Cd_enqueue_4_id(u32);
void func_8001E6C0(s32, s32, s32);
s32 func_80042238(u8 *);
extern u32 D_800BC7F0;
extern u8 D_800B526D;
extern u16 D_800C0F96[];
extern u8 D_80114F5C[];
extern u8 D_80114FE8[];
extern u8 D_80115034[];

void func_80100860(StgRec *arg0) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s8 i; /* narrow loop index: the original sign-extends it (sll/sra 24); an s32 index changes 59 lines and shrinks the function from 540 to 508 bytes */

    switch (arg0->f05) {
    case 0:
        func_8001E6C0(0, 0, 0);
        D_800BC7F0 = PS1_A(D_80114FE8);
        ((StgHdlRec *)arg0)->fA4 = PS1_A(D_80115034);
        *(u32 *)((u8 *)arg0 + 0xC) = 0; /* PS1-layout */
        func_8002EE90(0xA, 0x80);
        func_8001EAE8(D_80114F5C);
        func_8001EAE8(D_80114F5C + 0x14);
        arg0->f05++;
        /* fallthrough */
    case 1:
        if (func_80042238((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 1;
            pl->savedPos.x = -0xD00;
            pl->savedPos.y = -0x601;
            pl->savedPos.z = 0x2600;
            pl->savedRot.x = 0;
            pl->savedRot.y = 0;
            pl->savedRot.z = 0;
            pl->f448 = 0;
            pl->fBD |= 0x10;
            pl->savedFix.x = (u32)(s32)pl->savedPos.x << 16;
            pl->savedFix.y = (u32)(s32)pl->savedPos.y << 16;
            pl->savedFix.z = (u32)(s32)pl->savedPos.z << 16;
            arg0->f05++;
        }
        break;
    case 2:
        for (i = 2; i < 7; i++) {
            func_8001EAE8(D_80114F5C + i * 0x14);
        }
        pl->f09++;
        arg0->f05++;
        break;
    case 3:
        D_800C0F96[0] = 0;
        pl->fBD |= 0x20;
        arg0->state = 0x80;
        arg0->f0B = 0;
        arg0->f06 = 0;
        Cd_enqueue_4_id(0x2000000A);
        arg0->f05 = 0;
        arg0->f04++;
        break;
    }
    func_8001EC0C();
    func_8001F070();
}

s32 func_8001D878(void);
s32 func_8001DE84(void);
void func_8001F1DC(void);
extern u8 D_80115044[];
extern u8 D_80115470[];

void func_80100A7C(StgRec *arg0) {
    if (func_8001DE84() != 0) {
        arg0->state |= 1;
    }
    switch (arg0->f05) {
    case 0:
        func_8001EC0C();
        if (func_8001D878() != 0) {
            func_8001F1DC();
            D_800BC7F0 = PS1_A(D_80115044);
            ((StgHdlRec *)arg0)->fA4 = PS1_A(D_80115470);
            arg0->state &= 0x7F;
            arg0->f05++;
        }
        break;
    case 1:
        if (arg0->f08 == 0xFF) {
            arg0->f05 = 0;
            arg0->f04++;
        } else {
            PS1_FN(StgFn, PS1_P(u32, ((StgHdlRec *)arg0)->fA4)[1])(arg0);
            if ((arg0->state & 1) != 0 && (arg0->state & 0x80) == 0) {
                arg0->f05 = 0;
                arg0->f04++;
            }
        }
        func_8001EC0C();
        break;
    }
    func_8001F070();
}

void Cd_enqueue_2(s32, s32, s32);
void func_8001A008(u16, s32, s32);
void func_8003697C(void);
void func_80039820(void);
void func_8003A264();
void func_80042314(u8 *);
s32 func_8010EB40(void);
void func_8003187C(u8 *);
extern u8 D_80098788;
extern s8 D_800A395C;
extern s16 D_800AD146;
extern s8 D_800B51B8;
extern s32 D_800B55D8;
extern s32 D_800B55DC;
extern s32 D_800B55E0;
extern s16 D_800B55E8;
extern s16 D_800B55EA;
extern s16 D_800B55EC;
extern s16 D_800B55F0;
extern s16 D_800B55F2;
extern s16 D_800B55F4;

extern u8 D_800B51B9;
extern s8 D_800B55F8;
extern u32 D_80098A58;

void func_80100B98(StgRec *arg0) {
    s32 temp_v1;
    u8 temp_a0;

    temp_a0 = arg0->f05;
    temp_v1 = temp_a0 & 0xFF;
    switch (temp_v1) {
    case 0:
        if ((arg0->state & 1) && (arg0->f0B == 0)) {
            func_8003187C(PS1_P(u8, arg0->f28));
            func_80031824(PS1_P(u8, arg0->f2C));
            func_80031824(PS1_P(u8, arg0->f30));
        }
        func_8003697C();
        Cd_enqueue_2(0, 1, 0);
        D_800B51B8 = 3;
        D_800B51B9 = 1;
        D_800B55E8 = -0xD00;
        D_800B55EA = -1;
        D_800B55EC = 0x1A00;
        D_800B55D8 = 0xF3000000;
        D_800B55DC = 0xFFFF0000;
        D_800B55E0 = 0x1A000000;
        D_800B55F0 = 0;
        D_800B55F2 = 0x400;
        D_800B55F4 = 0;
        D_800B55F8 = 0;
        D_800B526D |= 0x10;
        arg0->f05 = (u8)(arg0->f05 + 1);
        break;
    case 1:
        func_80042314(D_800B51B0);
        D_800A395C = 1;
        if (arg0->state & 1) {
            func_80039820();
        } else {
            func_8003A264();
        }
        func_8010EB40();
        func_8003187C(PS1_P(u8, arg0->f24));
        func_80053A08(0, 0xA);
        arg0->f05 = (u8)(arg0->f05 + 1);
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            arg0->f05 = (u8)(temp_a0 + 1);
        }
        break;
    case 3:
        if (D_80098788 == 0) {
            func_8001A008(0xC, 0, 0);
            D_800AD146 = 0x73;
            arg0->f00 = 0;
        }
        break;
    }
}

void func_80100DD0(StgRec *arg0) {}

void func_80100DD8(StgRec *arg0) {}

void func_80100DE0(StgRec *arg0) {}

void func_80100DE8(StgRec *arg0) {
    StgMove *m;

    if (arg0->f10 == 0) {
        m = PS1_P(StgMove, arg0->f28);
        m->pos.x = -0x13B8;
        m->pos.z = 0x19B8;
        m->rot.y = 0x500;
        m->fix.x = (s32)((u32)m->pos.x << 16);
        m->fix.z = (s32)((u32)m->pos.z << 16);
    }
}

void func_80100E34(StgRec *arg0) {
    StgMove *m;

    if (arg0->f10 == 0) {
        m = PS1_P(StgMove, arg0->f28);
        m->pos.x = -0x1400;
        m->pos.z = 0x1A00;
        m->rot.y = 0x500;
        m->fix.x = (s32)((u32)m->pos.x << 16);
        m->fix.z = (s32)((u32)m->pos.z << 16);
    }
}

void func_80100E80(StgRec *arg0) {
    StgMove *m;

    if (arg0->f10 == 0) {
        m = PS1_P(StgMove, arg0->f28);
        m->pos.x = -0x1400;
        m->pos.y = -0x2E4;
        m->pos.z = 0x1A00;
        m->rot.y = 0x900;
        m->fix.x = (s32)((u32)m->pos.x << 16);
        m->fix.y = (s32)((u32)m->pos.y << 16);
        m->fix.z = (s32)((u32)m->pos.z << 16);
    }
}

void func_80100EE0(StgRec *arg0) {}

void func_80100EE8(StgRec *arg0) {}

void func_80100EF0(StgRec *arg0) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    D_800C0F96[0] = 0;
    switch (arg0->f06) {
    case 0:
        if (pl->pos.z < 0x1A00) {
            pl->savedPos.x = -0xD00;
            pl->savedPos.y = -1;
            pl->savedPos.z = 0x1A00;
            pl->savedFix.x = 0xF3000000;
            pl->savedFix.y = 0xFFFF0000;
            pl->savedFix.z = 0x1A000000;
            pl->savedRot.x = 0;
            pl->savedRot.y = 0;
            pl->savedRot.z = 0;
            pl->fBD |= 0x10;
            arg0->f06 = arg0->f06 + 1;
        } else {
            D_800C0F96[0] = pl->f124;
        }
        break;
    case 1:
        if ((pl->rot.y & 0xFFF) > 0x400) {
            pl->savedPos.x = -0xD00;
            pl->savedPos.y = -1;
            pl->savedPos.z = 0x1A00;
            pl->savedFix.x = 0xF3000000;
            pl->savedFix.y = 0xFFFF0000;
            pl->savedFix.z = 0x1A000000;
            pl->savedRot.x = 0;
            pl->savedRot.y = 0x400;
            pl->savedRot.z = 0;
            pl->fBD |= 0x10;
            arg0->f06 = arg0->f06 + 1;
        } else {
            D_800C0F96[0] = pl->f12A;
        }
        break;
    case 2:
        pl->f09 = pl->f09 + 1;
        arg0->f06 = arg0->f06 + 1;
        break;
    case 3:
        if (pl->f09 == 0) {
            pl->fBD = (pl->fBD & 0xDF) | 0x40;
            arg0->f06 = arg0->f06 + 1;
        }
        break;
    }
    if (arg0->f10 == 0) {
        func_8003187C(PS1_P(u8, arg0->f28));
        func_80031824(PS1_P(u8, arg0->f2C));
        func_80031824(PS1_P(u8, arg0->f30));
        arg0->f0B = 1;
    }
    if (arg0->f10 == 0 || arg0->f10 == 0x32) {
        PS1_P(StgRec, arg0->f24)->f08 = PS1_P(StgRec, arg0->f24)->f08 + 1;
    }
}

extern u32 D_801154C0[];

/* Runs the handler of a stage record: calls the function that the table D_801154C0 holds at the record's byte f04 (offset 0x04), with the record as its argument. */
void func_80101178(StgRec *obj) {
    PS1_FN(StgFn, D_801154C0[obj->f04])(obj);
}

void func_80017C30(u32);
extern u8 D_801154CC[];
extern u8 D_80115558[];
extern u8 D_801155A4[];
extern s16 D_8011B5FC;
extern s16 D_8011B600;

void func_801011B4(StgRec *arg0) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (arg0->f05) {
    case 0:
        func_8002EE90(0x5E, 0x80);
        func_8001E6C0(0, 0, 0);
        D_800BC7F0 = PS1_A(D_80115558);
        ((StgHdlRec *)arg0)->fA4 = PS1_A(D_801155A4);
        *(u32 *)((u8 *)arg0 + 0xC) = 0; /* PS1-layout */
        D_800AD146 = 0x7F;
        D_8011B5FC = -0x259;
        D_8011B600 = 8;
        arg0->state = 0x80;
        arg0->f0B = 0;
        arg0->f05++;
        /* fallthrough */
    case 1:
        if (func_80042238((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 1;
            pl->savedPos.x = -0x1280;
            pl->savedPos.y = -1;
            pl->savedPos.z = 0x1E80;
            pl->savedRot.x = 0;
            pl->savedRot.y = 0x400;
            pl->savedRot.z = 0;
            pl->f00 &= 0xFD;
            pl->f448 = 0x30;
            pl->fBD |= 0x10;
            pl->savedFix.x = (u32)(s32)pl->savedPos.x << 16;
            pl->savedFix.y = (u32)(s32)pl->savedPos.y << 16;
            pl->savedFix.z = (u32)(s32)pl->savedPos.z << 16;
            arg0->f05++;
        }
        break;
    case 2:
        if (arg0->f0B < 0x2D) {
            arg0->f0B++;
        } else {
            arg0->f0B = 0;
            func_8001EAE8(D_801154CC);
            func_80017C30(7);
            Cd_enqueue_4_id(0x20000009);
            arg0->f05 = 0;
            arg0->f04++;
        }
        break;
    }
    func_8001EC0C();
    func_8001F070();
}

void func_8005D7C0(void);
extern u8 D_801155B4[];
extern u8 D_801158BC[];

void func_80101394(StgRec *arg0) {
    switch (arg0->f05) {
    case 0:
        func_8001EC0C();
        if (func_8001D878() != 0) {
            func_8005D7C0();
            func_8001F1DC();
            D_800BC7F0 = PS1_A(D_801155B4);
            ((StgHdlRec *)arg0)->fA4 = PS1_A(D_801158BC);
            arg0->f05++;
        }
        break;
    case 1:
        if (arg0->f08 != 0xFF) {
            PS1_FN(StgFn, PS1_P(u32, ((StgHdlRec *)arg0)->fA4)[1])(arg0);
            if (func_8001DE84() != 0) {
                if ((arg0->state & 0x80) == 0) {
                    arg0->state |= 1;
                    arg0->f05 = 0;
                    arg0->f04++;
                }
            }
        } else {
            arg0->f05 = 0;
            arg0->f04++;
        }
        func_8001EC0C();
        break;
    }
    func_8001F070();
}

void func_80063F28(s32 arg0);
void func_80053AA4(s32);

void func_801014B0(StgRec *arg0) {
    switch (arg0->f05) {
    case 0:
        func_8002EE90(0x156, 0x80);
        func_8003697C();
        Cd_enqueue_2(0, 1, 0);
        if (D_80098A58 & 0x08000000) {
            func_80053AA4(0);
            func_80063F28(-1);
        }
        goto advance;
    case 1:
        func_80042314(D_800B51B0);
        D_800A395C = 1;
        if (arg0->state & 1) {
            func_80039820();
        } else {
            func_8003A264();
        }
advance:
        arg0->f05++;
        return;
    case 2:
        if (D_80098788 == 0) {
            arg0->f00 = 0;
        }
        return;
    default:
        return;
    }
}

extern s16 D_80098A72;

void func_801015D4(StgRec *arg0) {
    if (arg0->f10 == 0) {
        arg0->f06 = 0;
    }
    if (arg0->f06 == 0 && D_80098A72 == 0) {
        arg0->state &= 0x7F;
        arg0->f06++;
    }
}

s32 func_80101BB4(s32 arg0);
s32 func_80101A78(s32 arg0);
extern s8 D_8011B604;

void func_8010162C(StgRec *arg0) {
    u32 p;

    if (arg0->f10 == 0) {
        p = PS1_A(D_801154CC) + 0x50; /* PS1-layout: the records at D_801154CC + 0x14, + 0x28 and D_8011551C (the data after the block) */
        func_8001EAE8(PS1_P(u8, p));
        func_8001EAE8(PS1_P(u8, p - 0x3C));
        func_8001EAE8(PS1_P(u8, p - 0x28));
        arg0->f06 = 0;
    }
    switch (arg0->f06) {
    case 0:
        if (arg0->f10 == 0x14) {
            D_8011B604 = 0;
            arg0->f06++;
        }
        break;
    case 1:
        if (func_80101BB4(0) != 0) {
            arg0->f06++;
        }
        break;
    case 2: { /* y and c are locals of the arm and the child stores are written out in cases 2 and 5: a shared tail (goto) or function-wide locals change registers (15 differing lines) */
        s32 y;
        StgRec *c;

        func_80101BB4(1);
        if (func_80101A78(0) != 0) {
            arg0->f06++;
        }
        y = (u16)D_8011B5FC - 0x54;
        c = PS1_P(StgRec, arg0->f28);
        c->pos.y = y;
        c->f20 = (u32)y << 16;
        c = PS1_P(StgRec, arg0->f2C);
        c->pos.y = y;
        c->f20 = (u32)y << 16;
        break;
    }
    case 3:
        func_80101BB4(1);
        if (arg0->f10 == 0xB4) {
            arg0->f06++;
        }
        break;
    case 4:
        func_80101BB4(1);
        if (arg0->f10 == 0x208) {
            arg0->f06++;
        }
        break;
    case 5: {
        s32 y;
        StgRec *c;

        func_80101BB4(1);
        if (func_80101A78(1) != 0) {
            arg0->f06++;
        }
        y = (u16)D_8011B5FC; /* (u16): D_8011B5FC is s16 and the original reads it with lhu; without the cast one line differs (formlint) */
        c = PS1_P(StgRec, arg0->f24);
        c->pos.y = y;
        c->f20 = (u32)y << 16;
        y -= 0x34;
        c = PS1_P(StgRec, arg0->f28);
        c->pos.y = y;
        c->f20 = (u32)y << 16;
        c = PS1_P(StgRec, arg0->f2C);
        c->pos.y = y;
        c->f20 = (u32)y << 16;
        break;
    }
    default:
        func_80101BB4(1);
        break;
    }
    PS1_P(StgRec, arg0->f34)->f38.y = D_8011B5FC;
}

void func_8003187C(u8 *rec);
void func_80031A4C(u8 *rec);
extern u8 D_80115508[];

/* The byte at +6 of the record (PS1-layout; StgRec has no field there). */
typedef struct {
    u8 pad0[0x6];
    u8 f06;         /* 0x06 */
} StgRecF06;
STATIC_ASSERT(sizeof(StgRecF06) == 0x7, stgrecf06_size);

/* The two object addresses at +0x38 and +0x3C (PS1-layout; StgRec's f38 is a StgPos there). */
typedef struct {
    u8 pad0[0x38];
    u32 f38;        /* 0x38, address of an object (PS1_P) */
    u32 f3C;        /* 0x3C, address of an object (PS1_P) */
} StgRecF38;
STATIC_ASSERT(sizeof(StgRecF38) == 0x40, stgrecf38_size);

/* The word at +0x3A of such an object (PS1-layout). */
typedef struct {
    u8 pad0[0x3A];
    u16 f3A;        /* 0x3A */
} StgRecF3A;
STATIC_ASSERT(sizeof(StgRecF3A) == 0x3C, stgrecf3a_size);

void func_801017F0(StgRec *arg0) {
    if (arg0->f10 == 0) {
        func_8003187C(PS1_P(u8, arg0->f24));
        func_80031824(PS1_P(u8, arg0->f28));
        func_80031824(PS1_P(u8, arg0->f2C));
        func_80031A4C(PS1_P(u8, arg0->f34));
        func_8001EAE8(D_80115508);
        func_8001EAE8(D_80115508 + 0x28);
        func_8001EAE8(D_80115508 + 0x3C);
        ((StgRecF06 *)arg0)->f06 = 0;
    }
    PS1_P(StgRecF3A, ((StgRecF38 *)arg0)->f38)->f3A = (u16)(PS1_P(StgRecF3A, ((StgRecF38 *)arg0)->f38)->f3A - 5);
    PS1_P(StgRecF3A, ((StgRecF38 *)arg0)->f3C)->f3A = (u16)(PS1_P(StgRecF3A, ((StgRecF38 *)arg0)->f3C)->f3A - 5);
}

extern s8 D_800B5318;
extern s8 D_800B5319;

void func_801018B0(StgRec *arg0) {
    s32 state; /* signed: the original compares with slti; a u8 gives sltiu */

    if (arg0->f10 == 0) {
        PL_WORK *pl;

        func_80031A4C(PS1_P(u8, ((StgRecF38 *)arg0)->f38));
        func_80031A4C(PS1_P(u8, ((StgRecF38 *)arg0)->f3C));
        ((StgRecF06 *)arg0)->f06 = 0;
        ((PL_WORK *)D_800B51B0)->f448 = 0x80;
        D_800B5318 = 0;
        D_800B5319 = 6;
        pl = (PL_WORK *)D_800B51B0;
        pl->f00 |= 2;
    }
    /* The early returns, not a switch (case 0 falling into case 1): a switch tests state == 0 first and is 6 lines off. */
    state = ((StgRecF06 *)arg0)->f06;
    if (state != 1) {
        if (state >= 2) {
            return;
        }
        if (state != 0) {
            return;
        }
        D_8011B604 = 0;
        ((StgRecF06 *)arg0)->f06++;
    }
    if (func_80101BB4(2) != 0) {
        ((StgRecF06 *)arg0)->f06++;
    }
}

extern s8 D_800B55F8;

void func_8010198C(StgRec *arg0) {
    if (arg0->f10 == 0) {
        arg0->f06 = 0;
        D_800B55F8 = 0x30;
    }
}


void func_801019B0(StgRec *arg0) {
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */

    if (arg0->f10 == 0) {
        func_80031824(PS1_P(u8, arg0->f30));
        arg0->f06 = 0;
    } else if (arg0->f10 == 0x1E) {
        func_80053A08(0, 0x28);
    }
    switch (arg0->f06) {
    case 0:
        if (arg0->f10 == 0x32) {
            pl[0x448] = 0x81;
            pl[0x168] = 0;
            pl[0x169] = 0;
            arg0->f06 = (u8)(arg0->f06 + 1);
        }
        return;
    case 1:
        if ((s8)pl[0xA7] == -1) {
            pl[0x448] = 0;
            arg0->f06 = (u8)(arg0->f06 + 1);
        }
        break;
    }
}

s32 func_80101A78(s32 arg0) {
    s32 ret = 0;

    if (arg0 == 0) {
        if (D_8011B5FC >= -1) {
            D_8011B600 = 0;
        } else if (D_8011B5FC >= -0x3C) {
            D_8011B600 = 2;
        } else if (D_8011B5FC >= -0xB4) {
            D_8011B600 = 4;
        } else if (D_8011B5FC >= -0x168) {
            D_8011B600 = 6;
        }
        if (D_8011B600 > 0) {
            D_8011B5FC = (u16) D_8011B5FC + D_8011B600;
        } else {
            D_8011B5FC = -1;
            ret = 1;
        }
        return ret;
    }
    if (D_8011B5FC < -0x169) {
        D_8011B600 = 6;
    } else if (D_8011B5FC < -0xB5) {
        D_8011B600 = 6;
    } else if (D_8011B5FC < -0x3D) {
        D_8011B600 = 4;
    } else if (D_8011B5FC < 0) {
        D_8011B600 = 2;
    }
    if (D_8011B5FC >= -0x258) {
        D_8011B5FC -= D_8011B600;
    } else {
        ret = 1;
    }
    return ret;
}

#include "psyq/libgpu.h"

/* The display buffer D_80098934 points at (PS1-layout, partial): its ordering table head at 0x74. */
typedef struct {
    u8 pad0[0x74];
    u32 ot;
} StgDB;
PS1_LAYOUT(StgDB, 0x78);
extern u32 D_80098934[];

s32 func_80101BB4(s32 arg0) {
    TILE *tile = PS1_P(TILE, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
    u32 *prim_ptr;
    DR_MODE *dm; /* PS1-layout: the tile's slot is 0x28 bytes, the packet follows it */
    u8 *p;
    u32 *ot;
    s32 done = 0;
    s32 level;
    s32 t;

    setlen(tile, 3);
    setcode(tile, 0x60);
    tile->w = 0x140;
    tile->y0 = 0;
    tile->x0 = 0;
    tile->h = 0xF0;
    setcode(tile, getcode(tile) | 2);
    switch (arg0) {
    case 0:
        t = (u8)D_8011B604; /* (u8): D_8011B604 is declared s8 and the original reads it with lbu; without the cast lb is emitted (formlint: 1 line) */
        if ((u8)t < 0x19) {
            level = t * 2;
        } else {
            done = 1;
            level = 0x32;
        }
        tile->b0 = level;
        tile->g0 = level;
        tile->r0 = level;
        if ((u8)D_8011B604 < 0xFF) {
            D_8011B604 = D_8011B604 + 1;
        }
        break;
    case 1:
        tile->b0 = 0x32;
        tile->g0 = 0x32;
        tile->r0 = 0x32;
        break;
    case 2:
        t = (u8)D_8011B604; /* (u8): as above, lbu not lb */
        if ((u8)t < 0x19) {
            level = 0x32 - t * 2;
            tile->b0 = level;
            tile->g0 = level;
            tile->r0 = level;
        } else {
            done = 1;
            tile->b0 = 0;
            tile->g0 = 0;
            tile->r0 = 0;
        }
        if ((u8)D_8011B604 < 0xFF) {
            D_8011B604 = D_8011B604 + 1;
        }
        break;
    }
    prim_ptr = (u32 *)MEMMAP_PTR(SCRATCHPAD(0x70));
    p = PS1_P(u8, *prim_ptr);
    dm = (DR_MODE *)(p + 0x28); /* PS1-layout: the packet after the 0x28-byte tile slot; the pointer is read a second time here, as the original does */
    *prim_ptr = PS1_A(dm);
    SetDrawMode(dm, 0, 0, 0x4F, NULL);
    *prim_ptr += 0x28;
    ot = &PS1_P(StgDB, D_80098934[0])->ot;
    addPrim(ot, tile);
    addPrim(ot, (P_TAG *)(p + 0x28)); /* PS1-layout: the same packet, addressed through p as the original does (not through dm) */
    return done;
}

typedef void StgU8Fn(u8 *);

extern u32 D_801158F4[];

void func_80101DA8(ObjHdr *arg0) {
    StgRec *r = (StgRec *)arg0;

    PS1_FN(StgU8Fn, D_801158F4[r->f08])((u8 *)r);
    *(u32 *)&r->f35C = 0; /* PS1-layout */
}

void func_8002F9C4(u8 *, u8 *);
void func_80036478(u8 *, u8, u32);
extern u32 D_80098844[];
extern u8 D_80115914[]; /* data whose address goes to +0x78 */
void func_800322A8(u8 *, s32, s32);
void func_80101F80(StgRec *obj);
/* Entry 0 of the mode table D_801158F4 (func_80101DA8 runs D_801158F4[f08] and then clears the word at +0x35C): the set-up of a stage object with the sub-record at +0x348 that the throw (sub-state 2,
 * st05's func_80112444) makes (func_80031618: byte +0 = 5, +2 = 0x80, +3 = 0x42). It sets flag bit 1, the bank wrapper func_8002F9C4, the draw words (+0x158 = 0x02000200, +0x15C = 0x200, +0x15E = 0x4210), clears
 * the words at +0x44, +0x48, +0x64 and, in the sub-record, the four words at +0x34C, +0x350, +0x35C and +0x360 (not +0x354 / +0x358) and the halfword +0x37C, sets its flags to 0x10E and +0x37E to 0x12C, func_80036478 on +0x36C, the three halfwords +0x6E, +0xB0 and +0xB2 from the byte +0x18
 * of the table entry of the object's type (D_80098844 by the byte +2), and the word +0x78 to D_80115914. The byte +3 then picks the mode (+8 = 1 and +9) and the animation (func_800322A8, 0): 0 mode 0, 1 mode 2
 * (and bit 8 of the flags cleared), 2 mode 3; any other value (the throw makes 0x42) keeps +8 and +9 and starts no animation. The next set-up step func_80101F80 runs at the end.
 * The same function as st05's func_8010A860 (identical asm: tools/families.py). */
void func_80101DF4(u8 *h) {
    StgRec *obj = (StgRec *)h;
    StgTail348 *sub;

    obj->f00 |= 2;
    func_8002F9C4((u8 *)obj, 0);
    obj->f158 = 0x02000200;
    *(u32 *)((u8 *)obj + 0x15C) = 0x200; /* PS1-layout: a word over f15C and f15E */
    obj->f15E = 0x4210;
    obj->f54 = 0;
    obj->f58 = 0;
    *(u32 *)((u8 *)obj + 0x64) = 0; /* PS1-layout: a word over f64 and f66 */
    *(u32 *)((u8 *)obj + 0x44) = 0; /* PS1-layout: a word over f44 and f46 */
    *(u32 *)((u8 *)obj + 0x48) = 0; /* PS1-layout: a word over f48 and f4A */
    sub = (StgTail348 *)((u8 *)obj + 0x348); /* PS1-layout */
    sub->flags = 0x10E;
    *(u32 *)((u8 *)sub + 4) = 0;       /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x350) = 0;  /* PS1-layout: a word over f350 and f352 */
    *(u32 *)((u8 *)obj + 0x35C) = 0;  /* PS1-layout: a word over f35C and f35E */
    *(u32 *)((u8 *)obj + 0x360) = 0;  /* PS1-layout: a word over f360 and f362 */
    obj->f37C = 0;
    func_80036478((u8 *)obj + 0x36C /* PS1-layout */, 0, -0x60);
    obj->f37E = 0x12C;
    {
        s32 entry18 = PS1_P(u8, PS1_P(u32, D_80098844[0])[obj->f02])[0x18];
        obj->f78 = PS1_A(D_80115914);
        obj->f6E = entry18;
        obj->fB0 = entry18;
        obj->fB2 = entry18;
    }
    obj->f10 = 0;
    switch (obj->f03) {
    case 0:
        obj->f08 = 1;
        obj->f09 = 0;
        *(u16 *)((u8 *)obj + 0xA) = 0; /* PS1-layout: the halfword over state and f0B */
        func_800322A8((u8 *)obj, 0, 0);
        break;
    case 1:
        obj->f08 = 1;
        obj->f09 = 2;
        *(u16 *)((u8 *)obj + 0xA) = 0; /* PS1-layout: the halfword over state and f0B */
        func_800322A8((u8 *)obj, 0, 0);
        sub->flags = sub->flags & 0xFEFF;
        break;
    case 2:
        obj->f08 = 1;
        obj->f09 = 3;
        *(u16 *)((u8 *)obj + 0xA) = 0; /* PS1-layout: the halfword over state and f0B */
        func_800322A8((u8 *)obj, 0, 0);
        break;
    }
    func_80101F80(obj);
}

INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_80101F80);

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of func_80031824, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_80102204(u8 *rec) {
    func_80031824(rec);
}

void func_80102224(StgRec *obj) {
    StgTail348 *sub = (StgTail348 *)((u8 *)obj + 0x348); /* PS1-layout */
    u8 state = obj->state;

    switch (state) {
    case 0:
        obj->state = state + 1;
        obj->fAC = 0;
        /* fallthrough */
    case 1:
        if ((sub->flags & 0x10) || (*(u32 *)((u8 *)sub + 0x14) /* PS1-layout */ & 0x00FFFFFF) != 0) {
            sub->flags |= 1;
        }
        break;
    }
}

void func_80102290(StgRec *obj) {
    StgTail348 *sub = (StgTail348 *)((u8 *)obj + 0x348); /* PS1-layout */
    u16 countdown; /* matching: countdown stays u16 (widening it turns the two countdown loads from lhu into lh) */
    s32 next_countdown;
    s32 rise;
    s32 hit;

    switch (obj->state) {
    case 0:
        obj->state = obj->state + 1;
        obj->fAC = 0x21;
        obj->f44 = 0xD;
        obj->f46 = -0x18;
        obj->f110 = 7;
        sub->f4 = 4;
        sub->f8 = 0;
        sub->flags = sub->flags & 0xFFF7;
    case 1:
        countdown = sub->f4 - 1;
        sub->f4 = countdown;
        if ((s16)countdown >= 0) {
            if ((s16)countdown < 2) {
                func_8002FEA4((u8 *)obj, obj->f44, obj->f46, 0);
                func_8004B414((u8 *)obj);
            }
            return;
        }
        sub->f4 = 7;
        obj->fAC = 0x22;
        obj->state = obj->state + 1;
    case 2:
        next_countdown = *(u16 *)&sub->f4 - 1;
        rise = 4 - next_countdown;
        sub->f4 = next_countdown;
        obj->f46 = rise * 8;
        func_8002FEA4((u8 *)obj, obj->f44 * 0x10, (s32)((u32)rise << 19) >> 12, 0);
        hit = func_8004B414((u8 *)obj);
        if (hit != 0) {
            if (hit & 0xF00) {
                obj->f44 = 0;
            }
            if ((hit & 0x1000) && sub->f4 <= 0) {
                sub->f4 = 0x12;
                obj->fAC = 0x23;
                obj->state = obj->state + 1;
            }
        }
        break;
    case 3:
        countdown = sub->f4 - 1;
        sub->f4 = countdown;
        if ((s16)countdown < 0) {
            obj->f110 = 6;
            sub->flags = sub->flags | 0x109;
        }
        break;
    }
}

s32 func_8004B414(u8 *);

void func_80102460(StgRec *arg0) {
    StgTail348 *sub = (StgTail348 *)((u8 *)arg0 + 0x348) /* PS1-layout */;
    s32 temp_v0_3;
    s32 n;
    u16 t;
    s32 t2;

    switch (arg0->state) {
    case 0:
        arg0->fAC = 0x25;
        arg0->f44 = -0xB;
        arg0->f46 = -0x18;
        arg0->f110 = 7;
        arg0->state = (u8)(arg0->state + 1);
        sub->f4 = 4;
        ((StgSubTail *)sub)->f8 = 0;
        sub->flags = (u16)(sub->flags & 0xFFF7);
        /* fallthrough */
    case 1:
        t = sub->f4 - 1;
        sub->f4 = t;
        if ((s16)t >= 0) {
            if ((s16)t < 2) {
                func_8002FEA4((u8 *)arg0, arg0->f44, arg0->f46, 0);
                func_8004B414((u8 *)arg0);
                return;
            }
        } else {
            sub->f4 = 0xB;
            arg0->fAC = 0x26;
            arg0->state = (u8)(arg0->state + 1);
        case 2:
            t2 = (u16)sub->f4 - 1;
            n = 8 - t2;
            sub->f4 = t2;
            arg0->f46 = (s16)(n * 8);
            func_8002FEA4((u8 *)arg0, arg0->f44 * 0x10, (s32)((u32)n << 0x13) >> 0xC, 0);
            temp_v0_3 = func_8004B414((u8 *)arg0);
            if (temp_v0_3 != 0) {
                if (temp_v0_3 & 0xF00) {
                    arg0->f44 = 0;
                }
                if ((temp_v0_3 & 0x1000) && ((s16)sub->f4 <= 0)) {
                    sub->f4 = 0x26;
                    arg0->fAC = 0x27;
                    arg0->state = (u8)(arg0->state + 1);
                    return;
                }
            } else {
            default:
                return;
            }
        }
        break;
    case 3:
        t = sub->f4 - 1;
        sub->f4 = t;
        if ((s16)t < 0) {
            sub->f4 = 0x11;
            arg0->fAC = 0x28;
            arg0->state = (u8)(arg0->state + 1);
        case 4:
            t = sub->f4 - 1;
            sub->f4 = t;
            if ((s16)t < 0) {
                sub->flags = (u16)(sub->flags | 0x109);
                arg0->f110 = 6;
            }
        }
        break;
    }
}

s32 func_80031F84(StgPos *pos, u8 *sub, s16 angle, s32 flag);
extern u8 D_80115920[4];
extern u8 D_80115924[4][4];

void func_80102658(StgRec *arg0) {
    StgTail348 *sub = (StgTail348 *)((u8 *)arg0 + 0x348) /* PS1-layout */;
    u8 *rec;
    s32 i;
    s32 r;

    switch (arg0->state) {
    case 4:
        if (!(*(u32 *)((u8 *)sub + 0x14) & 0x20000000)) { /* PS1-layout */
            if (sub->f4 == D_80115920[arg0->f0B]) {
                if (*(s16 *)((u8 *)sub + 0x34) < 3) { /* PS1-layout */
                    for (i = 0; i < 4; i++) {
                        rec = func_80031618();
                        if (rec == NULL) {
                            break;
                        }
                        /* PS1-layout: the effect record's bytes 0, 2, 3 and halfwords 0x1C, 0x1E, 0x20 */
                        rec[0] = 3;
                        rec[2] = 0x83;
                        rec[3] = 0;
                        *(u16 *)(rec + 0x1C) = arg0->f180[D_80115924[arg0->f0B][i]].vx;
                        *(u16 *)(rec + 0x1E) = arg0->f180[D_80115924[arg0->f0B][i]].vy - i * 12;
                        *(u16 *)(rec + 0x20) = arg0->f180[D_80115924[arg0->f0B][i]].vz;
                    }
                    arg0->f0B = (arg0->f0B + 1) & 3;
                }
            }
            sub->f4 = (sub->f4 + 1) & 0x3F;
            break;
        }
        r = func_80031F84(&arg0->pos, (u8 *)sub + 0x1C, arg0->f56, 0); /* PS1-layout */
        if (r & 0xFFFF0000) {
            arg0->f56 = (r + 0x800) & 0xFFF;
        } else {
            arg0->f56 = r;
        }
        *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout: state and f0B together; separate byte stores change eight lines and the size */
        /* fall through */
    case 0:
        arg0->fAC = 4;
        /* the two speed stores are overwritten below before any use; removing them changes nine lines and the size */
        arg0->f44 = -0x100;
        arg0->f46 = 0x300;
        arg0->f0B = 0;
        arg0->f110 = 7;
        arg0->state = arg0->state + 1;
        sub->f8 = 0;
        sub->f4 = 0;
        sub->flags = (sub->flags | 0x20) & 0xFFB3;
        arg0->f44 = 0x100;
        arg0->f46 = -0x300;
        arg0->f4E = 0x80;
        func_8001A050(0xA2, &arg0->pos);
        /* fall through */
    case 1:
    case 2:
        func_8002FEA4((u8 *)arg0, arg0->f44, arg0->f46, 0);
        arg0->f46 = arg0->f46 + arg0->f4E;
        r = func_8004B414((u8 *)arg0);
        if (r != 0) {
            if (r & 0xF00) {
                arg0->f56 = (arg0->f56 + 0x800) & 0xFFF;
            }
            if (r & 0x1000) {
                if (!(sub->flags & 0x40)) {
                    sub->flags |= 0x40;
                    if (sub->flags & 0x80) {
                        if (*(s16 *)((u8 *)sub + 0x34) < 3) { /* PS1-layout */
                            *(s16 *)((u8 *)sub + 0x34) = *(s16 *)((u8 *)sub + 0x34) + 1; /* PS1-layout */
                            func_80047228(arg0, &arg0->pos, 1);
                        }
                    }
                    sub->flags = sub->flags | 0x80;
                }
                func_8001A050(0xDA, &arg0->pos);
                arg0->f44 = 0x60;
                arg0->f46 = -0x200;
                arg0->state = arg0->state + 1;
            }
        }
        break;
    case 3:
        if (arg0->fA4 == 0) {
            arg0->f0B = 0;
            arg0->fAC = 5;
            arg0->state = arg0->state + 1;
        }
        break;
    }
    arg0->f15E = 0x190C;
}

/* Steering step: on the first call sets state 1, f44 = 0xC0, f66 = 0x18 and fAC = 9. Each call adds func_80031BEC(player pos, own pos, f56,
 * 0x18) to f56, moves by f44 (func_8002FEA4), reads the hit mask (func_8004B414) and sets pos.y and f20 from the ground height
 * (func_80048E6C). A hit (mask & 0xF00), or a difference of more than 0x10 between pos.y and the saved pos2.y, restores pos and fix from
 * the saved copies and adds 0x800 to f56. When the low nine bits of the sub-record halfword at +2 are 0 it sets f09 to 1 and zeroes the
 * halfword over state and f0B. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_801029CC(StgRec *rec) {
    StgSub *s2 = &rec->sub;
    s32 hit;
    s16 d;
    u8 st;
    PL_WORK *pl;
    StgPos *v;

    st = rec->state;
    pl = (PL_WORK *)D_800B51B0; /* read after st: matching order */
    if (st != 0) {
        if (st == 1) {
            goto steer;
        }
        return;
    }
    rec->state = 1;
    rec->f44 = 0xC0;
    rec->f66 = 0x18;
    rec->fAC = 9;
steer: /* shared tail of the first-call setup and state 1 */
    v = &pl->pos;
    rec->f56 = (rec->f56 + func_80031BEC((SVECTOR *)v, (SVECTOR *)&rec->pos, rec->f56, 0x18)) & 0xFFF;
    func_8002FEA4((u8 *)rec, rec->f44, 0, 0);
    hit = func_8004B414((u8 *)rec);
    d = func_80048E6C((u8 *)rec);
    rec->pos.y = d;
    rec->f20 = (u32)(s32)d << 16;
    if ((hit & 0xF00) == 0) {
        if ((s32)(rec->pos.y - ((StgMove *)rec)->pos2.y) >= 0) {
            if ((s32)(rec->pos.y - ((StgMove *)rec)->pos2.y) >= 0x11) {
                goto turn;
            }
        } else if ((s32)(((StgMove *)rec)->pos2.y - rec->pos.y) >= 0x11) {
            goto turn;
        }
    } else {
turn: /* shared: snap back to the saved position and half-turn */
        ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
        ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
        rec->f56 = (rec->f56 + 0x800) & 0xFFF;
    }
    if ((*(u16 *)((u8 *)s2 + 2) /* PS1-layout */ & 0x1FF) == 0) {
        rec->f09 = 1;
        *(u16 *)((u8 *)rec + 0xA) = 0; /* PS1-layout: halfword store over state and f0B */
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text", func_801029CC);
#endif

extern u32 D_80098844[]; /* the stored address of a table; incomplete array (as in the main unit), absolute addressing */
extern u8 D_80115934[];

s32 func_80102B50(StgRec *arg0) {
    StgTail348 *sub = (StgTail348 *)((u8 *)arg0 + 0x348); /* PS1-layout */
    u32 w = *(u32 *)((u8 *)arg0 + 0x35C); /* PS1-layout: the word over f35C and f35E */
    u32 cnt = w & 0x00FFFFFF; /* the low 24 bits are the damage; written 0x00FFFFFF so the PC lint does not take it for an OT-link mask */
    s16 i; /* narrow loop index: s32 changes 69 lines and shrinks the function from 600 to 588 bytes; asm: `sll a0,s0,16; sra a0,a0,16` narrows the counter (s0/a0) that an addiu steps */
    StgFx *fx;
    StgPos *pos;
    s32 r;

    if (cnt != 0) {
        if (w & 0x38000000) {
            arg0->fB2 = arg0->f6E;
            arg0->f6E -= cnt;
            if (arg0->f6E <= 0) {
                arg0->fB2 = -1;
                arg0->f6E = -1;
                arg0->sub.flags &= 0xFFF3;
                cnt = PS1_P(u8, PS1_P(u32, D_80098844[0])[arg0->f02])[0x19];
                for (i = 0; i < 4; i++) {
                    fx = (StgFx *)func_80031618();
                    if (fx == NULL) {
                        break;
                    }
                    fx->kind = 1;
                    fx->f2 = 0x83;
                    fx->f3 = 3;
                    fx->f1C = arg0->f180[D_80115934[i]].vx;
                    fx->f1E = arg0->f180[D_80115934[i]].vy - i * 12;
                    fx->f20 = arg0->f180[D_80115934[i]].vz;
                }
                arg0->f09 = 3;
                *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout: halfword over state and f0B */
            }
            if (sub->flags & 8) {
                sub->fA += cnt;
                if ((*(u32 *)((u8 *)sub + 0x14) & 0x20000000) || /* PS1-layout: word at 0x35C */
                    sub->fA >= PS1_P(u8, PS1_P(u32, D_80098844[0])[arg0->f02])[0x19]) {
                    pos = &arg0->pos;
                    func_8001A050(0xA2, pos);
                    r = func_80031F84(pos, (u8 *)sub + 0x1C, arg0->f56, 0); /* PS1-layout */
                    arg0->f56 = r + 0x800;
                    arg0->f09 = (r & 0xFFFF0000) ? 1 : 2;
                    sub->fA = 0;
                }
                *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout: halfword over state and f0B */
            } else {
                func_8001A050(0xA0, &arg0->pos);
            }
            arg0->f15E = 0x7FFF;
        } else {
            func_8001A050(0xA3, &arg0->pos);
        }
    }
    return 1;
}

void func_80032488(void *);
extern u8 D_800C4C48[]; /* main's scene record */
extern u32 D_80115938[];
typedef void StgFnScene(StgRec *, u8 *, s16 *);

/* An outer handler (ObjCall): the record is viewed in place from the ObjHdr parameter. */
/* Per-frame step of a stage object (an outer ObjCall handler; kind not shown): saves the previous position, fixed-point
 * position and rotation, copies fAC to fAD, runs the state handler D_80115938[f03] with the scene record D_800C4C48 and the
 * tail at +0x348, then restarts the animation when fAC changed (func_800322A8) or steps it (func_80032488). */
void func_80102DA8(ObjHdr *h) {
    u8 anim; /* a u8 local: as a u32 or an s32, 1 differing line (formlint) */

    ((StgMove *)h)->pos2 = ((StgMove *)h)->pos;
    ((StgMove *)h)->fix2 = ((StgMove *)h)->fix;
    ((StgMove *)h)->rot2 = ((StgMove *)h)->rot;
    ((StgRec *)h)->fAD = ((StgRec *)h)->fAC;
    PS1_FN(StgFnScene, D_80115938[((StgRec *)h)->f03])((StgRec *)h, D_800C4C48, (s16 *)((u8 *)h + 0x348) /* PS1-layout */);
    anim = ((StgRec *)h)->fAC;
    if (anim != ((StgRec *)h)->fAD) {
        func_800322A8((u8 *)h, anim, 0);
    } else {
        func_80032488((StgRec *)h);
    }
}

void func_8002C8CC(u8 *arg0, s32 arg1, s32 arg2, s32 arg3);

void func_80102E8C(StgRec *arg0, u8 *arg1, s16 *arg2) {
    s32 state = arg0->f08; /* signed: the original's slti; a u8 makes it sltiu */

    /* The compare chain (!= 1, < 2, == 0) is written out: a switch on f08 compiles to a different dispatch (10 lines off), and
     * f08++ stays in both arms (a shared increment changes the tail). */
    if (state != 1) {
        if (state < 2) {
            if (state == 0) {
                arg0->f00 |= 2;
                func_8002F9C4((u8 *)arg0, 0);
                arg0->f158 = 0x02000200;
                *(u32 *)((u8 *)arg0 + 0x15C) = 0x200; /* PS1-layout */
                arg0->f15E = 0x4210;
                arg0->fAC = 0x19;
                arg0->f78 = 0;
                arg0->fAD = 0xFF;
                arg0->f08++;
            }
        }
    } else {
        arg0->fAD = 0xFF;
        if (arg1[9] == 5) { /* PS1-layout */
            arg0->f08++;
        }
    }
    func_8002C8CC((u8 *)arg0, 0x28, 0x200, 0);
}

void func_80102F58(StgRec *arg0, u8 *arg1, s16 *arg2) {
    switch (arg0->f08) {
    case 0:
        arg0->f00 |= 2;
        func_8002F9C4((u8 *)arg0, 0);
        arg0->f158 = 0x02000200;
        *(u32 *)((u8 *)arg0 + 0x15C) = 0x200; /* PS1-layout */
        arg0->f15E = 0x4210;
        arg0->fAC = 9;
        arg0->f78 = 0;
        arg0->fAD = 0xFF;
        arg0->f08++;
        break;
    case 1:
        if (((u8 *)arg1)[9] == 5) {
            func_8002FEA4((u8 *)arg0, 0x80, 0, 0);
        }
        break;
    }
    func_8002C8CC((u8 *)arg0, 0x28, 0x200, 0);
}

void func_8002C8CC(u8 *arg0, s32 arg1, s32 arg2, s32 arg3);
extern u32 D_80115948[];

/* The state handlers of D_80115948 and D_80115960 take the record, a byte block (the handlers' arg1[7]) and a halfword counter
 * array (the handlers' *arg2 and arg2[1]), which their dispatchers pass on. */
typedef void StgFn3(StgRec *, u8 *, s16 *);

void func_80103028(StgRec *arg0, u8 *arg1, s16 *arg2) {
    PS1_FN(StgFn3, D_80115948[arg0->f08])(arg0, arg1, arg2);
    if (arg2[1] != 0) {
        func_8002C8CC((u8 *)arg0, 0x28, 0x200, 0);
    }
}

void func_80103098(StgRec *arg0, u8 *arg1, s16 *arg2) {
    switch (arg0->f09) {
    case 0:
        arg0->f00 |= 2;
        func_8002F9C4((u8 *)arg0, 0);
        arg0->f158 = 0x02000200;
        *(u32 *)&arg0->f15C = 0x200; /* PS1-layout */
        arg0->f15E = 0x4210;
        arg0->fAC = 0x10;
        arg0->f78 = 0;
        arg0->fAD = 0xFF;
        arg2[1] = 0;
        arg0->f09++;
        break;
    case 1:
        if (arg1[6] == 4) {
            arg0->f09 = 0;
            arg0->f08++;
        }
        break;
    }
}
