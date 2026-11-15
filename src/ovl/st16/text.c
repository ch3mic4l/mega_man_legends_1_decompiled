/* st16 (ST16.BIN): STAGE_FLUTTER_FLIGHT, the game's save label "STAGE16" (docs/stages.md). */
#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "memmap.h"
#include "plwork.h"
#include "stgreq_ids.h"
#include "plwork.h"
#include "psyq/libc.h"
#include "ovl/stgrect.h"

void func_80102C50(StgRec *);
void func_8010299C(StgRec *);

void func_8010291C(StgFx *);

void func_801022C0(StgRec *);

void func_80031824(u8 *arg0);

extern u8 D_801033D0[];
extern u8 D_80103470[];
extern u8 D_8010348C[];
extern u8 D_80103490[];
extern u8 D_801034AC[];
extern u8 D_801034C0[];
extern s8 D_800B5320;
/* Stores the addresses of D_801033D0, D_80103470, D_8010348C, D_80103490, D_801034AC and
 * D_801034C0, in that order, in the scratchpad words at +0x58, +0x5C, +0x60, +0x64, +0x68 and
 * +0x6C; then D_800B5320 = 0 (byte). */
/* Proposed Stg_install_object_tables: installs the six object-table addresses in scratchpad 0x58..0x6C
 * and clears D_800B5320. Other overlay copies defer the family rename.
 */
void func_8010009C(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(D_801033D0);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(D_80103470);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(D_8010348C);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(D_80103490);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(D_801034AC);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(D_801034C0);
    D_800B5320 = 0;
}

void func_80100270(void);
extern u32 D_801034C4[], D_80103570[], D_80103594[], D_80103698[];
extern u8 D_801035A0[], D_80103618[];
extern s8 D_800B55FE[];
extern s8 D_800C1B61[];
extern s8 D_800C356C, D_800C356D;
void func_80022FD4(u32 *tab);
void func_8002EA50(u8 *, s32);
void func_800371A0(u8 *, u8 *);
void func_8005DC10(s32);

/* Draw set-up of the title entry D_800C1B61 selects (st16's copy of the family; the form of st15:Stg_entry_setup): the entry's rectangle goes to scratchpad 0x40..0x47 and its word to 0x48,
 * STAGE_CLEAR_FIRST to 0x4C and a word of the entry's table to 0x50, after func_80022FD4 on the entry's list; D_800B55FE is cleared; then func_8002EA50, func_800371A0, func_8005DC10(0) and
 * func_80100270 follow.
 * FUNCTIONAL: this C was MATCHING with the table word's address taken early, before the 0x48 store, only to steer the schedule (F354
 * early pointer, refused 2026-11-03); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit cf9cbcda5 is the
 * equivalence proof. */
#ifdef NON_MATCHING
void Stg_entry_setup(void) {
    s32 off;
    s32 x, y, w, h;
    s32 entry;
    u32 *extra;

    func_80022FD4(PS1_P(u32, D_801034C4[D_800C1B61[0]]));
    off = D_800C1B61[0] * 8;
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
    D_800B55FE[0] = 0;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)) = STAGE_CLEAR_FIRST;
    /* device: early table pointer (F354), refused 2026-11-03 */
    extra = &D_80103594[D_800C1B61[0]];
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x48)) = off;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x50)) = *extra;
    func_8002EA50(PS1_P(u8, D_80103570[D_800C1B61[0]]), D_800C356D);
    entry = D_800C1B61[0];
    func_800371A0((u8 *)&D_80103618[D_80103698[entry] * 8], &D_801035A0[entry * 40]);
    func_8005DC10(0);
    func_80100270();
}
#else
INCLUDE_ASM("asm/us/ovl/st16/nonmatchings/text", Stg_entry_setup);
#endif

extern s32 D_800989FC;

/* Sets the word D_800989FC to 0. */
void func_80100270(void) {
    D_800989FC = 0;
}

extern s8 D_800C1B62[];
extern u32 D_801036BC[];
extern u8 D_800989F8[];
/* Calls the handler whose address is the word at index (s8)D_800C1B61[0] of the table at address
 * D_801036BC[(s8)D_800C1B62[0]], with D_800989F8 as the record. */
/* Proposed Stg_dispatch_entry: selects the stage/entry table by D_800C1B62/D_800C1B61 and dispatches
 * D_800989F8. Other overlay copies defer the family rename.
 */
void func_80100280(void) {
    PS1_FN(StgFn, PS1_P(u32, D_801036BC[D_800C1B62[0]])[*(s8 *)&D_800C1B61])((StgRec *)D_800989F8);
}

void func_8001DDE4(s32 arg0);

/* When f04 == 0: func_8001DDE4(0x31) and f04++. */
/* Starts transition mode 0x31 once for this entry handler, then advances f04.
 * func_8001DDE4 initializes Scene_work when the player is alive. */
/* Proposed Stg_begin_transition_31. Skipped (lint needs a body edit): formlint requires removing
 * the existing u8 cast.
 */
void func_801002D4(StgRec *r) {
    if (r->f04 == 0) {
        func_8001DDE4(0x31);
        r->f04 = (u8) (r->f04 + 1);
    }
}

/* Empty: the body does nothing. */
void func_80100320(StgRec *r) {}

/* When f04 == 0: func_8001DDE4(0x32) and f04++. */
/* Starts transition mode 0x32 once for this entry handler, then advances f04.
 * func_8001DDE4 initializes Scene_work when the player is alive. */
/* Proposed Stg_begin_transition_32. Skipped (lint needs a body edit): formlint requires removing
 * the existing u8 cast.
 */
void func_80100328(StgRec *r) {
    if (r->f04 == 0) {
        func_8001DDE4(0x32);
        r->f04 = (u8) (r->f04 + 1);
    }
}

extern s16 D_800C3560, D_800C3562, D_800C3564, D_800C356A;
extern u8 D_800C3570, D_800C3571;

/* Sets the request globals: D_800C356C = -1 (s8), D_800C356E = 0x10 (u8), D_800C356F = id (u8);
 * the halfwords D_800C3564, D_800C3562, D_800C3560 and D_800C356A = 0; D_800C356D = 0 (s8); the
 * bytes D_800C3571 and D_800C3570 = 0xFF. */
/* Queues request code 0x10 with id for the linked-record entry handlers.
 * Resets the D_800C356x request position, rotation and option fields; no calls. */
void Stg_request_10(s8 id) {
    D_800C356C = -1;
    D_800C356E = 0x10;
    D_800C356F = id;
    D_800C3564 = 0;
    D_800C3562 = 0;
    D_800C3560 = 0;
    D_800C356A = 0;
    D_800C356D = 0;
    D_800C3571 = 0xFF;
    D_800C3570 = 0xFF;
}

/* One-shot (f10 == 0): clears bit 1 of the byte at the address in f28, then sets f09 to 1 and the state to 0 on the record
 * whose address is in f24. */
/* At f10 zero, clears mask 0x02 through f28 and puts the record at f24 in
 * state zero, phase one. The linked records are unidentified, so the address
 * name remains. */
void func_801003D8(StgStepHdl *h) {
    StgRec *rec = (StgRec *)h;

    if (rec->f10 == 0) {
        u8 *flags = PS1_P(u8, rec->f28);
        s32 cleared = *flags & -3;
        *flags = cleared;
        rec = PS1_P(StgRec, rec->f24);
        *flags = cleared & -3;
        rec->f09 = 1;
        rec->state = 0;
    }
}

/* When f10 == 0: Stg_request_10(1); the record at f24 gets f00 &= 0xFC (mask 0xFC); the record at
 * f28 gets f09 = 1, state = 1 and f00 |= 2. */
void func_80100424(StgStepHdl *h) {
    StgRec *rec24;
    StgRec *rec28;

    if (((StgRec *)h)->f10 == 0) {
        Stg_request_10(1);
        rec24 = PS1_P(StgRec, ((StgRec *)h)->f24);
        rec24->f00 = rec24->f00 & 0xFC;
        rec28 = PS1_P(StgRec, ((StgRec *)h)->f28);
        rec28->f09 = 1;
        rec28->state = 1;
        rec28->f00 = rec28->f00 | 2;
    }
}

/* When f10 == 8: the record at f28 gets f09 = 2, state = 1 and f00 |= 2. */
void func_80100498(StgStepHdl *h) {
    StgRec *rec = (StgRec *)h;
    StgRec *rec28;

    if (rec->f10 == 8) {
        rec28 = PS1_P(StgRec, rec->f28);
        rec28->f09 = 2;
        rec28->state = 1;
        rec28->f00 = rec28->f00 | 2;
    }
}

/* When f10 == 0: Stg_request_10(0); the byte at the address in f28 &= 0xFC; the byte at the address
 * in f2C &= 0xFD; on the record at f24 the bytes +8, +9 and +0xA = 2, 1 and 2, and byte 0 |= 3. */
void func_801004D0(StgStepHdl *h) {
    u8 *linked_bytes;
    u8 *flags28;

    if (((StgRec *)h)->f10 == 0) {
        Stg_request_10(0);
        flags28 = PS1_P(u8, ((StgRec *)h)->f28);
        *flags28 &= 0xFC;
        linked_bytes = PS1_P(u8, ((StgRec *)h)->f2C);
        *linked_bytes &= 0xFD;
        linked_bytes = PS1_P(u8, ((StgRec *)h)->f24);
        linked_bytes[0x8] = 2; /* PS1-layout: linked record at f24 */
        linked_bytes[0x9] = 1; /* PS1-layout: linked record at f24 */
        linked_bytes[0xA] = 2; /* PS1-layout: linked record at f24 */
        *linked_bytes = *linked_bytes | 3;
    }
}

void func_80017C30(u32);
extern s16 D_80098A72[];

/* When f05 == 0 and D_80098A72[0] == 0: func_80017C30(3), Stg_request_10(2); the record at f24 gets
 * f08 = 2, f09 = 1 and byte +0xA = 5; then f05++. */
void func_80100560(StgStepHdl *h) {
    StgRec *rec24;

    if ((((StgRec *)h)->f05 == 0) && (D_80098A72[0] == 0)) {
        func_80017C30((u32)3);
        Stg_request_10(2);
        rec24 = PS1_P(StgRec, ((StgRec *)h)->f24);
        rec24->f08 = 2;
        rec24->f09 = 1;
        *(u8 *)((u8 *)rec24 + 0xA) = 5; /* PS1-layout */
        ((StgRec *)h)->f05 = ((StgRec *)h)->f05 + 1;
    }
}

void func_8001E6C0(s32 arg0, s32 arg1, s32 arg2);
u8 *func_8001EAE8(u8 *rec);
extern u32 D_800BC7F0;
extern u8 D_801036FC[];
extern u8 D_80103738[];
extern u8 D_801038C8[];

/* func_8001E6C0(0, 0, 0); D_800BC7F0 = the address of D_80103738 and fA4 = the address of
 * D_801038C8; then three times func_8001EAE8(rec) with rec starting at D_801036FC and advancing by
 * 0x14 each time. */
void func_801005E4(StgStepHdl *h) {
    s32 i;
    u8 *rec;

    func_8001E6C0(0, 0, 0);
    i = 0;
    rec = D_801036FC;
    D_800BC7F0 = PS1_A(&D_80103738);
    h->fA4 = PS1_A(&D_801038C8);
    do {
        func_8001EAE8(rec);
        i += 1;
        rec += 0x14;
    } while (i < 3);
}

/* When f08 != 0xFF: calls the handler whose address is word 1 of the table at the address in fA4,
 * with the record. */
/* Proposed Stg_dispatch_entry_A_step: dispatches word 1 of the table at fA4 when f08 is not 0xFF.
 * Other overlay copies defer the family rename.
 */
void func_80100668(StgStepHdl *h) {
    if (h->f08 != 0xFF) {
        PS1_FN(StgStepFn, PS1_P(u32, h->fA4)[1])(h);
    }
}

void Cd_enqueue_2(s32, s32, s32);
void Cd_enqueue_4_id(u32 id);
void func_8001B33C(void);
s32 func_8001D878(void);
s32 func_8001DE84(void);
void func_8001EC0C(void);
void func_8001F070(void);
s32 func_80042238(u8 *);
void func_80042314(u8 *);
void func_8001DA8C(u32 n);
extern s8 D_800C1B8B;
extern u8 D_800C4C48[]; /* main's scene record */
extern s16 D_8010E050;

/* Step machine on f04: waits for func_80042238 on the player, picks one of the CD loads 0x20010010..12 by rand()
 * (pick in D_8010E050; pick 2 sets the scene byte +0xA to 0xFF), waits for func_8001D878, counts two frames, then
 * each frame runs func_80100668 and the main updates; in state 0xA with D_80098A72 clear it fills the D_800C356x
 * request block, clears f00 and calls Cd_enqueue_2(0, 1, 0). */
void func_801006A8(StgStepHdl *h) {
    u8 *scene = D_800C4C48;

    switch (h->f04) {
    case 0:
        if (func_80042238((u8 *)&D_800B51B0) == 0) {
            return;
        }
        func_8001E6C0(0, 0, 0);
        h->f04 += 1;
        return;
    case 1:
        func_8001B33C();
        D_8010E050 = (rand() >> 8) & 3;
        scene[0xA] = 0;
        switch (D_8010E050) {
        case 0:
            Cd_enqueue_4_id(0x20010010);
            break;
        case 1:
            Cd_enqueue_4_id(0x20010011);
            break;
        case 2:
            scene[0xA] = 0xFF;
            Cd_enqueue_4_id(0x20010012);
            break;
        case 3:
            Cd_enqueue_4_id(0x20010011);
            break;
        }
        h->f04 += 1;
        return;
    case 2:
        if (func_8001D878() == 0) {
            return;
        }
        h->f0C = 2;
        h->f04 += 1;
        return;
    case 3:
        *(u32 *)&h->f0C -= 1u; /* addiu wraps the counter's low word */
        if (h->f0C != 0) {
            return;
        }
        h->f04 += 1;
        return;
    case 4:
        func_80017C30(2);
        h->f04 += 1;
    case 5:
        func_801005E4(h);
        h->f04 += 1;
    case 6:
        if (D_80098A72[0] == 0) {
            if (*PS1_P(u8, h->fA4) == 0xFF || func_8001DE84() != 0) {
                func_80017C30(0xA);
                h->f04 = 0xA;
                func_8001DA8C(0x25);
            }
        }
    case 10:
        func_80100668(h);
        func_8001EC0C();
        func_8001F070();
        if (h->f04 == 0xA && D_80098A72[0] == 0) {
            D_800C356C = 2;
            D_800C356E = 0x13;
            D_800C356F = 0xB;
            D_800C3560 = -0x40;
            D_800C3562 = -1;
            D_800C3564 = 0xC0;
            D_800C356A = 0x800;
            D_800C3571 = 0xFF;
            D_800C356D = 0;
            D_800C3570 = 2;
            h->f00 = 0;
            D_800C1B8B = 1;
            Cd_enqueue_2(0, 1, 0);
            func_80042314((u8 *)&D_800B51B0);
        }
        break;
    }
}

/* Sets the request globals as Stg_request_10 does, but with D_800C356E = 0xA: D_800C356C = -1,
 * D_800C356F = id, the halfwords D_800C3564, D_800C3562, D_800C3560 and D_800C356A = 0,
 * D_800C356D = 0, and the bytes D_800C3571 and D_800C3570 = 0xFF. */
/* Proposed Stg_request_0A: resets the request block with code 0x0A and the supplied id. Retained for
 * frozen caller func_80100A7C.
 */
void func_80100970(s8 id) {
    D_800C356C = -1;
    D_800C356E = 0xA;
    D_800C356F = id;
    D_800C3564 = 0;
    D_800C3562 = 0;
    D_800C3560 = 0;
    D_800C356A = 0;
    D_800C356D = 0;
    D_800C3571 = 0xFF;
    D_800C3570 = 0xFF;
}

/* When f10 == 0: the record at f24 gets f09 = 1, state = 0 and f00 |= 3. */
void func_801009D4(StgStepHdl *h) {
    StgRec *rec = (StgRec *)h;
    StgRec *rec24;

    if (rec->f10 == 0) {
        rec24 = PS1_P(StgRec, rec->f24);
        rec24->f09 = 1;
        rec24->state = 0;
        rec24->f00 = rec24->f00 | 3;
    }
}

/* When f10 == 0: func_80100970(1); the record at f24 gets f00 &= 0xFC (mask 0xFC); the record at
 * f28 gets f00 |= 2. */
void func_80100A08(StgStepHdl *h) {
    StgRec *rec24;
    StgRec *rec28;

    if (((StgRec *)h)->f10 == 0) {
        func_80100970(1);
        rec24 = PS1_P(StgRec, ((StgRec *)h)->f24);
        rec24->f00 = rec24->f00 & 0xFC;
        rec28 = PS1_P(StgRec, ((StgRec *)h)->f28);
        rec28->f00 = rec28->f00 | 2;
    }
}

/* Empty: the body does nothing. */
void func_80100A74(StgStepHdl *unused) {}

/* Gate on f10 == 0: the records at f24/f28/f2C: f24 gets f09 = 2, state 0 and flags 3, f28/f2C lose flag 2; then the player's flag 1 is cleared.
 * FUNCTIONAL: best device-free form is 14 lines off (register names only), docs/hard-m7-stageasm20.md. */
/* Proposed Stg_switch_linked_records: sets the f24 record to phase 2 (f09), state 0, clears mask 0x02 on f28/f2C and mask 0x01
 * on the player at f10 zero. Retained for FUNCTIONAL and frozen body. FUNCTIONAL: device-free form is
 * 14 lines off; docs/hard-m7-stageasm20.md.
 */
#ifdef NON_MATCHING
void func_80100A7C(StgStepHdl *h) {
    StgRec *rec = (StgRec *)h;
    StgRec *a;
    u32 t;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    if (rec->f10 == 0) {
        func_80100970(2);
        a = PS1_P(StgRec, rec->f24);
        a->f09 = 2;
        a->state = 0;
        t = a->f00;
        t |= 3;
        a->f00 = t;
        a = PS1_P(StgRec, rec->f28);
        t = a->f00;
        t &= ~2;
        a->f00 = t;
        a = PS1_P(StgRec, rec->f2C);
        t = a->f00;
        t &= ~2;
        a->f00 = t;
        pl->f00 &= 0xFE;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st16/nonmatchings/text", func_80100A7C);
#endif

s32 Sce_flag_test(u32 n);

/* Only when f05 == 0. If D_800C1B62[0] == 7 and Sce_flag_test(0x21) is nonzero: the byte at the
 * address in fA4 = 0xFF and return (f05 is not incremented). Otherwise, when D_80098A72[0] == 0:
 * func_80017C30(3), func_80100970(0); the record at f24 gets f09 = 3, state = 0 and f00 |= 3;
 * f05++. */
void func_80100B24(StgStepHdl *h) {
    StgRec *rec = (StgRec *)h;
    StgRec *rec24;

    if (rec->f05 == 0) {
        if ((D_800C1B62[0] == 7) && (Sce_flag_test(0x21) != 0)) {
            *PS1_P(u8, h->fA4) = 0xFF;
            return;
        }
        if (D_80098A72[0] == 0) {
            func_80017C30(3);
            func_80100970(0);
            rec24 = PS1_P(StgRec, rec->f24);
            rec24->f09 = 3;
            rec24->state = 0;
            rec24->f00 = rec24->f00 | 3;
            rec->f05 = rec->f05 + 1;
        }
    }
}

extern u8 D_801038F8[];
extern u8 D_80103934[];
extern u8 D_80103AD4[];

/* D_800BC7F0 = the address of D_80103934 and fA4 = the address of D_80103AD4; then three times
 * func_8001EAE8(script_record) with script_record starting at D_801038F8 and advancing by 0x14 each time. */
void func_80100BDC(StgStepHdl *h) {
    s32 i;
    u8 *script_record;

    i = 0;
    script_record = D_801038F8;
    D_800BC7F0 = PS1_A(D_80103934);
    h->fA4 = PS1_A(D_80103AD4);
    do {
        func_8001EAE8(script_record);
        i++;
        script_record += 0x14;
    } while (i < 3);
}

/* When f08 != 0xFF: calls the handler whose address is word 1 of the table at the address in fA4,
 * with the record. */
/* Proposed Stg_dispatch_entry_B_step: dispatches word 1 of the table at fA4 when f08 is not 0xFF.
 * Other overlay copies defer the family rename.
 */
void func_80100C44(StgStepHdl *h) {
    if (h->f08 != 0xFF) {
        PS1_FN(StgStepFn, PS1_P(u32, h->fA4)[1])(h);
    }
}
