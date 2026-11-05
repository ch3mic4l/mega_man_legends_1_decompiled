#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "psyq/libc.h"
#include "stgqueue.h"
#include "scene.h"
#include "memmap.h"
#include "ovl/stgrect.h"
#include "objhdr.h"
#include "stgmove.h"
#include "stgturn.h"
#include "playerpos.h"
#include "psyq/libgpu.h"
#include "plwork.h"
#include "gte.h"
#include "ovl/st0e_decls.h"

/* Stores the addresses of D_8010F508, D_8010F608, D_8010F624, D_8010F6E4, D_8010F748,
 * D_8010F7D0 as words at scratchpad offsets 0x58, 0x5C, 0x60, 0x64, 0x68, 0x6C. */
void func_8010010C(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(D_8010F508);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(D_8010F608);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(D_8010F624);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(D_8010F6E4);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(D_8010F748);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(D_8010F7D0);
}

extern u32 D_8010F294[], D_8010FC8C[], D_8010FE18[], D_8010FED4[];
extern u8 D_8010FE24[], D_8010FE9C[];
extern s8 D_800B55FE[];
extern s8 D_800C1B88, D_800C356D;
void func_8002EA50(u8 *, s32);
void func_800371A0(u8 *, u8 *);
void func_8005DC10(s32);

/* Draw set-up of the title entry D_800C1B61 selects (st0e's copy of the family in the st0f..st1e overlays, without the func_80022FD4 list): the entry's rectangle (include/ovl/stgrect.h) goes to
 * scratchpad 0x40..0x47 and its word to 0x48, STAGE_CLEAR_FIRST to 0x4C and a word of the entry's table to 0x50; D_800B55FE is set to 1, and if D_800C1B88 is set and flag 0x1E is clear
 * D_800C1B89 becomes 0xC and D_800C1B8A 0; then the spawn list (func_8002EA50), the block and record (func_800371A0), func_8005DC10 on the entry's word and the controller's next step func_8010030C follow. */
void Stg_entry_setup(void) {
    s32 rect_off; /* byte offset 8 * entry into the rectangle table; reused for the entry's word once the corners are read (matching form) */
    s32 x, y, w, h;
    s32 entry;
    u32 *extra;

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
    rect_off = STAGE_RECT_WORD(rect_off);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)) = STAGE_CLEAR_FIRST;
    D_800B55FE[0] = 1;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x48)) = rect_off;
    if (D_800C1B88 != 0) {
        if (Sce_flag_test(0x1E) == 0) {
            D_800C1B89[0] = 0xC;
            D_800C1B8A[0] = 0;
        }
    }
    extra = &D_8010FE18[D_800C1B61[0]];
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x50)) = *extra;
    func_8002EA50(PS1_P(u8, D_8010FC8C[D_800C1B61[0]]), D_800C356D);
    entry = D_800C1B61[0];
    func_800371A0((u8 *)&D_8010FE9C[D_8010FED4[entry] * 8], &D_8010FE24[entry * 40]);
    func_8005DC10(D_8010F294[D_800C1B61[0]]);
    func_8010030C();
}

/* D_800989FC = 0. */
void func_8010030C(void) {
    D_800989FC = 0;
}

/* Calls a handler: the table D_8010FF04[D_800C1B62[0]] is indexed by the signed byte D_800C1B61, and the handler gets the record D_800989F8. */
void func_8010031C(void) {
    PS1_FN(StgFn, PS1_P(u32, D_8010FF04[D_800C1B62[0]])[*(s8 *)&D_800C1B61])((StgRec *)D_800989F8);
}

void func_8001E460(s32 a, s32 b, s32 c);
extern s16 D_800C1CA4[];

/* When the scene flag 0x7B0 is set: func_8001DDE4(0), return. Otherwise a state machine on f04:
 * case 0: D_800C1CA4[0] = 0, f04 = 1.
 * case 1: when the scene flag 0x43 is clear: func_8001E460(3, 1, 0), f04 = 2; else f04 = 3.
 * case 2: when the scene flag 0x43 is set: func_8001E460(3, 0, 0), f04 = 3.
 * case 3: when the scene flag 0x1E is set: func_8001DDE4(0x19), f04 = 0xFF.
 * case 0xFF: nothing. */
void func_80100370(StgRec *rec) {
    if (Sce_flag_test(0x7B0) != 0) {
        func_8001DDE4(0);
        return;
    }
    switch (rec->f04) {
    case 0:
        D_800C1CA4[0] = 0;
        rec->f04 = 1;
        break;
    case 1:
        if (Sce_flag_test(0x43) == 0) {
            func_8001E460(3, 1, 0);
            rec->f04 = 2;
        } else {
            rec->f04 = 3;
        }
        break;
    case 2:
        if (Sce_flag_test(0x43) != 0) {
            func_8001E460(3, 0, 0);
            rec->f04 = 3;
        }
        break;
    case 3:
        if (Sce_flag_test(0x1E) != 0) {
            func_8001DDE4(0x19);
            rec->f04 = 0xFF;
        }
        break;
    case 0xFF: /* the finished state: an empty arm kept so the compare tree takes the original shape (without it the tree is rooted at 1 and 22 lines differ) */
        break;
    }
}

/* When the scene flag 0x7B0 is set: func_8001DDE4(0). */
void func_80100474(StgRec *rec) {
    if (Sce_flag_test(0x7B0) != 0) {
        func_8001DDE4(0);
    }
}

/* When the scene flag 0x7B0 is set: func_8001DDE4(0). */
void func_801004A4(StgRec *rec) {
    if (Sce_flag_test(0x7B0) != 0) {
        func_8001DDE4(0);
    }
}

/* When the scene flag 0x7B0 is set: func_8001DDE4(0). */
void func_801004D4(StgRec *rec) {
    if (Sce_flag_test(0x7B0) != 0) {
        func_8001DDE4(0);
    }
}

/* When the scene flag 0x7B0 is set: func_8001DDE4(0). */
void func_80100504(StgRec *rec) {
    if (Sce_flag_test(0x7B0) != 0) {
        func_8001DDE4(0);
    }
}

/* When the scene flag 0x7B0 is set: func_8001DDE4(0). */
void func_80100534(StgRec *rec) {
    if (Sce_flag_test(0x7B0) != 0) {
        func_8001DDE4(0);
    }
}

/* Calls D_8010FF44[f04](rec). */
void func_80100564(StgRec *rec) {
    PS1_FN(StgFn, D_8010FF44[rec->f04])(rec);
}

#include "cdqueue.h"
s32 func_8001D878(void);
s32 func_8001DE84(void);
void func_8001E6C0(s32 x, s32 y, s32 z);
u8 *func_8001EAE8(u8 *arg0);
void func_8001F1DC(void);
extern u8 D_80098788;
extern u32 D_800BC7F0;
extern u8 D_8010FF50[];
extern u8 D_8010FF78[];
extern u8 D_8010FFC8[];
extern u32 D_80110118[];
extern u32 D_80110128[];

/* State machine on f05; cases 2, 3 and 4 always end by calling func_8001EC0C and func_8001F070 (case 1 calls them only inside its when, case 0 never).
 * case 0: when func_80042238(player) is non-zero: func_8001D854(0x10), f05++.
 * case 1: when D_80098788 is 0: the player's f00 &= 0xFC; func_8002EE90(0x56, 5); func_8002EE90(0x28, 0x80); func_8001E6C0(0, 0, 0); state = 2; the word at 0x0C = 0; D_800BC7F0 = the address of D_8010FF78; fA4 = the address of D_80110118;
 * func_8001EAE8(D_8010FF50) and func_8001EAE8(D_8010FF50 + 0x14); func_8001EC0C(); func_8001F070(); f05++.
 * case 2: f05++ when D_80098A72 is 0.
 * case 3: Cd_enqueue_4_id(0x20000016); func_80017C30(1); f05++.
 * case 4: when func_8001D878() is non-zero and D_80098A72 is 0: func_8001F1DC(); D_800BC7F0 = the address of D_8010FFC8; fA4 = the address of D_80110128; f05 = 0; state &= 3; f04++.
 * After the switch: when func_8001DE84() is non-zero, state |= 1. */
void func_801005A0(StgRec *rec) {
    u8 next; /* narrow like the byte it holds: widening it to u32 or s32 changes 5 lines */

    switch (rec->f05) {
    case 0:
        if (func_80042238(D_800B51B0) != 0) {
            func_8001D854(0x10);
            rec->f05 += 1;
        }
        break;
    case 1:
        if (D_80098788 == 0) {
            ((PL_WORK *)D_800B51B0)->f00 &= 0xFC;
            func_8002EE90(0x56, 5);
            func_8002EE90(0x28, 0x80);
            func_8001E6C0(0, 0, 0);
            rec->state = 2;
            *(u32 *)((u8 *)rec + 0x0C) = 0; /* PS1-layout */
            D_800BC7F0 = PS1_A(D_8010FF78);
            ((StgHdlRec *)rec)->fA4 = PS1_A(D_80110118);
            func_8001EAE8(D_8010FF50);
            func_8001EAE8(D_8010FF50 + 0x14);
            func_8001EC0C();
            func_8001F070();
            rec->f05 += 1;
        }
        break;
    case 2:
        if (D_80098A72 == 0) {
            rec->f05 += 1;
        }
        func_8001EC0C();
        func_8001F070();
        break;
    case 3:
        Cd_enqueue_4_id(0x20000016);
        func_80017C30(1);
        func_8001EC0C();
        func_8001F070();
        rec->f05 += 1;
        break;
    case 4:
        if ((func_8001D878() != 0) && (D_80098A72 == 0)) {
            func_8001F1DC();
            D_800BC7F0 = PS1_A(D_8010FFC8);
            next = rec->f04 + 1; /* read before the store to fA4, as the original does (a plain f04 += 1 at the end reads it after the stores: 5 lines differ) */
            ((StgHdlRec *)rec)->fA4 = PS1_A(D_80110128);
            rec->f05 = 0;
            rec->state = rec->state & 3;
            rec->f04 = next;
        }
        func_8001EC0C();
        func_8001F070();
        break;
    }
    if (func_8001DE84() != 0) {
        rec->state |= 1;
    }
}

/* The call and the two stores are written in each of the three arms: the shared-tail form (a goto to one call, or a local for the argument) compiles to a different register use (frame 0x20, s1). */
/* A phase of a title-style controller (f04 the phase, f05 the step, fA4 the callback record): with f08 0xFF it plays
 * func_80017C30 with 0x14 and moves to the next phase; otherwise it calls the callback (second word of the fA4 record) and,
 * when state is 3, or when func_8001DE84 reports an input (setting the linked object f28's f08 to 2 if state bit 2 is set),
 * plays func_80017C30 with 8 and moves to the next phase. Ends with func_8001EC0C and func_8001F070. */
void func_801007A8(StgRec *ctl) {
    if (ctl->f08 == 0xFF) {
        func_80017C30(0x14);
        ctl->f05 = 0;
        ctl->f04 = ctl->f04 + 1;
    } else {
        PS1_FN(StgFn, PS1_P(u32, ((StgHdlRec *)ctl)->fA4)[1])(ctl);
        if (ctl->state == 3) {
            PS1_P(StgRec, ctl->f28)->f08 = 2;
            func_80017C30(8);
            ctl->f05 = 0;
            ctl->f04 = ctl->f04 + 1;
        } else if (func_8001DE84() != 0) {
            if (ctl->state & 2) {
                PS1_P(StgRec, ctl->f28)->f08 = 2;
            }
            func_80017C30(8);
            ctl->f05 = 0;
            ctl->f04 = ctl->f04 + 1;
        }
    }
    func_8001EC0C();
    func_8001F070();
}

/* When D_80098A72 is 0, a state machine on f05:
 * case 0: func_8003187C(the record at f24), f05++.
 * case 1: Cd_enqueue_2(0, 1, 0); func_8003697C(); D_800A395C = 1; func_80039820(); func_80042314(player); the player's f00 |= 3; f05++.
 * case 2: func_8002EE90(0x56, 0xA); func_8001DA8C(0x528); func_8001E3F0(0xD); func_8001D974(); func_8001D854(0x20); f00 = 0; func_80017C30(2).
 * Then, whether or not D_80098A72 was 0, when state is non-zero: func_8001EC0C(); func_8001F070(). */
void func_80100870(StgRec *rec) {
    s32 temp_v1;

    if (D_80098A72 == 0) {
        temp_v1 = rec->f05;
        switch (temp_v1) {
        case 0:
            func_8003187C(PS1_P(u8, rec->f24));
            goto advance_state;
        case 1:
            Cd_enqueue_2(0, 1, 0);
            func_8003697C();
            D_800A395C = 1;
            func_80039820();
            func_80042314(D_800B51B0);
            ((PL_WORK *)D_800B51B0)->f00 |= 3;
advance_state:
            rec->f05++;
            break;
        case 2:
            func_8002EE90(0x56, 0xA);
            func_8001DA8C(0x528U);
            func_8001E3F0(0xD);
            func_8001D974();
            func_8001D854(0x20);
            rec->f00 = 0;
            func_80017C30(2);
            break;
        }
    }
    if (rec->state != 0) {
        func_8001EC0C();
        func_8001F070();
    }
}

/* Switch on f10, with obj = the record at f24:
 * 0x5: obj f09 = 1, state = 0. 0x43: obj f09 = 2, state = 0. 0x8D: obj f09 = 3, state = 0.
 * 0xCD: state &= 1; the record at f28 gets f08 = 2.
 * 0x39, 0x55, 0x48, 0x9, 0x19, 0x29: func_8001A050(0x90, &obj->pos). */
void func_801009AC(StgRec *rec) {
    StgRec *obj;

    switch (rec->f10) {
    case 0x5:
        /* matching form: `rec->f24` read 4 times (cached in a local: 20 differing lines, 268 -> 264 B) */
        obj = PS1_P(StgRec, rec->f24);
        obj->f09 = 1;
        obj->state = 0;
        return;
    case 0x43:
        obj = PS1_P(StgRec, rec->f24);
        obj->f09 = 2;
        obj->state = 0;
        return;
    case 0x8D:
        obj = PS1_P(StgRec, rec->f24);
        obj->f09 = 3;
        obj->state = 0;
        return;
    case 0xCD:
        rec->state = rec->state & 1;
        PS1_P(StgRec, rec->f28)->f08 = 2;
        return;
    case 0x39:
    case 0x55:
    case 0x48:
    case 0x9:
    case 0x19:
    case 0x29:
        obj = PS1_P(StgRec, rec->f24);
        func_8001A050(0x90, &obj->pos);
        return;
    }
}

void func_80100AB8(StgRec *arg0) {}

/* When f10 is 0x1E: the record at f24 gets f09 = 4 and state = 0. */
void func_80100AC0(StgRec *rec) {
    StgRec *child;

    if (rec->f10 == 0x1E) {
        child = PS1_P(StgRec, rec->f24);
        child->f09 = 4;
        child->state = 0;
    }
}

/* With obj = the record at f24: when f10 is 0: obj f09 = 5, obj state = 0, obj f0D++. When f10 is 0x32: obj f0D = 0. */
void func_80100AE8(StgRec *rec) {
    StgRec *obj;

    /* matching form: `rec->f10` read twice (cached in a local: 6 differing lines, same size); `rec->f24` read twice (cached in a local: 8 differing lines, 80 -> 68 B) */
    if (rec->f10 == 0) {
        obj = PS1_P(StgRec, rec->f24);
        obj->f09 = 5;
        obj->state = 0;
        obj->f0D = obj->f0D + 1;
    }
    if (rec->f10 == 0x32) {
        obj = PS1_P(StgRec, rec->f24);
        obj->f0D = 0;
    }
}

/* Calls D_80110150[f09](arg0); when f0D is 0: func_80032488(arg0); then, always, func_801010D8(arg0, the record at 0x500). */
void func_80100B38(ObjHdr *h) {
    u8 *p = (u8 *)(StgRec *)h + 0x500; /* PS1-layout: the sub-record at 0x500, past the named fields of StgRec */

    PS1_FN(StgFn, D_80110150[((StgRec *)h)->f09])((StgRec *)h);
    if (((StgRec *)h)->f0D == 0) {
        func_80032488((StgRec *)h);
    }
    func_801010D8((StgRec *)h, p);
}

/* The device `sub = (...)rec + 0x500` (taken at entry and held across two calls for one use) is needed for the bytes: the plain form (address at its use) is 236 B against 252 B, so this copy stays FUNCTIONAL (the devicelint ruling, keeping the device C). */
#ifdef NON_MATCHING
/* Title-controller init: sets the flag bits and the facing (f56: 0xC00 or 0x800 by f03), loads the words at +0x158/+0x15C, writes the 0x4210 brightness halfword into each of the 0x18 entries from +0x186
 * (stride 8), sets bit 15 of the halfword at +0x22E, clears the bytes at +0x10B and +0x117, sets the four slot bytes to -1 (+0x143, +0x147, +0x14B, +0x14F) and steps to the next state. */
void func_80100BAC(StgRec *rec) {
    StgTabRec *sub = (StgTabRec *)((u8 *)rec + 0x500); /* PS1-layout */
    u32 i;

    rec->f00 |= 2;
    rec->f54 = 0;
    if (rec->f03 == 0) {
        rec->f56 = 0xC00;
    } else {
        rec->f56 = 0x800;
    }
    rec->f158 = 0x02000200;
    rec->f58 = 0;
    *(u32 *)((u8 *)rec + 0x15C) = 0x200; /* PS1-layout: one word over f15C and f15E */
    rec->f15E = 0;
    for (i = 0; i < 0x18; i++) {
        *(s16 *)((u8 *)rec + 0x186 + i * 8) = 0x4210; /* PS1-layout */
    }
    *(u16 *)((u8 *)rec + 0x22E) |= 0x8000; /* PS1-layout */
    func_8002F9C4((u8 *)rec, NULL);
    func_800322A8((u8 *)rec, 0, 0);
    func_80101090((s32)PS1_A(rec), sub, 0);
    rec->pad109[2] = 0; /* +0x10B */
    rec->pad115[2] = 0; /* +0x117 */
    *(s8 *)&rec->pad115[0x2E] = -1; /* +0x143 */
    *(s8 *)&rec->pad115[0x32] = -1; /* +0x147 */
    *(s8 *)&rec->pad115[0x36] = -1; /* +0x14B */
    *(s8 *)&rec->pad115[0x3A] = -1; /* +0x14F */
    rec->state = 0;
    rec->f0D++;
}
#else
INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_80100BAC);
#endif

/* When state == 0: func_800322A8(rec, 2, 0), f0D = 0, state++. Then in every call: pos.x += 3
 * when f03 == 0, else pos.z += 3; then pos2 = pos, fix2 = fix, rot2 = rot. */
void func_80100CA8(StgRec *rec) {
    StgMove *m = (StgMove *)rec;

    if (rec->state == 0) {
        func_800322A8((u8 *)rec, 2, 0);
        rec->f0D = 0;
        rec->state++;
    }
    if (rec->f03 == 0) {
        m->pos.x += 3;
    } else {
        m->pos.z += 3;
    }
    m->pos2 = m->pos;
    m->fix2 = m->fix;
    m->rot2 = m->rot;
}

/* When state is 0: func_800322A8(rec, 0x10, 0), state++. When D_800C4C58 is 0x4B: func_80101090(rec, the record at 0x500, 1). */
void func_80100D88(StgRec *rec) {
    StgRec *temp_s1 = (StgRec *)((u8 *)rec + 0x500); /* PS1-layout */

    if (rec->state == 0) {
        func_800322A8((u8 *)rec, 0x10, 0);
        rec->state++;
    }
    if (D_800C4C58 == 0x4B) {
        func_80101090((s32)PS1_A(rec), (void *)temp_s1, 1);
    }
}

/* When state is 0: func_800322A8(arg0, 0x11, 0); the bytes at 0x10B and 0x117 = -1; the bytes at 0x143 and 0x147 = 0; state++.
 * Then a switch on D_800C4C58, each case calling func_80101090(arg0, the record at 0x500, n):
 * 0xBF: n = 2. 0xC9: n = 3. 0xCD: n = 4, and the bytes at 0x14B and 0x14F = 0. */
void func_80100E00(StgRec *r) {
    StgRec *temp_s1;

    temp_s1 = (StgRec *)((u8 *)r + 0x500); /* PS1-layout */
    if (r->state == 0) {
        func_800322A8((u8 *)r, 0x11, 0);
        *(s8 *)((u8 *)r + 0x10B) = -1; /* PS1-layout */
        *(s8 *)((u8 *)r + 0x117) = -1; /* PS1-layout */
        *(u8 *)((u8 *)r + 0x143) = 0; /* PS1-layout */
        *(u8 *)((u8 *)r + 0x147) = 0; /* PS1-layout */
        r->state = (u8)(r->state + 1);
    }
    switch (D_800C4C58) {
    case 0xBF:
        func_80101090((s32)PS1_A(r), (StgTabRec *)temp_s1, 2);
        return;
    case 0xC9:
        func_80101090((s32)PS1_A(r), (StgTabRec *)temp_s1, 3);
        return;
    case 0xCD:
        func_80101090((s32)PS1_A(r), (StgTabRec *)temp_s1, 4);
        *(u8 *)((u8 *)r + 0x14B) = 0; /* PS1-layout */
        *(u8 *)((u8 *)r + 0x14F) = 0; /* PS1-layout */
        return;
    }
}

/* When state is 0: func_800322A8(rec, 0x12, 0); func_80101090(rec, the record at 0x500, 5); state++. */
void func_80100EE8(StgRec *rec) {
    StgRec *r = (StgRec *)((u8 *)rec + 0x500); /* PS1-layout */
    if (rec->state == 0) {
        func_800322A8((u8 *)rec, 0x12, 0);
        func_80101090((s32)PS1_A(rec), (StgTabRec *)r, 5);
        rec->state += 1;
    }
}

extern u8 D_800C4C48[]; /* main's scene record */
/* When the byte at +0x0A is 0: f56 = 0x100 (0x400 when f03 is nonzero), func_800322A8(r, 0x14, 0), the bytes at +0x117
 * and +0x10B = 0, at +0x14B, +0x147, +0x143 and +0x14F = -1, func_80101090(r, r + 0x500, 8), and +0x0A += 1. Then on the
 * scene word at +0x10: 0xA0 or 0x1E - func_80101090(r, r + 0x500, 6); 0x7C or 0x46 - 7; 0x5A or 0x8C - 8. */
void func_80100F50(StgRec *r) {
    StgRec *tab;
    u8 *scene = D_800C4C48; /* the scene address is held in a register from the start, as the original does; reading D_800C4C48 + 0x10 directly folds to a lone lw */

    tab = (StgRec *)((u8 *)r + 0x500); /* PS1-layout */
    if (*(u8 *)((u8 *)r + 0x0A) == 0) { /* PS1-layout */
        if (r->f03 == 0) {
            r->f56 = 0x100;
        } else {
            r->f56 = 0x400;
        }
        func_800322A8((u8 *)r, 0x14, 0);
        *(u8 *)((u8 *)r + 0x117) = 0; /* PS1-layout */
        *(u8 *)((u8 *)r + 0x10B) = 0; /* PS1-layout */
        *(s8 *)((u8 *)r + 0x14B) = -1; /* PS1-layout */
        *(s8 *)((u8 *)r + 0x147) = -1; /* PS1-layout */
        *(s8 *)((u8 *)r + 0x143) = -1; /* PS1-layout */
        *(s8 *)((u8 *)r + 0x14F) = -1; /* PS1-layout */
        func_80101090((s32)PS1_A(r), (void *)tab, 8);
        *(u8 *)((u8 *)r + 0x0A) += 1; /* PS1-layout */
    }
    switch (*(s32 *)(scene + 0x10) /* PS1-layout */) {
    case 0xA0:
    case 0x1E:
        func_80101090((s32)PS1_A(r), (void *)tab, 6);
        return;
    case 0x7C:
    case 0x46:
        func_80101090((s32)PS1_A(r), (void *)tab, 7);
        return;
    case 0x5A:
    case 0x8C:
        func_80101090((s32)PS1_A(r), (void *)tab, 8);
        return;
    }
}

/* Resets the record arg1: f00, f04, f06, f0A = 0; f02 and f08 = -1; f0C = D_8011024C[arg2]; f10 = D_80110270[arg2]. */
void func_80101090(s32 arg0, StgTabRec *arg1, s32 arg2) {
    arg1->f04 = 0;
    arg1->f00 = 0;
    arg1->f0A = 0;
    arg1->f06 = 0;
    arg1->f08 = -1;
    arg1->f02 = -1;
    arg1->f0C = D_8011024C[arg2];
    arg1->f10 = D_80110270[arg2];
}

typedef struct {
    s16 f0;
    s16 f2;
    s16 f4;
    s16 f6;
    s16 f8;
    s16 fA;
    u32 fC;
    u32 f10;
} StgSelPair;
PS1_LAYOUT(StgSelPair, 0x14);
void func_8002D320(u32, u32, s32);
s32 func_8002D404(u32, s32, s32, u32);
/* Steps two s16 sequences of the record arg1, one pointed to by fC (index f4, current value f0, previous f2) and one by f10 (index fA, current f6, previous f8).
 * For each: unless the next entry is 0x3FFF, the index is reset to 0 when the next entry is 0x7FFF and increments otherwise; the current value is the entry at the index.
 * When the current value differs from the previous one: func_8002D320(the word at arg0 + 0x88, 0x110010 (first sequence) or 0x130012 (second), func_8002D404(value, 0x2A, 0x33, 6)). The previous value is then set to the current one, whether or not they differed. */
void func_801010D8(void *arg0, void *arg1) {
    StgSelPair *r = arg1;

    if (PS1_P(s16, r->fC)[r->f4 + 1] != 0x3FFF) {
        if (PS1_P(s16, r->fC)[r->f4 + 1] == 0x7FFF) {
            r->f4 = 0;
        } else {
            r->f4 = r->f4 + 1;
        }
    }
    r->f0 = PS1_P(s16, r->fC)[r->f4];
    if (r->f0 != r->f2) {
        func_8002D320(*(u32 *)((u8 *)arg0 + 0x88) /* PS1-layout */, 0x110010, func_8002D404(r->f0, 0x2A, 0x33, 6));
    }
    r->f2 = r->f0;
    if (PS1_P(s16, r->f10)[r->fA + 1] != 0x3FFF) {
        if (PS1_P(s16, r->f10)[r->fA + 1] == 0x7FFF) {
            r->fA = 0;
        } else {
            r->fA = r->fA + 1;
        }
    }
    r->f6 = PS1_P(s16, r->f10)[r->fA];
    if (r->f6 != r->f8) {
        func_8002D320(*(u32 *)((u8 *)arg0 + 0x88) /* PS1-layout */, 0x130012, func_8002D404(r->f6, 0x2A, 0x33, 6));
    }
    r->f8 = r->f6;
}

/* Copies pos to pos2, f1C to f34, f20 to fix2.y, f24 to fix2.z, f28 to f40 and rot to rot2; calls D_80110294[f03](arg0, f28); when the byte at 0 has mask 2: func_8002C8CC(arg0, 0xC, 0x200, 0). */
void func_80101224(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    s32 temp_v0;
    s32 temp_v1;
    s32 temp_a0;
    s32 temp_a1;

    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    temp_v0 = arg0->f1C;
    temp_v1 = (s32)arg0->f20;
    temp_a0 = (s32)arg0->f24;
    temp_a1 = (s32)arg0->f28;
    arg0->f34 = temp_v0;
    ((StgMove *)arg0)->fix2.y = temp_v1;
    ((StgMove *)arg0)->fix2.z = temp_a0;
    arg0->f40 = temp_a1;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    PS1_FN(StgFnV1, D_80110294[arg0->f03])(arg0, temp_a1);
    if (*((u8 *)arg0) & 2) {
        func_8002C8CC((u8 *)arg0, 0xC, 0x200, 0);
    }
}

/* Initialises the record: f54 = 0, f58 = 0, f64 = 0x40, f00 |= 6, func_8002F9C4(rec, 0), f158 = 0x02000200, the word at 0x15C = 0x200, f15E = 0x4210.
 * h = func_80048E6C(rec) goes to pos.y and, shifted left 16, to f20. f78 = the address of D_801102BC, f10 = the address of D_801102B0, f44 = 0xA, f46, f48, f74, f308 = 0.
 * Fields around 0x308..0x31E are set (f318 = -0x30, f31A = -0x48, f31E = 0x48, f31C = 0, the word at 0x30C = 0x08880000, f30A = 0), func_80036478(rec + 0x328, 0, -0x60) is called, and the position at 0x310 is
 * rotated via func_80101E6C(&tmp, f56, f318, f31A, f31C) and offset by pos. Finally, with t = byte 8 of the record whose address is D_80098844[f02]: f09 = 0, and f6E, fB0 and fB2 = t. */
#ifdef NON_MATCHING
void func_801012F0(StgRec *rec) {
    StgPos sp18;
    s32 h;
    s32 t;

    rec->f54 = 0;
    rec->f58 = 0;
    rec->f64 = 0x40;
    rec->f00 |= 6;
    func_8002F9C4((u8 *)rec, 0);
    rec->f158 = 0x02000200;
    /* device: cast word store at +0x15C, refused 2026-11-04 */
    *(u32 *)((u8 *)rec + 0x15C) = 0x200; /* PS1-layout: a word over f15C and f15E */
    rec->f15E = 0x4210;
    h = func_80048E6C((u8 *)rec);
    rec->pos.y = h;
    rec->f20 = (u32)h << 0x10;
    rec->f78 = (s32)PS1_A(D_801102BC);
    rec->f10 = (s32)PS1_A(D_801102B0);
    rec->f44 = 0xA;
    rec->f46 = 0;
    rec->f48 = 0;
    rec->f74 = 0;
    rec->f308 = 0;
    *(StgPos *)((u8 *)rec + 0x310) = rec->pos; /* PS1-layout */
    *(s16 *)((u8 *)rec + 0x318) = -0x30; /* PS1-layout */
    *(s16 *)((u8 *)rec + 0x31A) = -0x48; /* PS1-layout */
    rec->f31E = 0x48;
    rec->f31C = 0;
    *(u32 *)((u8 *)rec + 0x30C) = 0x08880000; /* PS1-layout: a word over f30C and f30E */
    rec->f30A = 0;
    func_80036478((u8 *)rec + 0x328, 0, -0x60); /* PS1-layout: the address of f328 passed to func_80036478 as a byte pointer */
    func_80101E6C(&sp18, rec->f56, *(s16 *)((u8 *)rec + 0x318) /* PS1-layout: the halfword at the start of f318 */, *(s16 *)((u8 *)rec + 0x31A) /* PS1-layout: the upper halfword of f318 */, (s16)rec->f31C);
    *(StgPos *)((u8 *)rec + 0x310) = sp18; /* PS1-layout */
    rec->f310 += rec->pos.x;
    rec->f312 += rec->pos.y;
    *(u16 *)((u8 *)rec + 0x314) += rec->pos.z; /* PS1-layout */
    t = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[8];
    rec->f09 = 0;
    rec->f6E = t;
    rec->fB0 = t;
    rec->fB2 = t;
}
#else
INCLUDE_ASM("asm/us/ovl/st0e/nonmatchings/text", func_801012F0);
#endif
