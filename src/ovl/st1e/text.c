#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "ovl/titlectl.h"
#include "plwork.h"
#include "stgreq_ids.h"
#include "objhdr.h"
#include "actoranim.h"

#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "scene.h"
#include "stgmove.h"
#include "ovl/stgrect.h"

extern u32 D_801098F0;
extern s16 D_801098F4;

extern u32 D_801098E8;
extern s16 D_801098EC;

extern u32 D_80109908;
extern s16 D_8010990C;
void func_8002D320(u32, u32, s32);
s32 func_8002D404(u32, s32, s32, u32);
extern u32 D_80109900;
extern s16 D_80109904;

void func_80101AF0(StgRec *r);
void func_80101C0C(StgRec *);

void func_800322A8(u8 *, s32, s32);
void func_8002F9C4(u8 *, u8 *);
void func_8002C8CC(u8 *actor, s32 flags8, s32 div64, s32 top2);

void func_80031824(u8 *arg0);
u8 *func_80031734(void);
void func_8002EE90(s32 a, s32 b);

extern s8 D_800B5320;
extern u32 D_80103DC8[], D_80103F3C[], D_80103F58[], D_8010403C[], D_801040C8[], D_801040E4[];

/* Proposed Stg_install_object_tables: stage set-up installs six object-table addresses
 * in scratchpad 0x58..0x6C and clears D_800B5320. No calls; table contents remain unnamed.
 * The entry caller is not resolved to a closed in-pool set. */
void func_801000AC(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(D_80103DC8);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(D_80103F3C);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(D_80103F58);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(D_8010403C);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(D_801040C8);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(D_801040E4);
    D_800B5320 = 0;
}

void func_8010028C(void);
extern u32 D_80104190[], D_80104238[], D_8010426C[], D_801043B8[];
extern u8 D_80104288[], D_801043A0[];
extern s8 D_800B55FE[];
extern s8 D_800C356D;
void func_80022FD4(u32 *tab);
void func_8002EA50(u8 *, s32);
void func_800371A0(u8 *, u8 *);
void func_8005DC10(s32);

/* Draw set-up of the title entry D_800C1B61 selects. The entry's rectangle (the stage rectangle table, include/ovl/stgrect.h) goes to scratchpad 0x40..0x47
 * (x, y, x + w, y + h as bytes, w and h as halfwords) and its word to 0x48, the clear area STAGE_CLEAR_FIRST to 0x4C, a word of the entry's table to 0x50. D_800B55FE is cleared first.
 * Then the spawn list (func_8002EA50) and the block and record the entry's tables name (func_800371A0) are started and func_8005DC10(0) runs and the controller's next step func_8010028C follows.
 * FUNCTIONAL: this C was MATCHING with the table word's address taken early, before the 0x48 store, only to steer the schedule (F354
 * early pointer, refused 2026-11-03); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit cf9cbcda5 is the
 * equivalence proof. */
#ifdef NON_MATCHING
void Stg_entry_setup(void) {
    s32 off;
    s32 x, y, w, h;
    s32 entry;
    u32 *extra;
    u8 *rect;
    off = D_800C1B61[0] * 8;
    rect = (u8 *)MEMMAP_PTR(STAGE_RECT_TABLE) + off; /* the entry's x byte is addressed through a pointer made before the call (the form that matches) */
    func_80022FD4(PS1_P(u32, D_80104190[D_800C1B61[0]]));
    w = STAGE_RECT_W(off);
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x44)) = w;
    h = STAGE_RECT_H(off);
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x46)) = h;
    x = *rect;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x40)) = x;
    y = STAGE_RECT_Y(off);
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x42)) = w + x;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x41)) = y;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x43)) = h + y;
    off = STAGE_RECT_WORD(off); /* from here the offset local holds the entry's word (the form that matches) */
    D_800B55FE[0] = 0;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)) = STAGE_CLEAR_FIRST;
    /* device: early table pointer (F354), refused 2026-11-03 */
    extra = &D_8010426C[D_800C1B61[0]];
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x48)) = off;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x50)) = *extra;
    func_8002EA50(PS1_P(u8, D_80104238[D_800C1B61[0]]), D_800C356D);
    entry = D_800C1B61[0];
    func_800371A0((u8 *)&D_801043A0[D_801043B8[entry] * 8], &D_80104288[entry * 40]);
    func_8005DC10(0);
    func_8010028C();
}
#else
INCLUDE_ASM("asm/us/ovl/st1e/nonmatchings/text", Stg_entry_setup);
#endif

extern u32 D_800989FC;
/* Clears the word D_800989FC. */
void func_8010028C(void) {
    D_800989FC = 0;
}

extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 D_8010440C[];
extern u8 D_800989F8[];
/* Proposed Stg_dispatch_entry_controller: uses the stage/entry bytes to select a
 * handler from D_8010440C and calls it on D_800989F8. No direct writes.
 * The rename waits for the same dispatch family in other overlays. */
void func_8010029C(void) {
    PS1_FN(StgFn, PS1_P(u32, D_8010440C[D_800C1B62[0]])[*(s8 *)&D_800C1B61])((StgRec *)D_800989F8);
}


/* When f04 is 0, calls func_8001DDE4(0x4C) and does f04++. */
void func_801002F0(StgRec *r) {
    if (r->f04 == 0) {
        func_8001DDE4(0x4C);
        r->f04 += 1;
    }
}

extern s16 D_800C3560;
extern s16 D_800C3562;
extern s16 D_800C3564;
extern s16 D_800C356A;
extern s8 D_800C356C;
extern u8 D_800C3570;
extern u8 D_800C3571;

/* Prepares a request for entry `value` of stage 0x1E for the scene handlers below.
 * Resets the position and request flags, with D_800C356C = -1 and both slot bytes = 0xFF.
 * The stage and entry bytes are identified by include/stgreq_ids.h. No calls. */
void Stg_request_entry(s32 value) {
    D_800C356C = -1;
    D_800C356E = 0x1E;
    D_800C356F = value;
    D_800C3560 = 0;
    D_800C3562 = 0;
    D_800C3564 = 0;
    D_800C356A = 0;
    D_800C356D = 0;
    D_800C3571 = 0xFF;
    D_800C3570 = 0xFF;
}

/* Scene-script step (like func_8010043C): at f10 == 0 calls Stg_request_entry(3), puts the object at ctl->obj in mode f09 = 4 (state 0, flag 2 set)
 * at the fixed position (0, 0, 0x06500000) and clears the flag 2 of the objects at f28 and f2C. */
void func_801003A0(StgRec *ctl) {
    StgRec *obj;
    s8 *flags;

    if (ctl->f10 == 0) {
        Stg_request_entry(3);
        obj = PS1_P(StgRec, ctl->f24);
        ((StgMove *)obj)->fix.z = 0x06500000;
        ((StgMove *)obj)->fix.x = 0;
        ((StgMove *)obj)->fix.y = 0;
        obj->f09 = 4;
        obj->state = 0;
        obj->f00 |= 2;
        /* the flag bytes are viewed as s8: through the u8 field the mask folds into an andi 0xFD (9 differing lines, score 630) where the original keeps -3 in a register */
        flags = PS1_P(s8, ctl->f28);
        *flags &= ~2;
        flags = PS1_P(s8, ctl->f2C);
        *flags &= ~2;
    }
}

/* Scene-script step (handler-table caller not visible in C): at f10 == 0 calls
 * Stg_request_entry(1), puts the objects at ctl->f28 and f2C into mode f09 = 0 and the object at
 * f30 into mode f09 = 2 (state 0, flag 2 set on all three); at f10 == 0xBA advances the
 * state of the object at f2C. */
void func_8010043C(StgRec *ctl) {
    StgRec *obj;
    StgRec *last;

    if (ctl->f10 == 0) {
        Stg_request_entry(1);
        obj = PS1_P(StgRec, ctl->f28);
        obj->f09 = 0;
        obj->state = 0;
        obj->f00 |= 2;
        /* NEEDED: caching ctl->f2C changes 13 listing lines, 188 -> 184 B (formlint) */
        obj = PS1_P(StgRec, ctl->f2C);
        obj->f09 = 0;
        obj->state = 0;
        obj->f00 |= 2;
        last = PS1_P(StgRec, ctl->f30);
        last->f09 = 2;
        last->state = 0;
        last->f00 |= 2;
    }
    if (ctl->f10 == 0xBA) {
        obj = PS1_P(StgRec, ctl->f2C);
        obj->state++;
    }
}

/* When f10 is 0, the record at f2C gets f09 = 1 and state = 0, and the record at f30 gets f09 = 2
 * and state = 0. */
void func_801004F8(StgRec *r) {
    StgRec *obj2C;
    StgRec *obj30;

    if (r->f10 == 0) {
        obj2C = PS1_P(StgRec, r->f2C);
        obj2C->f09 = 1;
        obj2C->state = 0;
        obj30 = PS1_P(StgRec, r->f30);
        obj30->f09 = 2;
        obj30->state = 0;
    }
}

/* When f10 is 0, the record at f2C gets f09 = 2 and state = 0, and the record at f30 gets f09 = 0
 * and state = 0. */
void func_80100530(StgRec *r) {
    StgRec *obj2C;
    StgRec *obj30;

    if (r->f10 == 0) {
        obj2C = PS1_P(StgRec, r->f2C);
        obj2C->f09 = 2;
        obj2C->state = 0;
        obj30 = PS1_P(StgRec, r->f30);
        obj30->f09 = 0;
        obj30->state = 0;
    }
}

/* When f10 is 0, clears mask 0x02 of f00 of the record at f2C and does state++ on the record at
 * f28. */
void func_80100568(StgRec *r) {
    StgRec *obj2C;
    StgRec *obj28;

    if (r->f10 == 0) {
        obj2C = PS1_P(StgRec, r->f2C);
        obj2C->f00 &= 0xFD;
        obj28 = PS1_P(StgRec, r->f28);
        obj28->state += 1;
    }
}

/* Two independent tests on f10. At 0 the record at f2C gets f09 = 0, state = 0 and mask 0x02 set
 * in f00, and the record at f30 gets f09 = 2 and state = 0. At 0x8C the f2C record does state++. */
void func_801005B0(StgRec *r) {
    StgRec *temp;

    if (r->f10 == 0) {
        temp = PS1_P(StgRec, r->f2C);
        temp->f09 = 0;
        temp->state = 0;
        temp->f00 = (u8)(temp->f00 | 2);
        temp = PS1_P(StgRec, r->f30);
        temp->f09 = 2;
        temp->state = 0;
    }
    if (r->f10 == 0x8C) {
        temp = PS1_P(StgRec, r->f2C);
        temp->state = (u8)(temp->state + 1);
    }
}

/* When f10 is 0, does state++ on the record at f28 and clears mask 0x02 of f00 of the record at
 * f2C. */
void func_8010061C(StgRec *r) {
    StgRec *obj28;
    StgRec *obj2C;

    if (r->f10 == 0) {
        obj28 = PS1_P(StgRec, r->f28);
        obj28->state += 1;
        obj2C = PS1_P(StgRec, r->f2C);
        obj2C->f00 &= 0xFD;
    }
}

/* Two independent tests on f10. At 0 the record at f2C gets f09 = 1, state = 0 and mask 0x02 set
 * in f00, the record at f28 gets f09 = 1 and state = 0, and the record at f30 gets f09 = 2 and
 * state = 0. At 0xBE the f28 record does state++. */
void func_80100664(StgRec *r) {
    StgRec *obj;
    StgRec *obj30;

    if (r->f10 == 0) {
        obj = PS1_P(StgRec, r->f2C);
        obj->f09 = 1;
        obj->state = 0;
        obj->f00 = (u8)(obj->f00 | 2);
        obj = PS1_P(StgRec, r->f28);
        obj->f09 = 1;
        obj->state = 0;
        obj30 = PS1_P(StgRec, r->f30);
        obj30->f09 = 2;
        obj30->state = 0;
    }
    if (r->f10 == 0xBE) {
        obj = PS1_P(StgRec, r->f28);
        obj->state = (u8)(obj->state + 1);
    }
}

/* When f10 is 0, the record at f28 gets f09 = 2, f1C = 0xFF8D0000, f24 = 0xFEE50000, state = 0 and
 * f56 = 0xCE4. */
void func_801006E0(StgRec *r) {
    StgRec *obj28;

    if (r->f10 == 0) {
        obj28 = PS1_P(StgRec, r->f28);
        obj28->f09 = 2;
        obj28->f1C = 0xFF8D0000; /* PS1-layout: the word at 0x1C, not named in StgRec */
        obj28->f24 = 0xFEE50000;
        obj28->state = 0;
        obj28->f56 = 0xCE4;
    }
}

/* Two independent tests on f10. At 0 the record at f2C gets f09 = 1 and state = 0, and the record
 * at f30 gets f09 = 2 and state = 0. At 0x23 the f28 record does state++. */
void func_80100720(StgRec *r) {
    StgRec *obj2C;
    StgRec *obj30;
    StgRec *obj28;

    if (r->f10 == 0) {
        obj2C = PS1_P(StgRec, r->f2C);
        obj2C->f09 = 1;
        obj2C->state = 0;
        obj30 = PS1_P(StgRec, r->f30);
        obj30->f09 = 2;
        obj30->state = 0;
    }
    if (r->f10 == 0x23) {
        obj28 = PS1_P(StgRec, r->f28);
        obj28->state += 1;
    }
}

/* When f10 is 0, the record at f2C gets f09 = 3 and state = 0, and the record at f30 gets f09 = 1
 * and state = 0. */
void func_80100780(StgRec *r) {
    StgRec *obj2C;
    StgRec *obj30;

    if (r->f10 == 0) {
        obj2C = PS1_P(StgRec, r->f2C);
        obj2C->f09 = 3;
        obj2C->state = 0;
        obj30 = PS1_P(StgRec, r->f30);
        obj30->f09 = 1;
        obj30->state = 0;
    }
}

/* Scene-script step (like func_801003A0): at f10 == 0 calls Stg_request_entry(2), puts the object at f24 into mode f09 = 1 (state 0, flag 2 set, fixed
 * position words 0xEC780000 / 0xF98E0000, f24 and f56 cleared), clears the flag 2 of the objects at f30, f28 and f2C and spawns 11 effect records (kind 1,
 * f02 = 0x2A, index i in f03, flag 0x20 in f06); at f10 == 0xBD puts that object back to mode 0 and calls func_8002EE90(0x100, 0x80). */
void func_801007B8(StgRec *ctl) {
    StgRec *obj;
    s8 *flags;
    StgRec *spawn;
    s32 i;

    if (ctl->f10 == 0) {
        Stg_request_entry(2);
        obj = PS1_P(StgRec, ctl->f24);
        obj->f09 = 1;
        obj->f1C = 0xEC780000;
        obj->state = 0;
        obj->f20 = 0xF98E0000;
        obj->f24 = 0;
        obj->f56 = 0;
        obj->f00 |= 2;
        /* the first flag byte is reached through obj (a second pointer local puts it in a0 instead of a1: 3 differing lines, score 15) */
        obj = PS1_P(StgRec, ctl->f30);
        *(s8 *)obj &= ~2;
        flags = PS1_P(s8, ctl->f28);
        *flags &= ~2;
        flags = PS1_P(s8, ctl->f2C);
        *flags &= ~2;
        i = 0;
        do {
            spawn = (StgRec *)func_80031734();
            if (spawn != NULL) {
                spawn->f00 = 1;
                spawn->f03 = i;
                spawn->f02 = 0x2A;
                spawn->f06 |= 0x20;
            }
            i += 1;
        } while (i < 0xB);
    }
    if (ctl->f10 == 0xBD) {
        obj = PS1_P(StgRec, ctl->f24);
        obj->f09 = 0;
        obj->state = 0;
        func_8002EE90(0x100, 0x80);
    }
}

/* When f10 is 0, sets mask 0x02 in byte 0 of each of the six records whose addresses are the words
 * at f34, f38, +0x3C, f40, +0x48 and +0x4C. */
void func_801008F0(StgRec *r) {
    if (r->f10 == 0) {
        *PS1_P(u8, r->f34) |= 2;
        *PS1_P(u8, *(u32 *)&r->f38) |= 2;
        *PS1_P(u8, *(u32 *)((u8 *)r + 0x3C)) |= 2;
        *PS1_P(u8, r->f40) |= 2;
        *PS1_P(u8, *(u32 *)((u8 *)r + 0x48)) |= 2;
        *PS1_P(u8, *(u32 *)((u8 *)r + 0x4C)) |= 2;
    }
}

/* Two independent tests on f10. At 0 the record at +0x50 gets mask 0x02 set in f00, and the record
 * at +0x44 gets f56 = 0x800, f1C = 0xF4480000 and mask 0x02 set in f00. At 0xD2 both of those
 * records get f09 = 1 and state = 0. */
void func_80100998(StgRec *r) {
    StgRec *obj;

    /* NEEDED: caching r->f10 changes 6 listing lines, unchanged 124 B (formlint). */
    if (r->f10 == 0) {
        obj = PS1_P(StgRec, *(u32 *)((u8 *)r + 0x50) /* PS1-layout */);
        obj->f00 |= 2;
        obj = PS1_P(StgRec, *(u32 *)((u8 *)r + 0x44) /* PS1-layout */);
        obj->f56 = 0x800;
        obj->f1C = 0xF4480000;
        obj->f00 |= 2;
    }
    if (r->f10 == 0xD2) {
        obj = PS1_P(StgRec, *(u32 *)((u8 *)r + 0x50) /* PS1-layout */);
        obj->f09 = 1;
        obj->state = 0;
        obj = PS1_P(StgRec, *(u32 *)((u8 *)r + 0x44) /* PS1-layout */);
        obj->f09 = 1;
        obj->state = 0;
    }
}

/* Two independent tests on f10. At 0 the record at f44 gets f56 = 0x4B0 and f1C = 0xF1DC0000, and
 * the record at f24 gets f09 = 2, f1C = 0xFC180000, f20 = 0xE8900000, its own f24 = 0xD5080000,
 * state = 0 and f56 = 0xF0A. At 0x59 the f24 record gets f09 = 0 and state = 0. */
void func_80100A14(StgRec *r) {
    StgRec *obj;
    StgRec *obj24;

    if (r->f10 == 0) {
        obj = PS1_P(StgRec, *(u32 *)&r->f44);
        obj->f56 = 0x4B0;
        obj->f1C = 0xF1DC0000; /* PS1-layout: the word at 0x1C, not named in StgRec */
        obj24 = PS1_P(StgRec, r->f24);
        obj24->f09 = 2;
        obj24->f1C = 0xFC180000; /* PS1-layout: the word at 0x1C, not named in StgRec */
        obj24->f20 = 0xE8900000;
        obj24->f24 = 0xD5080000;
        obj24->state = 0;
        obj24->f56 = 0xF0A;
    }
    if (r->f10 == 0x59) {
        obj = PS1_P(StgRec, r->f24);
        obj->f09 = 0;
        obj->state = 0;
    }
}

/* Scene-script step (like func_8010043C): at f10 == 0 calls Stg_request_entry(1), clears the flag 2 of the nine objects at f34, f38, f3C, f40, f48, f4C, f44, f50 and f24
 * and puts the objects at f28, f2C and obj2 into modes f09 = 3, 1 and 2 (state 0, flag 2 set; the one at f28 also gets the fixed
 * words 0xFFA10000 and 0xFFA40000 at f1C and f20). At f10 == 0x78 the object at f28 goes to state 3. */
void func_80100A90(TitleCtl *ctl) {
    StgRec *obj;
    StgRec *last;

    if (ctl->f10 == 0) {
        Stg_request_entry(1);
        /* the flag bytes are viewed as s8, as in func_801003A0 */
        *PS1_P(s8, ctl->f34) &= ~2;
        *PS1_P(s8, ctl->f38) &= ~2;
        *PS1_P(s8, ctl->f3C) &= ~2;
        *PS1_P(s8, ctl->f40) &= ~2;
        *PS1_P(s8, ctl->f48) &= ~2;
        *PS1_P(s8, ctl->f4C) &= ~2;
        *PS1_P(s8, ctl->f44) &= ~2;
        *PS1_P(s8, ctl->f50) &= ~2;
        *PS1_P(s8, ctl->obj) &= ~2;
        /* NEEDED: caching ctl->f28 changes 31 listing lines, 412 -> 404 B (formlint) */
        obj = PS1_P(StgRec, ctl->f28);
        obj->f09 = 3;
        obj->state = 0;
        obj->f1C = 0xFFA10000;
        obj->f00 |= 2;
        obj->f20 = 0xFFA40000;
        obj = PS1_P(StgRec, ctl->f2C);
        obj->f09 = 1;
        obj->state = 0;
        obj->f00 |= 2;
        last = PS1_P(StgRec, ctl->obj2);
        last->f09 = 2;
        last->state = 0;
        last->f00 |= 2;
    }
    if (ctl->f10 == 0x78) {
        obj = PS1_P(StgRec, ctl->f28);
        obj->state = 3;
    }
}

/* When f10 is 0, the record at f2C gets f09 = 4 and state = 0, and the record at f30 gets f09 = 2
 * and state = 0. */
void func_80100C2C(StgRec *r) {
    StgRec *obj2C;
    StgRec *obj30;

    if (r->f10 == 0) {
        obj2C = PS1_P(StgRec, r->f2C);
        obj2C->f09 = 4;
        obj2C->state = 0;
        obj30 = PS1_P(StgRec, r->f30);
        obj30->f09 = 2;
        obj30->state = 0;
    }
}

/* When f10 is 0, the record at f28 gets f09 = 4, f1C = 0xFFB90000, state = 0 and f20 = 0xFF9F0000. */
void func_80100C64(StgRec *r) {
    StgRec *obj28;

    if (r->f10 == 0) {
        obj28 = PS1_P(StgRec, r->f28);
        obj28->f09 = 4;
        obj28->f1C = 0xFFB90000; /* PS1-layout: the word at 0x1C, not named in StgRec */
        obj28->state = 0;
        obj28->f20 = 0xFF9F0000;
    }
}

/* Independent tests on f10, each acting on the records at f2C and f30. At 0 they get f09 = 5 and
 * 3, state = 0 and f0D = 1. At 0x3C f0D = 0 on both. At 0x55 f0D = 1 on both. At 0x67 f0D = 0 on
 * the f30 record only, and at 0x69 on the f2C record only. At 0x71 the f30 record gets f0E = 0 and
 * f09 = 4. */
void func_80100C9C(StgRec *r) {
    StgRec *obj;

    /* NEEDED: caching r->f10 changes 20 listing lines, 232 -> 204 B (formlint). */
    if (r->f10 == 0) {
        /* NEEDED: caching r->f2C changes 12 listing lines, 232 -> 208 B (formlint). */
        obj = PS1_P(StgRec, r->f2C);
        obj->f09 = 5;
        obj->state = 0;
        obj->f0D = 1;
        /* NEEDED: caching r->f30 changes 14 listing lines, 232 -> 204 B (formlint). */
        obj = PS1_P(StgRec, r->f30);
        obj->f09 = 3;
        obj->state = 0;
        obj->f0D = 1;
    }
    if (r->f10 == 0x3C) {
        obj = PS1_P(StgRec, r->f2C);
        obj->f0D = 0;
        obj = PS1_P(StgRec, r->f30);
        obj->f0D = 0;
    }
    if (r->f10 == 0x55) {
        obj = PS1_P(StgRec, r->f2C);
        obj->f0D = 1;
        obj = PS1_P(StgRec, r->f30);
        obj->f0D = 1;
    }
    if (r->f10 == 0x67) {
        obj = PS1_P(StgRec, r->f30);
        obj->f0D = 0;
    }
    if (r->f10 == 0x69) {
        obj = PS1_P(StgRec, r->f2C);
        obj->f0D = 0;
    }
    if (r->f10 == 0x71) {
        obj = PS1_P(StgRec, r->f30);
        obj->f0E = 0;
        obj->f09 = 4;
    }
}

void Stg_request_entry(s32);

/* Proposed Stg_reset_linked_records (FUNCTIONAL): at f10 == 0 requests entry 5 of
 * stage 0x1E, clears mask 0x02 in three linked records and resets the f24 record.
 * The linked actors and their game roles are unknown; this prepares a request, not a timer. */
#ifdef NON_MATCHING
void func_80100D84(StgRec *rec) {
    StgRec *child;
    u32 child_address;

    if (rec->f10 == 0) {
        Stg_request_entry(5);
        child_address = rec->f2C;
        *(s8 *)PS1_P(u8, child_address) &= ~2;
        child_address = rec->f28;
        *(s8 *)PS1_P(u8, child_address) &= ~2;
        child_address = rec->f30;
        *(s8 *)PS1_P(u8, child_address) &= ~2;
        child = PS1_P(StgRec, rec->f24);
        child->f09 = 3;
        child->f15C = 0x20;
        ((u16 *)&child->f158)[1] = 0x20; /* PS1-layout: the half-word at 0x15A */
        ((u16 *)&child->f158)[0] = 0x20; /* PS1-layout: the half-word at 0x158 */
        child->f1C = 0xFED40000;
        child->f20 = 0xFE700000;
        child->state = 0;
        child->f24 = 0;
        child->f56 = 0xDAC;
        child->f00 |= 2;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st1e/nonmatchings/text", func_80100D84);
#endif

/* When f10 is 0, calls Stg_request_entry(3), then the record at f24 gets f09 = 2, f15C and both
 * halfwords of f158 = 0x200, f20 = 0xFEA20000, state = 0, f1C = 0, its own f24 = 0x0FA00000 and
 * f56 = 0. */
void func_80100E60(StgRec *r) {
    StgRec *obj24;

    if (r->f10 == 0) {
        Stg_request_entry(3);
        obj24 = PS1_P(StgRec, r->f24);
        obj24->f09 = 2;
        obj24->f15C = 0x200;
        /* NEEDED: caching obj24->f158 changes 11 listing lines, 116 -> 128 B (formlint). */
        ((u16 *)&obj24->f158)[1] = 0x200; /* PS1-layout: the half-word at 0x15A, the top half of f158 */
        ((u16 *)&obj24->f158)[0] = 0x200; /* PS1-layout: the half-word at 0x158, the bottom half of f158 */
        obj24->f20 = 0xFEA20000;
        obj24->state = 0;
        obj24->f1C = 0;
        obj24->f24 = 0x0FA00000;
        obj24->f56 = 0;
    }
}

void Cd_enqueue_4_id(u32);
void Cd_enqueue_6(s32);
s32 Cd_is_busy(void);
void func_80017C30(u32);
void func_8001D854(u8);
s32 func_8001D878(void);
u8 *func_80031618(void);
extern u8 D_80098788;
extern u8 D_80098840;
extern s16 D_80098A72;
extern u16 D_800AD146;
extern u8 D_800BBA90[];

/* Step sequence on f05. Case 0 calls func_80017C30(0xB) and does f05++. The other steps do f05++
 * only once their wait passes. Case 1 waits for D_80098A72 == 0, then clears mask 0x02 in byte 0
 * of the record at f24, clears mask 0x03 of D_800BBA90[0] and calls Cd_enqueue_6(0xCB). Case 2
 * waits for Cd_is_busy() == 0, then calls Cd_enqueue_4_id(0x20010000) and sets D_800AD146 = 0x64.
 * Case 3 waits for func_8001D878() != 0, fills a func_80031618 record (kind 1, f2 0x22, f3 0, mask
 * 0x20 in f06) only if one came back, and calls func_80017C30(2) either way. Case 5 does not wait:
 * D_80098840 = 1, func_8001D854(0x40). Case 6 waits for D_80098788 == 0, then sets D_80098840 = 4,
 * D_800AD146 = 0x7F and calls func_80017C30(0xB). Case 7 waits for D_80098A72 == 0 and does f04++
 * instead of f05++. Case 4 does nothing. */
void func_80100ED4(StgRec *r) {
    StgFx *fx;

    switch (r->f05) {
    case 0:
        func_80017C30(0xB);
        r->f05++;
        break;
    case 1:
        if (D_80098A72 == 0) {
            *PS1_P(u8, r->f24) &= 0xFD;
            D_800BBA90[0] &= 0xFC;
            Cd_enqueue_6(0xCB);
            r->f05++;
        }
        break;
    case 2:
        if (Cd_is_busy() == 0) {
            Cd_enqueue_4_id(0x20010000);
            D_800AD146 = 0x64;
            r->f05++;
        }
        break;
    case 3:
        if (func_8001D878() != 0) {
            fx = (StgFx *)func_80031618();
            if (fx != NULL) {
                fx->kind = 1;
                fx->f2 = 0x22;
                fx->f3 = 0;
                fx->f06 |= 0x20;
            }
            func_80017C30(2);
            r->f05++;
        }
        break;
    case 5:
        D_80098840 = 1;
        func_8001D854(0x40);
        r->f05++;
        break;
    case 6:
        if (D_80098788 == 0) {
            D_80098840 = 4;
            D_800AD146 = 0x7F;
            func_80017C30(0xB);
            r->f05++;
        }
        break;
    case 7:
        if (D_80098A72 == 0) {
            r->f04++;
        }
        break;
    default:
        break;
    }
}

void func_8001E6C0(s32, s32, s32);
u8 *func_8001EAE8(u8 *);
void func_8001F20C(u8 *, u8 *);
u8 *func_800316BC(void);
extern u8 D_8010444C[];
extern u8 D_8010487C[];
extern u8 D_8010496C[];

/* Starts the scene script in state 3 of func_80101158: moves the camera toward zero,
 * installs D_8010496C with its stop word D_8010444C, and spawns the twelve rows of
 * D_8010487C. Also allocates a kind-6 effect with mask 0x20 set in f06. */
void Stg_start_scene_script(TitleCtl *ctl) { /* ctl is unused; func_80101158 passes its controller. */
    u8 *spawn_row;
    s32 i;
    u8 *fx;

    func_8001E6C0(0, 0, 0);
    i = 0;
    func_8001F20C(D_8010496C, D_8010444C);
    spawn_row = D_8010487C;
    do {
        func_8001EAE8(spawn_row);
        i += 1;
        spawn_row += 0x14;
    } while (i < 0xC);
    fx = func_800316BC();
    if (fx != NULL) {
        fx[0] = 1; /* PS1-layout */
        fx[2] = 6; /* PS1-layout */
        fx[0xF] = 0; /* PS1-layout */
        fx[6] |= 0x20; /* PS1-layout */
    }
}

/* Proposed Scene_call_active_handler: unless f08 is 0xFF, calls word 1 of the
 * callback table at fA4 on this record. Used by the scene controller; no direct writes.
 * The callback family has copies outside this pool. */
void func_80101118(StgHdlRec *rec) {
    if (rec->f08 != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, rec->fA4)[1])(rec);
    }
}

void Cd_enqueue_2(s32, s32, s32);
void func_8001EC0C(void);
void func_8001F070(void);
s32 func_80042238(u8 *);
void func_80042314(u8 *);

/* Proposed Stg_step_scene_controller. The caller is not resolved to a closed
 * in-pool source set, so the function keeps its address name. */

/* Intro sequence of the title controller (a switch on the state byte): state 0 waits for func_80042238, clears the low two
 * bits of the player's f00 and starts the sound request 0x2000001D; state 1 waits for func_8001D878 and arms a 30-frame
 * countdown (f0C); state 2 counts it down and plays func_80017C30 with 2; state 3 runs Stg_start_scene_script for the controller; state
 * 4 waits for D_80098A72 to be zero and the callback's first byte to be 0xFF and plays func_80017C30 with 0xB; state 5 runs
 * func_80101118, func_8001EC0C and func_8001F070 and, when the state is still 5 and D_80098A72 is zero, hands over to the
 * next scene: it sets D_800C356C to 2 and D_800C356E to 0x15 (the requested stage), clears D_800C3560.. and the related scene bytes, resets f00,
 * queues Cd_enqueue_2 and calls func_80042314 for the player with its f00 bit 0 set. */
void func_80101158(TitleCtl *ctl) {
    switch (ctl->state) {
    case 0:
        if (func_80042238(D_800B51B0) != 0) {
            ((PL_WORK *)D_800B51B0)->f00 &= 0xFC;
            Cd_enqueue_4_id(0x2000001D);
            ctl->state++;
        }
        return;
    case 1:
        if (func_8001D878() != 0) {
            ctl->f0C = 0x1E;
            ctl->state++;
        }
        return;
    case 2:
        if (--ctl->f0C == 0) {
            func_80017C30(2);
            ctl->state++;
        }
        return;
    case 3:
        Stg_start_scene_script(ctl);
        ctl->state++;
        /* fall through */
    case 4:
        if (D_80098A72 == 0 && *PS1_P(u8, ctl->cb) == 0xFF) {
            func_80017C30(0xB);
            ctl->state++;
        }
        /* fall through */
    case 5:
        func_80101118((StgHdlRec *)ctl);
        func_8001EC0C();
        func_8001F070();
        if (ctl->state == 5 && D_80098A72 == 0) {
            D_800C356C = 2;
            D_800C356E = 0x15;
            D_800C356F = 0;
            D_800C3560 = 0;
            D_800C3562 = 0;
            D_800C3564 = 0;
            D_800C356A = 0;
            D_800C356D = 0;
            D_800C3571 = 0xFF;
            D_800C3570 = 0xFF;
            ctl->f00 = 0;
            Cd_enqueue_2(0, 1, 0);
            ((PL_WORK *)D_800B51B0)->f00 |= 1;
            func_80042314(D_800B51B0);
        }
        return;
    default:
        return;
    }
}

/* Effect-object step. When f08 is 0 it runs func_8002F9C4(rec, 0), sets f158 = 0x02000200 and the
 * word over f15C and f15E = 0x42100200, calls func_800322A8(rec, 1, 0) and does f08++. Every call
 * then runs func_80030150 on the fixed-point position and pos and func_80032488, and calls
 * func_8002C8CC(rec, 0x32, 0x2AB, 0) when mask 0x02 of f00 is set. */
#ifdef NON_MATCHING
void func_80101350(ObjHdr *h) {
    if (((StgRec *)h)->f08 == 0) {
        func_8002F9C4((u8 *)h, 0);
        ((StgRec *)h)->f158 = 0x02000200;
        /* device: cast word store at +0x15C, refused 2026-11-04 */
        *(u32 *)((u8 *)h + 0x15C) = 0x42100200; /* PS1-layout */
        func_800322A8((u8 *)h, 1, 0);
        ((StgRec *)h)->f08++;
    }
    func_80030150(((StgMotionArr *)h)->fix.values, ((StgMotionArr *)h)->pos.values);
    func_80032488((void *)h);
    if (((StgRec *)h)->f00 & 2) {
        func_8002C8CC((u8 *)h, 0x32, 0x2AB, 0);
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st1e/nonmatchings/text", func_80101350);
#endif

/* Same body as func_80101350. When f08 is 0 it runs func_8002F9C4(rec, 0), sets f158 = 0x02000200
 * and the word over f15C and f15E = 0x42100200, calls func_800322A8(rec, 1, 0) and does f08++.
 * Every call then runs func_80030150 and func_80032488, and calls func_8002C8CC(rec, 0x32, 0x2AB,
 * 0) when mask 0x02 of f00 is set. */
#ifdef NON_MATCHING
void func_801013FC(ObjHdr *h) {
    if (((StgRec *)h)->f08 == 0) {
        func_8002F9C4((u8 *)h, 0);
        ((StgRec *)h)->f158 = 0x02000200;
        /* device: cast word store at +0x15C, refused 2026-11-04 */
        *(u32 *)((u8 *)h + 0x15C) = 0x42100200; /* PS1-layout */
        func_800322A8((u8 *)h, 1, 0);
        ((StgRec *)h)->f08++;
    }
    func_80030150(((StgMotionArr *)h)->fix.values, ((StgMotionArr *)h)->pos.values);
    func_80032488((void *)h);
    if (((StgRec *)h)->f00 & 2) {
        func_8002C8CC((u8 *)h, 0x32, 0x2AB, 0);
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st1e/nonmatchings/text", func_801013FC);
#endif

/* Same body as func_80101350. When f08 is 0 it runs func_8002F9C4(rec, 0), sets f158 = 0x02000200
 * and the word over f15C and f15E = 0x42100200, calls func_800322A8(rec, 1, 0) and does f08++.
 * Every call then runs func_80030150 and func_80032488, and calls func_8002C8CC(rec, 0x32, 0x2AB,
 * 0) when mask 0x02 of f00 is set. */
#ifdef NON_MATCHING
void func_801014A8(ObjHdr *h) {
    if (((StgRec *)h)->f08 == 0) {
        func_8002F9C4((u8 *)h, 0);
        ((StgRec *)h)->f158 = 0x02000200;
        /* device: cast word store at +0x15C, refused 2026-11-04 */
        *(u32 *)((u8 *)h + 0x15C) = 0x42100200; /* PS1-layout */
        func_800322A8((u8 *)h, 1, 0);
        ((StgRec *)h)->f08++;
    }
    func_80030150(((StgMotionArr *)h)->fix.values, ((StgMotionArr *)h)->pos.values);
    func_80032488((void *)h);
    if (((StgRec *)h)->f00 & 2) {
        func_8002C8CC((u8 *)h, 0x32, 0x2AB, 0);
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st1e/nonmatchings/text", func_801014A8);
#endif

/* Same body as func_80101350. When f08 is 0 it runs func_8002F9C4(rec, 0), sets f158 = 0x02000200
 * and the word over f15C and f15E = 0x42100200, calls func_800322A8(rec, 1, 0) and does f08++.
 * Every call then runs func_80030150 and func_80032488, and calls func_8002C8CC(rec, 0x32, 0x2AB,
 * 0) when mask 0x02 of f00 is set. */
#ifdef NON_MATCHING
void func_80101554(ObjHdr *h) {
    if (((StgRec *)h)->f08 == 0) {
        func_8002F9C4((u8 *)h, 0);
        ((StgRec *)h)->f158 = 0x02000200;
        /* device: cast word store at +0x15C, refused 2026-11-04 */
        *(u32 *)((u8 *)h + 0x15C) = 0x42100200; /* PS1-layout */
        func_800322A8((u8 *)h, 1, 0);
        ((StgRec *)h)->f08++;
    }
    func_80030150(((StgMotionArr *)h)->fix.values, ((StgMotionArr *)h)->pos.values);
    func_80032488((void *)h);
    if (((StgRec *)h)->f00 & 2) {
        func_8002C8CC((u8 *)h, 0x32, 0x2AB, 0);
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st1e/nonmatchings/text", func_80101554);
#endif

/* Effect-object step. When f08 is 0 it runs func_8002F9C4(rec, 0), sets f158 = 0x02000200 and the
 * word over f15C and f15E = 0x42100200 and does f08++. Independently, while state is 0 it calls
 * func_800322A8(rec, 0, 0) if f09 is 0, else func_800322A8(rec, 1, 0), and does state++. Every
 * call then runs func_80030150 and func_80032488, and calls func_8002C8CC(rec, 0x32, 0x2AB, 0)
 * when mask 0x02 of f00 is set. */
#ifdef NON_MATCHING
void func_80101600(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;


    if (rec->f08 == 0) {
        func_8002F9C4((u8 *)rec, (u8 *)0);
        rec->f158 = 0x02000200;
        /* device: cast word store at +0x15C, refused 2026-11-04 */
        *(u32 *)((u8 *)rec + 0x15C) = 0x42100200; /* PS1-layout: a word over f15C and f15E; matching: one word store for the brightness (separate halfword stores change nine listing lines and add 4 bytes) */
        rec->f08 += 1;
    }
    if (rec->f09 == 0) { /* matching: the state test, call and increment are repeated in each arm (hoisting the test and using one call with arg0->f09 != 0 changes 27 listing lines and shrinks the function from 236 to 208 bytes) */
        if (rec->state == 0) {
            func_800322A8((u8 *)rec, 0, 0);
            rec->state += 1;
        }
    } else {
        if (rec->state == 0) {
            func_800322A8((u8 *)rec, 1, 0);
            rec->state += 1;
        }
    }
    func_80030150(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
    func_80032488(rec);
    if (rec->f00 & 2) {
        func_8002C8CC((u8 *)rec, 0x32, 0x2AB, 0);
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st1e/nonmatchings/text", func_80101600);
#endif

/* Same body as func_80101350. When f08 is 0 it runs func_8002F9C4(rec, 0), sets f158 = 0x02000200
 * and the word over f15C and f15E = 0x42100200, calls func_800322A8(rec, 1, 0) and does f08++.
 * Every call then runs func_80030150 and func_80032488, and calls func_8002C8CC(rec, 0x32, 0x2AB,
 * 0) when mask 0x02 of f00 is set. */
#ifdef NON_MATCHING
void func_801016EC(ObjHdr *h) {
    if (((StgRec *)h)->f08 == 0) {
        func_8002F9C4((u8 *)h, 0);
        ((StgRec *)h)->f158 = 0x02000200;
        /* device: cast word store at +0x15C, refused 2026-11-04 */
        *(u32 *)((u8 *)h + 0x15C) = 0x42100200; /* PS1-layout */
        func_800322A8((u8 *)h, 1, 0);
        ((StgRec *)h)->f08++;
    }
    func_80030150(((StgMotionArr *)h)->fix.values, ((StgMotionArr *)h)->pos.values);
    func_80032488((void *)h);
    if (((StgRec *)h)->f00 & 2) {
        func_8002C8CC((u8 *)h, 0x32, 0x2AB, 0);
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st1e/nonmatchings/text", func_801016EC);
#endif

/* Same body as func_80101350. When f08 is 0 it runs func_8002F9C4(rec, 0), sets f158 = 0x02000200
 * and the word over f15C and f15E = 0x42100200, calls func_800322A8(rec, 1, 0) and does f08++.
 * Every call then runs func_80030150 and func_80032488, and calls func_8002C8CC(rec, 0x32, 0x2AB,
 * 0) when mask 0x02 of f00 is set. */
#ifdef NON_MATCHING
void func_80101798(ObjHdr *h) {
    if (((StgRec *)h)->f08 == 0) {
        func_8002F9C4((u8 *)h, 0);
        ((StgRec *)h)->f158 = 0x02000200;
        /* device: cast word store at +0x15C, refused 2026-11-04 */
        *(u32 *)((u8 *)h + 0x15C) = 0x42100200; /* PS1-layout */
        func_800322A8((u8 *)h, 1, 0);
        ((StgRec *)h)->f08++;
    }
    func_80030150(((StgMotionArr *)h)->fix.values, ((StgMotionArr *)h)->pos.values);
    func_80032488((void *)h);
    if (((StgRec *)h)->f00 & 2) {
        func_8002C8CC((u8 *)h, 0x32, 0x2AB, 0);
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st1e/nonmatchings/text", func_80101798);
#endif

/* Same body as func_80101600. When f08 is 0 it runs func_8002F9C4(rec, 0), sets f158 = 0x02000200
 * and the word over f15C and f15E = 0x42100200 and does f08++. Independently, while state is 0 it
 * calls func_800322A8(rec, 0, 0) if f09 is 0, else func_800322A8(rec, 1, 0), and does state++.
 * Every call then runs func_80030150 and func_80032488, and calls func_8002C8CC(rec, 0x32, 0x2AB,
 * 0) when mask 0x02 of f00 is set. */
#ifdef NON_MATCHING
void func_80101844(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;


    if (rec->f08 == 0) {
        func_8002F9C4((u8 *)rec, (u8 *)0);
        rec->f158 = 0x02000200;
        /* device: cast word store at +0x15C, refused 2026-11-04 */
        *(u32 *)((u8 *)rec + 0x15C) = 0x42100200; /* PS1-layout: a word over f15C and f15E */
        rec->f08 += 1;
    }
    if (rec->f09 == 0) {
        if (rec->state == 0) {
            func_800322A8((u8 *)rec, 0, 0);
            rec->state += 1;
        }
    } else {
        if (rec->state == 0) {
            func_800322A8((u8 *)rec, 1, 0);
            rec->state += 1;
        }
    }
    func_80030150(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
    func_80032488(rec);
    if (rec->f00 & 2) {
        func_8002C8CC((u8 *)rec, 0x32, 0x2AB, 0);
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st1e/nonmatchings/text", func_80101844);
#endif

u8 *func_80031518(void);
/* Proposed Stg_spawn_radial_effect: allocates a kind-0x38 record, storing its center
 * x/z, heading, radial speed and zero radius for func_801019C0. Returns NULL if full.
 * The spawn caller is not resolved to a closed in-pool set. */
#ifdef NON_MATCHING
StgRec *func_80101930(s32 *center_xz, s16 heading, s16 radial_speed, s8 variant) {
    s32 center_z;
    StgRec *effect = (StgRec *)func_80031518();

    if (effect != NULL) {
        effect->f02 = 0x38;
        effect->f03 = variant;
        effect->f00 |= 1;
        effect->fCC = center_xz[0];
        /* device: carry temp across a store, refused 2026-11-02 */
        center_z = center_xz[1]; /* read before the halfword stores: the target loads it in the delay slot of the first store */
        effect->fDC = 0;
        effect->fDE = heading;
        effect->fE0 = radial_speed;
        effect->fD4 = center_z;
    }
    return effect;
}
#else
INCLUDE_ASM("asm/us/ovl/st1e/nonmatchings/text", func_80101930);
#endif

/* Proposed Stg_step_radial_effect: each object-loop update grows the radius and
 * positions the effect around its saved x/z center using the heading's sine/cosine.
 * While f08 is zero, registers it, sets mask 0x06 and colour 0x808080, and increments f09.
 * Refreshes position/matrix; the object-loop caller is main, outside this pool. */
void func_801019C0(ObjHdr *obj) {
    VECTOR scale;
    u32 x, y, z;

    if (((StgRec *)obj)->f08 == 0) {
        ((StgRec *)obj)->f00 |= 6;
        func_8002F9C4((u8 *)obj, &((StgRec *)obj)->f03);
        ((StgRec *)obj)->fB4 = 0x808080;
        ((StgRec *)obj)->f09 = ((StgRec *)obj)->f09 + 1;
    }
    ((StgRec *)obj)->fDC = ((StgRec *)obj)->fDC + ((StgRec *)obj)->fE0;
    ((StgRec *)obj)->f1C = ((u32)(((StgRec *)obj)->fCC) << 16) + ((StgRec *)obj)->fDC * rsin(((StgRec *)obj)->fDE) * 16;
    ((StgRec *)obj)->f24 = ((u32)(((StgRec *)obj)->fD4) << 16) + ((StgRec *)obj)->fDC * rcos(((StgRec *)obj)->fDE) * 16;
    ((StgRec *)obj)->f90 = 0;
    ((StgRec *)obj)->f98 = 0;
    ((StgRec *)obj)->fA0 = 0;
    *(s32 *)((u8 *)obj + 0xA4) = 0; /* PS1-layout: one word over fA4..fA7 */
    ((StgRec *)obj)->fA8 = 0;
    ((StgRec *)obj)->f20 = (u32)(((StgRec *)obj)->fD0) << 16;
    y = ((u16 *)&((StgRec *)obj)->f20)[1];
    ((StgRec *)obj)->pos.y = y;
    ((StgRec *)obj)->fAE = y;
    ((StgRec *)obj)->f8C = 0x1000;
    ((StgRec *)obj)->f94 = 0x1000;
    ((StgRec *)obj)->f9C = 0x1000;
    x = ((u16 *)&((StgRec *)obj)->f1C)[1];
    z = ((u16 *)&((StgRec *)obj)->f24)[1];
    ((StgRec *)obj)->pos.x = x;
    *(s16 *)((u8 *)obj + 0xAC) = x; /* PS1-layout */
    ((StgRec *)obj)->pos.z = z;
    ((StgRec *)obj)->fB0 = z;
    scale.vz = 0x1000;
    scale.vy = 0x1000;
    scale.vx = 0x1000;
    ScaleMatrix((MATRIX *)((u8 *)obj + 0x8C) /* PS1-layout */, &scale); /* PS1-layout: the matrix inside the record (0x8C..0xA8) */
}

/* Init step. Runs func_8002F9C4(rec, 0), sets f158 = 0x02000200 and the word over f15C and f15E =
 * 0x42100200, calls func_800322A8(rec, 0, 0) and does f08++. */
#ifdef NON_MATCHING
void func_80101AF0(StgRec *r) {
    func_8002F9C4((u8 *)r, 0);
    r->f158 = 0x02000200;
    /* device: cast word store at +0x15C, refused 2026-11-04 */
    *(u32 *)((u8 *)r + 0x15C) = 0x42100200; /* PS1-layout: a word over f15C and f15E, one store */
    func_800322A8((u8 *)r, 0, 0);
    r->f08 += 1;
}
#else
INCLUDE_ASM("asm/us/ovl/st1e/nonmatchings/text", func_80101AF0);
#endif

/* Empty: the body does nothing. */
void func_80101B54(StgRec *r) {}


/* Calls func_8002FEA4(rec, 0x80, 0, 0). */
void func_80101B5C(StgRec *h) {
    u8 *p = (u8 *)h;
    func_8002FEA4(p, 0x80, 0, 0);
}

void func_8002FEA4(u8 *rec, s32 a, s32 b, s32 c);
/* Calls func_8002FEA4(rec, 0x100, 0, 0). */
void func_80101B84(StgRec *r) {
    func_8002FEA4((u8 *)r, 0x100, 0, 0);
}

/* Adds 0xFFFD38E4 to the word f20, adds 0xA to the s16 f56, then calls func_8002FEA4(rec, 0x80, 0,
 * 0). */
void func_80101BAC(StgRec *r) {
    r->f20 += 0xFFFD38E4;
    r->f56 += 0xA;
    func_8002FEA4((u8 *)r, 0x80, 0, 0);
}

/* Adds 0xFFF36886 to the word f24. */
void func_80101BF4(StgRec *r) {
    r->f24 += 0xFFF36886;
}

extern u32 D_80104A24[];

/* Calls the handler at D_80104A24[f09] with the record. Afterwards, when f0D is 0, runs
 * func_80030150 on the three words from 0x1C and pos, then func_80032488. */
void func_80101C0C(StgRec *rec) {
    PS1_FN(StgFn, D_80104A24[rec->f09])(rec);
    if (rec->f0D == 0) {
        func_80030150(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values); /* PS1-layout: three words from 0x1C */
        func_80032488((void *)rec);
    }
}

/* An object-loop handler (D_80103DC8[10][0], slot 0x58): main calls it through ObjCall; the slot is viewed as a StgRec. */
void func_80101C74(ObjHdr *h) {
    if (((StgRec *)h)->f08 == 0) {
        func_80101AF0((StgRec *)h);
    }
    func_80101C0C((StgRec *)h);
}

void func_80101E3C(StgRec *arg0);

/* Sets f158 = 0x02000200 and the word over f15C and f15E = 0x42100200, does f08++ and calls
 * func_80101E3C. */
#ifdef NON_MATCHING
void func_80101CB8(StgRec *r) {
    r->f158 = 0x02000200;
    /* device: cast word store at +0x15C, refused 2026-11-04 */
    *(u32 *)((u8 *)r + 0x15C) = 0x42100200; /* PS1-layout: a word over f15C and f15E, one store */
    r->f08 += 1;
    func_80101E3C(r);
}
#else
INCLUDE_ASM("asm/us/ovl/st1e/nonmatchings/text", func_80101CB8);
#endif

/* When state is 0, calls func_800322A8(rec, 2, 0x3B) and does state++. */
void func_80101CF8(StgRec *r) {
    if (r->state == 0) {
        func_800322A8((u8 *)r, 2, 0x3B);
        r->state++;
    }
}

/* When state is 0, calls func_800322A8(rec, 1, 0) and does state++. */
void func_80101D44(StgRec *r) {
    if (r->state == 0) {
        func_800322A8((u8 *)r, 1, 0);
        r->state++;
    }
}

/* When state is 0, calls func_800322A8(rec, 2, 0) and does state++. */
void func_80101D90(StgRec *r) {
    if (r->state == 0) {
        func_800322A8((u8 *)r, 2, 0);
        r->state++;
    }
}

/* When state is 0, calls func_800322A8(rec, 3, 0) and does state++. */
void func_80101DDC(StgRec *r) {
    if (r->state == 0) {
        func_800322A8((u8 *)r, 3, 0);
        r->state++;
    }
}

/* Adds 0x11C to the 16-bit field f58. */
void func_80101E28(StgRec *r) {
    r->f58 = (u16) (r->f58 + 0x11C);
}

extern u32 D_80104A38[];

/* When f0E and f0F differ as s8, runs func_8002F9C4(&f00, &f0E). Regardless, copies f0E to f0F,
 * then calls the handler at D_80104A38[f09] with the record. */
void func_80101E3C(StgRec *r) {
    if ((s8) r->f0E != (s8) r->f0F) {
        func_8002F9C4(&r->f00, &r->f0E);
    }
    r->f0F = r->f0E;
    PS1_FN(StgFn, D_80104A38[r->f09])(r);
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of func_80031824, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_80101EA4(StgRec *rec) {
    func_80031824((u8 *)rec);
}

void func_800334C4(StgRec *);
extern u32 D_80104A4C[];

/* Calls the handler at D_80104A4C[f08] with the record. Afterwards, only when f0D is 0, runs
 * func_80030150 on the three words from 0x1C and the three halfwords at 0x14. Then if f09 is 4 it
 * runs func_80032538 and func_800334C4 and returns, else it runs func_80032488. */
void func_80101EC4(ObjHdr *h) {
    PS1_FN(StgFn, D_80104A4C[((StgRec *)h)->f08])((StgRec *)h);
    if (((StgRec *)h)->f0D == 0) {
        func_80030150(((StgMotionArr *)h)->fix.values, ((StgMotionArr *)h)->pos.values); /* PS1-layout: three words from 0x1C, three halfwords at 0x14 */
        if (((StgRec *)h)->f09 == 4) {
            func_80032538((StgRec *)h);
            func_800334C4((StgRec *)h);
            return;
        }
        func_80032488((void *)(StgRec *)h);
    }
}

/* Clears the halfword D_801098EC, then calls func_8002D320(f88, 0x110010, func_8002D404(byte at
 * the address D_801098E8, 0x2A, 0x33, 6)). */
void func_80101F54(StgRec *r) {
    D_801098EC = 0;
    func_8002D320(r->f88, 0x110010, func_8002D404(*PS1_P(u8, D_801098E8), 0x2A, 0x33, 6));
}

/* Clears the halfword D_801098F4, then calls func_8002D320(f88, 0x130012, func_8002D404(byte at
 * the address D_801098F0, 0x2A, 0x33, 6)). */
void func_80101FB0(StgRec *r) {
    D_801098F4 = 0;
    func_8002D320(r->f88, 0x130012, func_8002D404(*PS1_P(u8, D_801098F0), 0x2A, 0x33, 6));
}

/* Two independent cursor updates. For each, dur is the halfword at +2 of the entry the cursor
 * (D_801098E8, then D_801098F0) points to, and nothing happens when dur is 0. A negative dur moves
 * the cursor by dur * 4 bytes and restarts it with func_80101F54 (then func_80101FB0). A positive
 * dur counts D_801098EC (then D_801098F4) up by one and, when it equals dur, moves the cursor on
 * by 4 and restarts it the same way. */
void func_8010200C(StgRec *r) {
    s16 dur;
    s16 cnt;

    dur = PS1_P(s16, D_801098E8)[1]; /* PS1-layout: duration halfword of the 4-byte entry */
    if (dur != 0) {
        if (dur < 0) {
            u32 *pos = &D_801098E8; /* read-modify-write through the global's address, as the original does (plain `D_801098E8 += ...` is cached) */

            *pos += dur * 4;
            func_80101F54(r); /* the call is written in each arm: cc1 cross-jumps the tails */
        } else {
            s16 *ctr = &D_801098EC; /* through the counter's address, as the original */

            cnt = *ctr + 1;
            *ctr = cnt;
            if (cnt == PS1_P(s16, D_801098E8)[1]) { /* PS1-layout: duration halfword */
                D_801098E8 += 4;
                func_80101F54(r);
            }
        }
    }
    dur = PS1_P(s16, D_801098F0)[1]; /* PS1-layout: duration halfword of the 4-byte entry */
    if (dur != 0) {
        if (dur < 0) {
            u32 *pos = &D_801098F0; /* read-modify-write through the global's address, as the original does (plain `D_801098F0 += ...` is cached) */

            *pos += dur * 4;
            func_80101FB0(r); /* the call is written in each arm: cc1 cross-jumps the tails */
        } else {
            s16 *ctr = &D_801098F4; /* through the counter's address, as the original */

            cnt = *ctr + 1;
            *ctr = cnt;
            if (cnt == PS1_P(s16, D_801098F0)[1]) { /* PS1-layout: duration halfword */
                D_801098F0 += 4;
                func_80101FB0(r);
            }
        }
    }
}

extern u8 D_800C4C48[];
extern s32 D_800C4C64;
extern u32 D_801098F8, D_801098FC, D_80109910, D_80109914;
extern u32 D_80104C54[], D_80104CA8[], D_80105098[], D_801050EC[];

/* One entry of the two trigger schedules (D_801098F8 and D_801098FC, D_80109910 and D_80109914 point into them; the stage sets them): f0's low byte is 0xFF at the end, f0 and f2 are the
 * scene keys a trigger waits for, f4 selects the table word to hand on. */
typedef struct {
    u16 f0;
    u16 f2;
    u16 f4;
} SceneEnt;
PS1_LAYOUT(SceneEnt, 6);

void func_8010200C(StgRec *arg0);
void func_80102818(StgRec *arg0);

/* Fires the entry the first cursor (D_801098F8) points at when its key equals the scene key (the halfword at the scene record's +8, then D_800C4C64) and the entry of the second (D_801098FC) when its key equals the
 * scene record's +8 and +0x1C, each with its own table and handler, and moves that cursor on by one entry (6 bytes); then runs func_8010200C. */
void func_80102134(StgRec *rec) {
    u8 *scene_rec;
    SceneEnt *entry;

    scene_rec = D_800C4C48;
    entry = PS1_P(SceneEnt, D_801098F8);
    if ((*(u8 *)&entry->f0 != 0xFF) && (entry->f0 == *(u16 *)(D_800C4C48 + 8)) && ((s32)entry->f2 == D_800C4C64)) { /* PS1-layout: byte 0 of f0, the scene record's key halfword (+8, +9) */
        D_801098E8 = D_80104C54[entry->f4];
        func_80101F54(rec);
        D_801098F8 += 6;
    }
    entry = PS1_P(SceneEnt, D_801098FC);
    if ((*(u8 *)&entry->f0 != 0xFF) && (entry->f0 == *(u16 *)&scene_rec[8]) && ((s32)entry->f2 == *(s32 *)&scene_rec[0x1C])) { /* PS1-layout */
        D_801098F0 = D_80104CA8[entry->f4];
        func_80101FB0(rec);
        D_801098FC += 6;
    }
    func_8010200C(rec);
}

extern u32 D_801098F8, D_801098FC;
extern u8 D_80104CFC[], D_80104D8C[];

/* Init handler: clears the stage record's scratch state (func_8002F9C4), sets the two flag words at +0x158 and +0x15C, points the stage's two schedule cursors (D_801098F8 and D_801098FC) at their first entries and steps to the next state (f08). */
#ifdef NON_MATCHING
void func_8010227C(StgRec *rec) {
    func_8002F9C4((u8 *)rec, NULL);
    *(u32 *)((u8 *)rec + 0x158) = 0x02000200; /* PS1-layout */
    /* device: cast word store at +0x15C, refused 2026-11-04 */
    *(u32 *)((u8 *)rec + 0x15C) = 0x42100200; /* PS1-layout */
    D_801098F8 = PS1_A(D_80104CFC);
    D_801098FC = PS1_A(D_80104D8C);
    rec->f08++;
}
#else
INCLUDE_ASM("asm/us/ovl/st1e/nonmatchings/text", func_8010227C);
#endif

/* State handler of a stage object (indexed by f09; caller not visible in C): state 0 starts
 * animation 0x10 and, like state 2 once the animation byte at f98 reads 9, sets f0D = 1 and
 * advances; state 2 clears f0D first; state 4 clears f0D; states 1 and 3 idle. f0D gates
 * the caller's per-frame movement update (runs when 0). */
void func_801022F0(StgRec *rec) {
    switch (rec->state) {
    case 0:
        func_800322A8((u8 *)rec, 0x10, 0);
        goto set; /* the target shares the tail of case 2 */
    case 2:
        rec->f0D = 0;
        if (*PS1_P(u8, rec->f98) == 9) {
set:
            rec->f0D = 1;
            rec->state++;
        }
        break;
    case 1:
    case 3:
        break;
    case 4:
        rec->f0D = 0;
        break;
    }
}

/* State handler of a stage object (indexed by f09; caller not visible in C): plays
 * animation 0x11 in state 0, sets f0D = 1 when the animation byte at f98 reads 9 (state 1),
 * clears it and waits for 0x14 (state 3), then moves the object by adding 0x28000 to f1C
 * until the byte reads 0x3D (state 4); states 2 and 5 idle. */
void func_8010238C(StgRec *rec) {
    switch (rec->state) {
    case 0:
        func_800322A8((u8 *)rec, 0x11, 0);
        rec->f0D = 0;
        rec->state++;
        break;
    case 1:
        /* codegen: rec->f98 is re-read in each case; caching it in a local is 8 bytes shorter */
        if (*PS1_P(u8, rec->f98) == 9) {
            rec->f0D = 1;
            rec->state++;
        }
        break;
    case 2:
    case 5:
        break;
    case 3:
        rec->f0D = 0;
        if (*PS1_P(u8, rec->f98) == 0x14) {
            rec->state++;
        }
        break;
    case 4:
        rec->f1C += 0x28000;
        if (*PS1_P(u8, rec->f98) == 0x3D) {
            rec->state++;
        }
        break;
    }
}

/* Switch on state. State 0 calls func_800322A8(rec, 0x12, 0), clears f0D and does state++. State 1
 * adds 0x1B102 to f1C and 0xFFFF6266 to f24, and does state++ when the byte at f98 is 0x13. State
 * 2 adds 0x12CB3 to f1C, subtracts 0x6D72 from f24, and does state++ when that byte is 0x1D. State
 * 3 sets f0D = 1 and does state++ when the byte is 0x31. State 5 clears f0D. State 4 and others do
 * nothing. */
void func_80102468(StgRec *r) {
    switch (r->state) {
    case 0:
        func_800322A8((u8 *)r, 0x12, 0);
        r->f0D = 0;
        r->state++;
        break;
    case 1:
        r->f1C += 0x1B102;
        r->f24 += 0xFFFF6266;
        if (*PS1_P(u8, r->f98) == 0x13) {
            r->state++;
        }
        break;
    case 2:
        r->f1C += 0x12CB3;
        r->f24 -= 0x6D72;
        if (*PS1_P(u8, r->f98) == 0x1D) {
            r->state++;
        }
        break;
    case 3:
        if (*PS1_P(u8, r->f98) == 0x31) {
            r->f0D = 1;
            r->state++;
        }
        break;
    case 5:
        r->f0D = 0;
        break;
    default:
        break;
    }
}

/* State handler of a stage object (indexed by f09; caller not visible in C): chains
 * animations 0x13 (state 0), 0x14 when the animation byte at f98 reads 0x18 (state 1), and
 * 0x15 when it reads 0xB (state 3); states 2 and 4 idle. */
void func_8010258C(StgRec *rec) {
    switch (rec->state) {
    case 0:
        func_800322A8((u8 *)rec, 0x13, 0);
        rec->f0D = 0;
        rec->state++;
        break;
    case 1:
        if (*PS1_P(u8, rec->f98) == 0x18) {
            func_800322A8((u8 *)rec, 0x14, 0);
            rec->state++;
        }
        break;
    case 2:
    case 4:
        break;
    case 3:
        if (*PS1_P(u8, rec->f98) == 0xB) {
            func_800322A8((u8 *)rec, 0x15, 0);
            rec->state++;
        }
        break;
    }
}

/* When state is 0, calls func_800322A8(rec, 0x16, 0) and does state++. */
void func_8010264C(StgRec *r) {
    if (r->state == 0) {
        func_800322A8((u8 *)r, 0x16, 0);
        r->state++;
    }
}

extern u32 D_80104E1C[];

/* Calls the handler at D_80104E1C[f09] with the record. When f0D is 0 it then runs func_80030150
 * on the three words from 0x1C and pos, then func_80032488. Regardless, it finishes with
 * func_80102134(rec). */
void func_80102698(StgRec *rec) {
    PS1_FN(StgFn, D_80104E1C[rec->f09])(rec);
    if (rec->f0D == 0) {
        func_80030150(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values); /* PS1-layout: three words from 0x1C */
        func_80032488((void *)rec);
    }
    func_80102134(rec);
}

void func_8010227C(StgRec *);
void func_8002C8CC(u8 *actor, s32 flags8, s32 div64, s32 top2);
void func_8002C8CC(u8 *actor, s32 flags8, s32 div64, s32 top2);
/* When f08 is 0, runs func_8010227C. Regardless, then calls func_80102698 and func_8002C8CC(rec,
 * 0x32, 0x2AB, 0). */
void func_80102708(ObjHdr *h) {
    if (((StgRec *)h)->f08 == 0) {
        func_8010227C((StgRec *)h);
    }
    func_80102698((StgRec *)h);
    func_8002C8CC((u8 *)((StgRec *)h), 0x32, 0x2AB, 0);
}

/* Clears the halfword D_80109904, then calls func_8002D320(f88, 0x110010, func_8002D404(byte at
 * the address D_80109900, 0x33, 0x37, 5)). */
void func_80102760(StgRec *r) {
    D_80109904 = 0;
    func_8002D320(r->f88, 0x110010, func_8002D404(*PS1_P(u8, D_80109900), 0x33, 0x37, 5));
}

/* Clears the halfword D_8010990C, then calls func_8002D320(f88, 0x130012, func_8002D404(byte at
 * the address D_80109908, 0x33, 0x37, 5)). */
void func_801027BC(StgRec *r) {
    D_8010990C = 0;
    func_8002D320(r->f88, 0x130012, func_8002D404(*PS1_P(u8, D_80109908), 0x33, 0x37, 5));
}

/* Two independent cursor updates, as in func_8010200C but on D_80109900 with counter D_80109904
 * (restart func_80102760) and D_80109908 with counter D_8010990C (restart func_801027BC). A zero
 * dur does nothing, a negative one moves the cursor by dur * 4 bytes and restarts it, and a
 * positive one counts up and, on reaching dur, moves the cursor on by 4 and restarts it. */
void func_80102818(StgRec *r) {
    s16 dur;
    s16 cnt;

    dur = PS1_P(s16, D_80109900)[1]; /* PS1-layout: duration halfword of the 4-byte entry */
    if (dur != 0) {
        if (dur < 0) {
            u32 *pos = &D_80109900; /* read-modify-write through the global's address, as the original does (plain `D_80109900 += ...` is cached) */

            *pos += dur * 4;
            func_80102760(r); /* the call is written in each arm: cc1 cross-jumps the tails */
        } else {
            s16 *ctr = &D_80109904; /* through the counter's address, as the original */

            cnt = *ctr + 1;
            *ctr = cnt;
            if (cnt == PS1_P(s16, D_80109900)[1]) { /* PS1-layout: duration halfword */
                D_80109900 += 4;
                func_80102760(r);
            }
        }
    }
    dur = PS1_P(s16, D_80109908)[1]; /* PS1-layout: duration halfword of the 4-byte entry */
    if (dur != 0) {
        if (dur < 0) {
            u32 *pos = &D_80109908; /* read-modify-write through the global's address, as the original does (plain `D_80109908 += ...` is cached) */

            *pos += dur * 4;
            func_801027BC(r); /* the call is written in each arm: cc1 cross-jumps the tails */
        } else {
            s16 *ctr = &D_8010990C; /* through the counter's address, as the original */

            cnt = *ctr + 1;
            *ctr = cnt;
            if (cnt == PS1_P(s16, D_80109908)[1]) { /* PS1-layout: duration halfword */
                D_80109908 += 4;
                func_801027BC(r);
            }
        }
    }
}

/* Fires the entry the first cursor (D_80109910) points at when its key equals the scene key (the halfword at the scene record's +8, then D_800C4C64) and the entry of the second (D_80109914) when its key equals the
 * scene record's +8 and +0x1C, each with its own table and handler, and moves that cursor on by one entry (6 bytes); then runs func_80102818. */
void func_80102940(StgRec *rec) {
    u8 *scene_rec;
    SceneEnt *entry;

    scene_rec = D_800C4C48;
    entry = PS1_P(SceneEnt, D_80109910);
    if ((*(u8 *)&entry->f0 != 0xFF) && (entry->f0 == *(u16 *)(D_800C4C48 + 8)) && ((s32)entry->f2 == D_800C4C64)) { /* PS1-layout: byte 0 of f0, the scene record's key halfword (+8, +9) */
        D_80109900 = D_80105098[entry->f4];
        func_80102760(rec);
        D_80109910 += 6;
    }
    entry = PS1_P(SceneEnt, D_80109914);
    if ((*(u8 *)&entry->f0 != 0xFF) && (entry->f0 == *(u16 *)&scene_rec[8]) && ((s32)entry->f2 == *(s32 *)&scene_rec[0x1C])) { /* PS1-layout */
        D_80109908 = D_801050EC[entry->f4];
        func_801027BC(rec);
        D_80109914 += 6;
    }
    func_80102818(rec);
}

extern u32 D_80109910, D_80109914;
extern u8 D_80105164[], D_801051E8[];

/* Init handler: clears the stage record's scratch state (func_8002F9C4), sets the two flag words at +0x158 and +0x15C, points the stage's two schedule cursors (D_80109910 and D_80109914) at their first entries and steps to the next state (f08). */
#ifdef NON_MATCHING
void func_80102A88(StgRec *rec) {
    func_8002F9C4((u8 *)rec, NULL);
    *(u32 *)((u8 *)rec + 0x158) = 0x02000200; /* PS1-layout */
    /* device: cast word store at +0x15C, refused 2026-11-04 */
    *(u32 *)((u8 *)rec + 0x15C) = 0x42100200; /* PS1-layout */
    D_80109910 = PS1_A(D_80105164);
    D_80109914 = PS1_A(D_801051E8);
    rec->f08++;
}
#else
INCLUDE_ASM("asm/us/ovl/st1e/nonmatchings/text", func_80102A88);
#endif
