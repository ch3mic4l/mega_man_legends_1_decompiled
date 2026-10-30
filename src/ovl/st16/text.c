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
 * func_80100270 follow. */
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
    extra = &D_80103594[D_800C1B61[0]];
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x48)) = off;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x50)) = *extra;
    func_8002EA50(PS1_P(u8, D_80103570[D_800C1B61[0]]), D_800C356D);
    entry = D_800C1B61[0];
    func_800371A0((u8 *)&D_80103618[D_80103698[entry] * 8], &D_801035A0[entry * 40]);
    func_8005DC10(0);
    func_80100270();
}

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
void func_80100280(void) {
    PS1_FN(StgFn, PS1_P(u32, D_801036BC[D_800C1B62[0]])[*(s8 *)&D_800C1B61])((StgRec *)D_800989F8);
}

void func_8001DDE4(s32 arg0);

/* When f04 == 0: func_8001DDE4(0x31) and f04++. */
void func_801002D4(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DDE4(0x31);
        arg0->f04 = (u8) (arg0->f04 + 1);
    }
}

void func_80100320(StgRec *arg0) {}

/* When f04 == 0: func_8001DDE4(0x32) and f04++. */
void func_80100328(StgRec *arg0) {
    if (arg0->f04 == 0) {
        func_8001DDE4(0x32);
        arg0->f04 = (u8) (arg0->f04 + 1);
    }
}

extern s16 D_800C3560, D_800C3562, D_800C3564, D_800C356A;
extern u8 D_800C3570, D_800C3571;

/* Sets the request globals: D_800C356C = -1 (s8), D_800C356E = 0x10 (u8), D_800C356F = arg0 (u8);
 * the halfwords D_800C3564, D_800C3562, D_800C3560 and D_800C356A = 0; D_800C356D = 0 (s8); the
 * bytes D_800C3571 and D_800C3570 = 0xFF. */
void func_80100374(s8 arg0) {
    D_800C356C = -1;
    D_800C356E = 0x10;
    D_800C356F = arg0;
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
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with the constant -3 parked in a local (D4) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_801003D8(StgHdlRec *h) {
    StgRec *rec = (StgRec *)h;
    u8 *flag_ptr;
    u8 flags;
    s32 mask;

    if (rec->f10 == 0) {
        mask = -3;
        flag_ptr = PS1_P(u8, rec->f28);
        flags = *flag_ptr & mask;
        *flag_ptr = flags;
        rec = PS1_P(StgRec, rec->f24);
        *flag_ptr = flags & mask;
        rec->f09 = 1;
        rec->state = 0;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st16/nonmatchings/text", func_801003D8);
#endif

/* When f10 == 0: func_80100374(1); the record at f24 gets f00 &= 0xFC (mask 0xFC); the record at
 * f28 gets f09 = 1, state = 1 and f00 |= 2. */
void func_80100424(StgHdlRec *h) {
    StgRec *temp_v1;
    StgRec *temp_v0;

    if (((StgRec *)h)->f10 == 0) {
        func_80100374(1);
        temp_v1 = PS1_P(StgRec, ((StgRec *)h)->f24);
        temp_v1->f00 = (u8)(temp_v1->f00 & 0xFC);
        temp_v0 = PS1_P(StgRec, ((StgRec *)h)->f28);
        temp_v0->f09 = 1;
        temp_v0->state = 1;
        temp_v0->f00 = (u8)(temp_v0->f00 | 2);
    }
}

/* When f10 == 8: the record at f28 gets f09 = 2, state = 1 and f00 |= 2. */
void func_80100498(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    StgRec *temp_a0;

    if (arg0->f10 == 8) {
        temp_a0 = PS1_P(StgRec, arg0->f28);
        temp_a0->f09 = 2;
        temp_a0->state = 1;
        temp_a0->f00 = (u8)(temp_a0->f00 | 2);
    }
}

/* When f10 == 0: func_80100374(0); the byte at the address in f28 &= 0xFC; the byte at the address
 * in f2C &= 0xFD; on the record at f24 the bytes +8, +9 and +0xA = 2, 1 and 2, and byte 0 |= 3. */
void func_801004D0(StgHdlRec *h) {
    u8 *temp_a1;
    u8 *temp_v1;

    if (((StgRec *)h)->f10 == 0) {
        func_80100374(0);
        temp_v1 = PS1_P(u8, ((StgRec *)h)->f28);
        *temp_v1 &= 0xFC;
        temp_a1 = PS1_P(u8, ((StgRec *)h)->f2C);
        *temp_a1 &= 0xFD;
        temp_a1 = PS1_P(u8, ((StgRec *)h)->f24);
        temp_a1[0x8] = 2;
        temp_a1[0x9] = 1;
        temp_a1[0xA] = 2;
        *temp_a1 = (u8)(*temp_a1 | 3);
    }
}

void func_80017C30(u32);
extern s16 D_80098A72[];

/* When f05 == 0 and D_80098A72[0] == 0: func_80017C30(3), func_80100374(2); the record at f24 gets
 * f08 = 2, f09 = 1 and byte +0xA = 5; then f05++. */
void func_80100560(StgHdlRec *h) {
    StgRec *temp_v1;

    if ((((StgRec *)h)->f05 == 0) && (D_80098A72[0] == 0)) {
        func_80017C30((u32)3);
        func_80100374(2);
        temp_v1 = PS1_P(StgRec, ((StgRec *)h)->f24);
        temp_v1->f08 = 2;
        temp_v1->f09 = 1;
        *(u8 *)((u8 *)temp_v1 + 0xA) = 5; /* PS1-layout */
        ((StgRec *)h)->f05 = (u8)(((StgRec *)h)->f05 + 1);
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
void func_801005E4(StgHdlRec *h) {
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
void func_80100668(StgHdlRec *arg0) {
    if (arg0->f08 != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, arg0->fA4)[1])(arg0);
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

#ifdef NON_MATCHING
/* Step-handler view of the record: byte state, word counter and table address. */
typedef struct { u8 f00, pad1[3], f04, pad5[3], f08, pad9[3]; s32 f0C; u8 pad10[0x94]; u32 fA4; } StgStepHdl;
PS1_LAYOUT(StgStepHdl, 0xA8);
/* Advance the scene sequence, update its handler and issue the exit request when ready. */
void func_801006A8(StgHdlRec *h) {
    StgStepHdl *step = (StgStepHdl *)h;
    switch (step->f04) {
    case 0:
        if (func_80042238(D_800B51B0) == 0) {
            return;
        }
        func_8001E6C0(0, 0, 0);
        step->f04 += 1;
        return;
    case 1:
        func_8001B33C();
        D_8010E050 = (rand() >> 8) & 3;
        D_800C4C48[0xA] = 0;
        switch (D_8010E050) {
        case 0:
            Cd_enqueue_4_id(0x20010010);
            break;
        case 1:
            Cd_enqueue_4_id(0x20010011);
            break;
        case 2:
            D_800C4C48[0xA] = 0xFF;
            Cd_enqueue_4_id(0x20010012);
            break;
        case 3:
            Cd_enqueue_4_id(0x20010011);
            break;
        }
        step->f04 += 1;
        return;
    case 2:
        if (func_8001D878() == 0) {
            return;
        }
        step->f0C = 2;
        step->f04 += 1;
        return;
    case 3:
        *(u32 *)&step->f0C -= 1u; /* addiu wraps the counter's low word */
        if (step->f0C != 0) {
            return;
        }
        step->f04 += 1;
        return;
    case 4:
        func_80017C30(2);
        step->f04 += 1;
    case 5:
        func_801005E4(h);
        step->f04 += 1;
    case 6:
        if (D_80098A72[0] == 0) {
            if (*PS1_P(u8, step->fA4) == 0xFF || func_8001DE84() != 0) {
                func_80017C30(0xA);
                step->f04 = 0xA;
                func_8001DA8C(0x25);
            }
        }
    case 10:
        func_80100668(h);
        func_8001EC0C();
        func_8001F070();
        if (step->f04 == 0xA && D_80098A72[0] == 0) {
            D_800C356E = 0x13;
            D_800C356F = 0xB;
            D_800C3560 = -0x40;
            D_800C3562 = -1;
            D_800C3564 = 0xC0;
            D_800C356A = 0x800;
            D_800C3571 = 0xFF;
            D_800C356C = 2;
            D_800C356D = 0;
            D_800C3570 = 2;
            step->f00 = 0;
            D_800C1B8B = 1;
            Cd_enqueue_2(0, 1, 0);
            func_80042314(D_800B51B0);
        }
        break;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st16/nonmatchings/text", func_801006A8);
#endif

/* Sets the request globals as func_80100374 does, but with D_800C356E = 0xA: D_800C356C = -1,
 * D_800C356F = arg0, the halfwords D_800C3564, D_800C3562, D_800C3560 and D_800C356A = 0,
 * D_800C356D = 0, and the bytes D_800C3571 and D_800C3570 = 0xFF. */
void func_80100970(s8 arg0) {
    D_800C356C = -1;
    D_800C356E = 0xA;
    D_800C356F = arg0;
    D_800C3564 = 0;
    D_800C3562 = 0;
    D_800C3560 = 0;
    D_800C356A = 0;
    D_800C356D = 0;
    D_800C3571 = 0xFF;
    D_800C3570 = 0xFF;
}

/* When f10 == 0: the record at f24 gets f09 = 1, state = 0 and f00 |= 3. */
void func_801009D4(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    StgRec *temp_v0;

    if (arg0->f10 == 0) {
        temp_v0 = PS1_P(StgRec, arg0->f24);
        temp_v0->f09 = 1;
        temp_v0->state = 0;
        temp_v0->f00 = (u8)(temp_v0->f00 | 3);
    }
}

/* When f10 == 0: func_80100970(1); the record at f24 gets f00 &= 0xFC (mask 0xFC); the record at
 * f28 gets f00 |= 2. */
void func_80100A08(StgHdlRec *h) {
    StgRec *temp_v1;
    StgRec *temp_v1_2;

    if (((StgRec *)h)->f10 == 0) {
        func_80100970(1);
        temp_v1 = PS1_P(StgRec, ((StgRec *)h)->f24);
        temp_v1->f00 = (u8)(temp_v1->f00 & 0xFC);
        temp_v1_2 = PS1_P(StgRec, ((StgRec *)h)->f28);
        temp_v1_2->f00 = (u8)(temp_v1_2->f00 | 2);
    }
}

void func_80100A74(StgHdlRec *arg0) {}

/* Initialize the title objects and clear the player's active flag on entry. */
#ifdef NON_MATCHING
void func_80100A7C(StgHdlRec *h) {
    StgRec *rec = (StgRec *)h;
    StgRec *obj;
    if (rec->f10 == 0) {
        func_80100970(2);
        obj = PS1_P(StgRec, rec->f24);
        obj->f09 = 2;
        obj->state = 0;
        obj->f00 |= 3;
        PS1_P(StgRec, rec->f28)->f00 &= ~2;
        PS1_P(StgRec, rec->f2C)->f00 &= ~2;
        ((PL_WORK *)D_800B51B0)->f00 &= ~1;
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
void func_80100B24(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    StgRec *temp_v1;

    if (arg0->f05 == 0) {
        if ((D_800C1B62[0] == 7) && (Sce_flag_test(0x21) != 0)) {
            *PS1_P(u8, h->fA4) = 0xFF;
            return;
        }
        if (D_80098A72[0] == 0) {
            func_80017C30(3);
            func_80100970(0);
            temp_v1 = PS1_P(StgRec, arg0->f24);
            temp_v1->f09 = 3;
            temp_v1->state = 0;
            temp_v1->f00 = temp_v1->f00 | 3;
            arg0->f05 = arg0->f05 + 1;
        }
    }
}

extern u8 D_801038F8[];
extern u8 D_80103934[];
extern u8 D_80103AD4[];

/* D_800BC7F0 = the address of D_80103934 and fA4 = the address of D_80103AD4; then three times
 * func_8001EAE8(p) with p starting at D_801038F8 and advancing by 0x14 each time. */
void func_80100BDC(StgHdlRec *arg0) {
    s32 i;
    u8 *p;

    i = 0;
    p = D_801038F8;
    D_800BC7F0 = PS1_A(D_80103934);
    arg0->fA4 = PS1_A(D_80103AD4);
    do {
        func_8001EAE8(p);
        i++;
        p += 0x14;
    } while (i < 3);
}

/* When f08 != 0xFF: calls the handler whose address is word 1 of the table at the address in fA4,
 * with the record. */
void func_80100C44(StgHdlRec *arg0) {
    if (arg0->f08 != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, arg0->fA4)[1])(arg0);
    }
}
