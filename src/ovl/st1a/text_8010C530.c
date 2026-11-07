/* DATA-OK: decompiled code, not game data. The hex literals are record offsets, flag masks and addresses read from the asm; the 1,024-literal limit is passed only because the file is long and commented. */
#include "common.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "psyq/libgpu.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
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
#include "mojislot.h"
#include "stgqueue.h"
#include "gte.h"
#include "bearing.h"
#include "ovl/st1a_decls.h"
#include "gamehelpers.h"

/* Switch on f08; the step cases compare the other record's f09 and f10 (rec is the first
 * argument, other the second). Case 0 calls func_8010C3CC(rec, arg2) and sets fFC = 0xC, f0D =
 * 0, f0E = 0x1E, f0F = 0. Case 1 sets fAD = 0xFF and f08++ when other f09 == 5 and f10 == 1;
 * case 2 does the same for f09 == 5 and f10 == 0xA; case 3 only steps f08 for f09 == 6 and f10
 * == 1. Case 4, for f09 == 0x10 and f10 == 1, sets fAC = 0x19, *arg2 = 0 and steps f08. Case 5
 * (f09 == 0x10, f10 == 0x1E) sets fAD = 0xFF, calls func_8010C8A0(rec) and steps f08; case 6
 * (f09 == 0x11, f10 == 1) calls func_8010C8A0(rec) and steps f08. */
void func_8010C530(StgRec *arg0, StgRec *arg1, s16 *arg2) {
    switch (arg0->f08) {
    case 0:
        func_8010C3CC(arg0, arg2);
        arg0->fFC = 0xC;
        arg0->f0D = 0;
        arg0->f0E = 0x1E;
        arg0->f0F = 0;
        break;
    case 1:
        arg0->fAD = 0xFF;
        if (arg1->f09 == 5 && arg1->f10 == 1) {
            arg0->f08 += 1;
        }
        break;
    case 2:
        arg0->fAD = 0xFF;
        if (arg1->f09 == 5 && arg1->f10 == 0xA) {
            arg0->f08 += 1;
        }
        break;
    case 3:
        if (arg1->f09 == 6 && arg1->f10 == 1) {
            arg0->f08 += 1;
        }
        break;
    case 4:
        if (arg1->f09 == 0x10 && arg1->f10 == 1) {
            arg0->fAC = 0x19;
            *arg2 = 0;
            arg0->f08 += 1;
        }
        break;
    case 5:
        arg0->fAD = 0xFF;
        func_8010C8A0(arg0);
        if (arg1->f09 == 0x10 && arg1->f10 == 0x1E) {
            arg0->f08 += 1;
        }
        break;
    case 6:
        func_8010C8A0(arg0);
        if (arg1->f09 == 0x11 && arg1->f10 == 1) {
            arg0->f08 += 1;
        }
        break;
    }
}

/* Switch on f08, tests on the other record's f09 and f10. Case 0 calls func_8010C3CC(rec, arg2).
 * Case 1 sets fAD = 0xFF and f08++ when f09 == 6 and f10 == 5. Case 2, for f09 == 7 and f10 ==
 * 1, sets fAC = 0x14, fAD = 0xFF, *arg2 = 0 and steps f08. Case 3 sets fAD = 0xFF, and when f09
 * == 0x13 and f10 == 5 also fFC = 0xF and f08++. Case 4 does nothing. */
void func_8010C688(StgRec *arg0, StgRec *arg1, s16 *arg2) {
    switch (arg0->f08) {
    case 0:
        func_8010C3CC(arg0, arg2);
        break;
    case 1:
        arg0->fAD = 0xFF;
        if (arg1->f09 == 6 && arg1->f10 == 5) {
            arg0->f08 = arg0->f08 + 1;
        }
        break;
    case 2:
        if (arg1->f09 == 7 && arg1->f10 == 1) {
            arg0->fAC = 0x14;
            arg0->fAD = 0xFF;
            *arg2 = 0;
            arg0->f08 = arg0->f08 + 1;
        }
        break;
    case 3:
        arg0->fAD = 0xFF;
        if (arg1->f09 == 0x13 && arg1->f10 == 5) {
            arg0->fFC = 0xF;
            arg0->f08 = arg0->f08 + 1;
        }
        break;
    case 4:
        break;
    }
}

/* Switch on f08, tests on the other record's f09 and f10. Case 0 calls func_8010C3CC(rec, arg2).
 * Case 1 sets fAC = 8 and steps f08 when f09 == 0x1B and f10 == 0x96. Case 2 sets fAC = 0x13
 * when f09 == 0x1B and f10 == 0xE6, and separately, when f09 == 0x1D and f10 == 1, sets fAC = 0
 * and steps f08. Case 3 sets fAC = 8 and steps f08 when f09 == 0x1D and f10 == 0xCD. Case 4 sets
 * fAD = 0xFF and steps f08 when fA7 == -1. Case 5 does nothing. */
void func_8010C784(StgRec *arg0, StgRec *arg1, s16 *arg2) {
    switch (arg0->f08) {
    case 0:
        func_8010C3CC(arg0, arg2);
        break;
    case 1:
        if (arg1->f09 == 0x1B && arg1->f10 == 0x96) {
            arg0->fAC = 8;
            arg0->f08 += 1;
        }
        break;
    case 2:
        if (arg1->f09 == 0x1B) {
            if (arg1->f10 == 0xE6) {
                arg0->fAC = 0x13;
            }
        }
        if (arg1->f09 == 0x1D && arg1->f10 == 1) {
            arg0->fAC = 0;
            arg0->f08 += 1;
        }
        break;
    case 3:
        if (arg1->f09 == 0x1D && arg1->f10 == 0xCD) {
            arg0->fAC = 8;
            arg0->f08 += 1;
        }
        break;
    case 4:
        if (arg0->fA7 == -1) {
            arg0->fAD = 0xFF;
            arg0->f08 += 1;
        }
        break;
    case 5:
        break;
    }
}

/* If the signed byte f0D is above 0 it is decremented, and when it reaches 0 f0E = (rand() &
 * 0x1F) + 0x1E. Otherwise, if the signed byte f0E is above 0, then when f0F & 3 is 0 fFC toggles
 * between 0xB (set when fFC was not 0xB) and 1, and f0E is decremented and f0F incremented; if
 * f0E is not above 0, f0D = (rand() & 0xF) + 0xF. */
void func_8010C8A0(StgRec *arg0) {
    s8 temp_v0;
    s8 temp_v0_2;
    u8 var_a0;

    temp_v0 = arg0->f0D;
    if (temp_v0 > 0) {
        temp_v0_2 = temp_v0 - 1;
        arg0->f0D = temp_v0_2;
        if (temp_v0_2 == 0) {
            arg0->f0E = (u8)((rand() & 0x1F) + 0x1E);
        }
    } else {
        if ((s8)arg0->f0E > 0) {
            if (!(arg0->f0F & 3)) {
                var_a0 = 0xB;
                if (arg0->fFC == 0xB) {
                    var_a0 = 1;
                }
                arg0->fFC = var_a0;
            }
            arg0->f0E = (u8)(arg0->f0E - 1);
            arg0->f0F = (u8)(arg0->f0F + 1);
            return;
        }
        arg0->f0D = (s8)((rand() & 0xF) + 0xF);
    }
}

/* Per-frame step: copies pos, fix and rot to pos2, fix2 and rot2, calls the handler
 * D_80131E10[f03](rec), then with mask 0x2 of f00 set calls func_8002C8CC(rec, 0xC, 0x200, 0). */
void func_8010C96C(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;

    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    PS1_FN(StgFn, D_80131E10[arg0->f03])(arg0);
    if (arg0->f00 & 2) {
        func_8002C8CC((u8 *)arg0, 0xC, 0x200, 0);
    }
}

/* Set-up: clears f54, f58, f46, f48, f74 and f308, sets f64 = 0x40, f00 |= 6, calls
 * func_8002F9C4(rec, 0), sets f158 = 0x02000200, the word at +0x15C = 0x200 and f15E = 0x4210.
 * pos.y and f20 (pos.y << 16) come from func_80048E6C(rec); f78 and f10 get the addresses of
 * D_80131E38 and D_80131E2C and f44 = 0xA. It fills the group at +0x310..+0x31E (offset
 * halfwords -0x30 and -0x48, f31E = 0x48, f31C = 0, word +0x30C = 0x08880000, f30A = 0), calls
 * func_80036478(rec + 0x328, 0, -0x60), turns the offset with func_8010D5B4 and the heading f56
 * and adds pos x, y, z to it, and finally sets f09 = 0 and f6E = fB0 = fB2 = byte 8 of the type
 * record D_80098844[f02]. */
#ifdef NON_MATCHING
void func_8010CA38(StgRec *arg0) {
    StgPos sp18;
    s32 h;
    s32 t;

    arg0->f54 = 0;
    arg0->f58 = 0;
    arg0->f64 = 0x40;
    arg0->f00 |= 6;
    func_8002F9C4((u8 *)arg0, 0);
    arg0->f158 = 0x02000200;
    /* device: cast word store at +0x15C, refused 2026-11-04 */
    *(u32 *)((u8 *)arg0 + 0x15C) = 0x200; /* PS1-layout: a word over f15C and f15E */
    arg0->f15E = 0x4210;
    h = func_80048E6C((u8 *)arg0);
    arg0->pos.y = h;
    arg0->f20 = (u32)h << 0x10;
    arg0->f78 = (s32)PS1_A(D_80131E38);
    arg0->f10 = (s32)PS1_A(D_80131E2C);
    arg0->f44 = 0xA;
    arg0->f46 = 0;
    arg0->f48 = 0;
    arg0->f74 = 0;
    arg0->f308 = 0;
    *(StgPos *)((u8 *)arg0 + 0x310) = arg0->pos; /* PS1-layout */
    *(s16 *)((u8 *)arg0 + 0x318) = -0x30; /* PS1-layout */
    *(s16 *)((u8 *)arg0 + 0x31A) = -0x48; /* PS1-layout */
    arg0->f31E = 0x48;
    arg0->f31C = 0;
    *(u32 *)((u8 *)arg0 + 0x30C) = 0x08880000; /* PS1-layout: a word over f30C and f30E */
    arg0->f30A = 0;
    func_80036478((u8 *)arg0 + 0x328, 0, -0x60); /* PS1-layout: the address of f328 passed to func_80036478 as a byte pointer */
    func_8010D5B4(&sp18, arg0->f56, *(s16 *)((u8 *)arg0 + 0x318) /* PS1-layout: the halfword at the start of f318 */, *(s16 *)((u8 *)arg0 + 0x31A) /* PS1-layout: the upper halfword of f318 */, (s16)arg0->f31C);
    *(StgPos *)((u8 *)arg0 + 0x310) = sp18; /* PS1-layout */
    arg0->f310 += (u16)arg0->pos.x;
    arg0->f312 += (u16)arg0->pos.y;
    *(u16 *)((u8 *)arg0 + 0x314) += (u16)arg0->pos.z; /* PS1-layout */
    t = PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[8];
    arg0->f09 = 0;
    arg0->f6E = t;
    arg0->fB0 = t;
    arg0->fB2 = t;
}
#else
INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8010C530", func_8010CA38);
#endif

/* A state handler of a stage object (f08 is the state, 0..10; every arm steps it): 0 and 1 run the set-up (func_8010CA38, the first animation, flag 2 of the
 * flag halfword f308 when the pose is not ready), 2 waits until the player is bound to this object (the player's f184 holds its address) and
 * func_8010D4B4 says so, 3 waits for the player's record, puts it in pose 3 (f448 0x30) and holds it, 5 and 8 start the second and third animations and wait
 * for the scene flag, 6 and 9 run an animation to its end (fA7 negative), 7 leaves through the door selected by f0D (0: a map jump with the byte f0E,
 * 1: a jump with 0, bit 0x80: a timed leave of ((f0D & 0x7F) << 8 | f0E) frames, else a leave to the place f0E unless it is -1, after the sound 0x400 + f0C), and 10
 * frees the player (func_80042314) and goes back to state 1. After the switch the object's draw record is queued (func_800341BC) and the word at +0x320 cleared.
 * MATCHING since m7-stagerule1 (F268): the C of st00 func_80106B10 (identical asm), measured in place with tools/diff.py; no functest (the old
 * FUNCTIONAL body was proven by byte identity). */
void func_8010CBD4(StgRec *rec) {
    u8 *grp = (u8 *)rec + 0x308; /* PS1-layout: the group, flags at +0 and the effect word at +0x18 */
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    u8 next; /* a byte, as in st00 func_80106B10 */

    switch (rec->f08) {
    case 0:
        func_8010CA38(rec);
        rec->f08 = rec->f08 + 1;
        /* fallthrough */
    case 1:
        if (func_8010D468(rec) & 0xFF) {
            func_800322A8((u8 *)rec, 0, 0);
        } else {
            func_800322A8((u8 *)rec, 2, 0x10);
            *(u16 *)grp |= 2;
        }
        rec->f08 = rec->f08 + 1;
        /* fallthrough */
    case 2:
        if (pl->f184 != PS1_A(rec)) {
            break;
        }
        if (func_8010D4B4(rec) & 0xFF) { /* a byte answer (tools/formlint.py; figures at st00 func_80106B10) */
            rec->f08 = rec->f08 + 1;
        } else {
            pl->f184 = 0;
        }
        break;
    case 3:
        if (func_80042238((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 0;
            pl->f448 = 0x30;
            *(u32 *)((u8 *)pl + 0xC) = 0; /* PS1-layout: the word +0xC */
            func_8002EE90(0x3FE, 1);
            next = rec->f08 + 1;
            rec->f00 = rec->f00 | 1;
            rec->f06 = rec->f06 | 1;
            rec->f08 = next;
        }
        break;
    case 4:
        rec->f08 = rec->f08 + 1;
        break;
    case 5:
        if (!(*(u16 *)grp & 2)) {
            func_800322A8((u8 *)rec, 1, 0);
            func_8001A050(0x103, &rec->pos);
        } else {
            rec->f08 = rec->f08 + 1;
        }
        rec->f08 = rec->f08 + 1;
        break;
    case 7:
        if (func_8010D468(rec) & 0xFF) { /* a byte answer (tools/formlint.py; figures at st00 func_80106B10) */
            s8 v = rec->f0D; /* a signed byte (tools/formlint.py; figures at st00 func_80106B10) */

            if (v == 0) {
                func_80063BC8(PS1_A(&rec->pos), 2, 0, (s8)rec->f0E);
            } else if (v == 1) {
                func_80063BC8(PS1_A(&rec->pos), 2, 0, 0);
            } else if (v & 0x80) {
                s32 n = ((v & 0x7F) << 8) | rec->f0E;

                n = n * 10;
                func_8005C150(2, 1, n / 10, 0);
                func_8001DA8C((s8)rec->f0C + 0x400);
            } else if ((s8)rec->f0E == -1) {
                func_8005C150(2, 2, 0, 0);
            } else {
                s32 c = rec->f0C;

                if (c == 0x40 || c == 0x42) {
                    func_80063BC8(PS1_A(&rec->pos), 2, 0, 0xC);
                } else {
                    func_8005C150(2, 0, rec->f0E, 0);
                }
                func_8001DA8C((s8)rec->f0C + 0x400);
                pl->f448 = 0x35;
            }
        } else {
            func_8005C150(2, 2, 0, 0);
        }
        rec->f08 = rec->f08 + 1;
        break;
    case 8:
        if (D_80098A58 & 0x08000000) {
            break;
        }
        if (!(*(u16 *)grp & 2)) {
            func_800322A8((u8 *)rec, 2, 0);
            func_8001A050(0x104, &rec->pos);
        } else {
            rec->f08 = rec->f08 + 1;
        }
        rec->f08 = rec->f08 + 1;
        break;
    case 6:
    case 9:
        if (rec->fA7 < 0) {
            rec->f08 = rec->f08 + 1;
        }
        func_80032488(rec);
        break;
    case 10:
        func_8002EE90(0x3FE, 2);
        func_80042314((u8 *)pl);
        pl->f184 = 0;
        pl->f00 = pl->f00 | 2;
        *(u16 *)grp &= 0xFFFD;
        rec->f08 = 1;
        break;
    }
    func_80051B68((u8 *)rec, 1, 0, 0);
    func_800341BC((u8 *)&rec->pos, 0x28, 0, 0x8000, rec->f01, grp + 0x18, 0x04000000, 0, 0x80); /* PS1-layout */
    *(u32 *)(grp + 0x18) = 0; /* PS1-layout */
}

/* Per frame: fAD = fAC and f15E = 0x4210. When f08 is nonzero mask 0x1 of the halfword f308 is
 * set if func_8003648C(rec + 0x328, rec) is nonzero, else cleared. Calls D_80131E18[f08](rec),
 * then func_80051B68(rec, 1, -1, 0x01000000) when f08 is 0, else func_800341BC on the group at
 * +0x308 with f01. When fAD equals (u8)fAC it calls func_80032488(rec); it ends by clearing the
 * word at +0x320. */
void func_8010D00C(StgRec *arg0) {
    u8 *temp_s1;

    arg0->fAD = arg0->fAC;
    temp_s1 = (u8 *)arg0 + 0x308; /* PS1-layout */
    arg0->f15E = 0x4210;
    if (arg0->f08 != 0) {
        if (func_8003648C((u8 *)arg0 + 0x328, (u8 *)arg0) != 0) { /* PS1-layout */
            *(u16 *)temp_s1 = *(u16 *)temp_s1 | 1;
        } else {
            *(u16 *)temp_s1 = *(u16 *)temp_s1 & 0xFFFE;
        }
    }
    PS1_FN(StgFn, D_80131E18[arg0->f08])(arg0);
    if (arg0->f08 == 0) {
        func_80051B68((u8 *)arg0, 1, -1, 0x01000000);
    } else {
        func_800341BC(temp_s1 + 8 /* PS1-layout */, *(s16 *)(temp_s1 + 0x16 /* PS1-layout */), 0, 0x8000, arg0->f01, temp_s1 + 0x18 /* PS1-layout */, *(s32 *)(temp_s1 + 4 /* PS1-layout */), 0, 0);
    }
    if (arg0->fAD == (u8)arg0->fAC) {
        func_80032488(arg0);
    }
    *(s32 *)(temp_s1 + 0x18) = 0; /* PS1-layout */
}

/* Switch on f09. 0: calls func_8010CA38 and func_800322A8(rec, 0, 0) and advances f09. 1: when the player's f184 holds this record,
 * advances f09 if func_8010D4B4 returns nonzero in its low byte, else clears f184. 2: advances f09. 3: calls func_8005382C(4, D_8008CE74,
 * -1), func_800322A8(rec, 1, 0) and func_8001A050(0x103, &pos), advances f09 and continues into 4. 4: clears f184, sets the state to 1 and
 * advances f09. 5: decrements the state; at 0 sets f08 = 1, f09 = 0, the state to 0x2D and the word at record +0x30C to 0x048C0002. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_8010D124(StgRec *rec) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    u8 *sub = (u8 *)rec + 0x308; /* PS1-layout: the sub-record, its address is formed before the switch as in the original */

    switch (rec->f09) {
    case 0:
        func_8010CA38(rec);
        func_800322A8((u8 *)rec, 0, 0);
        rec->f09++;
        break;
    case 1:
        if (pl->f184 == PS1_A(rec)) {
            if (func_8010D4B4(rec) & 0xFF) { /* matching form: the mask tests the byte result (without it the test is on the full word) */
                rec->f09++;
            } else {
                pl->f184 = 0;
            }
        }
        break;
    case 2:
        rec->f09++;
        break;
    case 3:
        func_8005382C(4, D_8008CE74, -1);
        func_800322A8((u8 *)rec, 1, 0);
        func_8001A050(0x103, &rec->pos);
        rec->f09++;
        /* fallthrough */
    case 4:
        pl->f184 = 0;
        rec->state = 1;
        rec->f09++;
        break;
    case 5:
        rec->state--;
        if (rec->state == 0) {
            rec->f08 = 1;
            rec->f09 = 0;
            rec->state = 0x2D;
            *(u32 *)(sub + 4) = 0x048C0002; /* PS1-layout */
        }
        break;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8010C530", func_8010D124);
#endif

/* Switch on f09: case 0 steps f09 and falls into case 1, which decrements the byte at +0x0A and,
 * when it reaches 0, sets f08 = 3 and f09 = 0. Always ends with func_8010D54C(rec). */
void func_8010D284(StgRec *arg0) {
    u8 step = arg0->f09;
    u8 left;

    switch (step) {
    case 0:
        arg0->f09 = step + 1;
    case 1:
        left = *((u8 *)arg0 + 0xA) - 1; /* PS1-layout: the countdown byte past f09 */
        *((u8 *)arg0 + 0xA) = left; /* PS1-layout */
        if (left == 0) {
            arg0->f08 = 3;
            arg0->f09 = 0;
        }
        break;
    }
    func_8010D54C(arg0);
}

/* Switch on f09. Case 0 steps f09 when mask 0x1 of f308 is set. Cases 1, 3 and 5 call
 * func_8010D694(rec) and, when its low byte is nonzero, set the state byte to 4 and step f09.
 * Cases 2, 4 and 6 decrement the state byte and step f09 when it reaches 0. Case 7 sets f08 = 1,
 * f09 = 0 and the state byte to 0x1E. Always ends with func_8010D54C(rec). */
void func_8010D2F4(StgRec *arg0) {
    u16 *flags = &arg0->f308;

    switch (arg0->f09) {
    case 0:
        if (*flags & 1) {
            arg0->f09 = arg0->f09 + 1;
        }
        break;
    case 1:
    case 3:
    case 5:
        if (func_8010D694(arg0) & 0xFF) {
            arg0->state = 4;
            arg0->f09 = arg0->f09 + 1;
        }
        break;
    case 2:
    case 4:
    case 6:
        arg0->state = arg0->state - 1;
        if (!(arg0->state & 0xFF)) {
            arg0->f09 = arg0->f09 + 1;
        }
        break;
    case 7:
        arg0->f08 = 1;
        arg0->f09 = 0;
        arg0->state = 0x1E;
        break;
    }
    func_8010D54C(arg0);
}

/* Takes a record from func_80031618(); when it is non-NULL it sets its kind = 5, f2 = 0x80, f3 =
 * 0 and f38 = the position at +0x310 of rec, then calls func_80047148(rec, &pos) and
 * func_80031824(rec). */
void func_8010D3D0(StgRec *arg0) {
    StgFx *fx = (StgFx *)func_80031618();

    if (fx != 0) {
        fx->kind = 5;
        fx->f2 = 0x80;
        fx->f3 = 0;
        fx->f38 = *(StgPos *)((u8 *)arg0 + 0x310); /* PS1-layout */
        func_80047148(arg0, &arg0->pos);
        func_80031824((u8 *)arg0);
    }
}

/* Calls func_80031824(rec). */
void func_8010D448(StgRec *arg0) {
    func_80031824((u8 *)arg0);
}

/* Readiness test of a stage record: 1 when scene flag 0x400 + f0C is still clear and the
 * signed byte f0E is set (not -1), else 0. States 1 and 7 of func_8010CBD4 wait on it; they
 * test only the low byte. Written as an early return: a single `return a && b` form turns
 * into gcc's store-flag tail. */
s32 func_8010D468(StgRec *obj) {
    if (Sce_flag_test(obj->f0C + 0x400) != 0 || (s8)obj->f0E == -1) {
        return 0;
    }
    return 1;
}

s32 func_80030418(u8 *, u8 *, s16 *, s32 *);
/* Copies the position at +0x180 of rec to +0xC4 and the player's pos to the player's fC4, builds
 * the three halfwords {2, 9, 4} and calls func_80030418(rec, player, those, buffer); returns 0
 * when its result has mask 0x10 set, else 1. */
s32 func_8010D4B4(StgRec *arg0) {
    s32 sp10[4];
    s16 sp20[3];

    *(StgPos *)((u8 *)arg0 + 0xC4) = *(StgPos *)((u8 *)arg0 + 0x180); /* PS1-layout */
    ((PL_WORK *)D_800B51B0)->fC4 = ((PL_WORK *)D_800B51B0)->pos;
    sp20[0] = 2;
    sp20[1] = 9;
    sp20[2] = 4;
    if (func_80030418((u8 *)arg0, D_800B51B0, sp20, sp10) & 0x10) {
        return 0;
    }
    return 1;
}

/* The same function as st09's func_8010AAB4 (identical asm: tools/families.py).
 * The same function as st00's func_80107488 (identical asm: tools/families.py). */
/* Applies the low 24-bit damage value when the packed flags allow it.
 * Saves prior life, sets the damage countdown and brightness, and selects
 * f08 = 4 on nonpositive life. The actor identity is unknown. */
void func_8010D54C(StgRec *rec) {
    u32 damage_amount;
    u32 damage_flags;

    damage_flags = *(u32 *)&rec->f320; /* vx and vy as one word */
    damage_amount = damage_flags & (0x1000000 - 1); /* low 24 bits: the damage amount */
    if ((damage_amount != 0) && (damage_flags & 0x38000000)) {
        rec->fB2 = rec->f6E;
        rec->f6E -= damage_amount;
        rec->f30A = 0xA;
        if (rec->f6E <= 0) {
            rec->f08 = 4;
            rec->f09 = 0;
        }
        rec->f15E = 0x7FFF;
    }
}

/* Rotates an offset about Y and writes it to the vector at arg0 (also returned). When arg2 is
 * negative, arg2 and arg4 are negated and 0x800 is added to the heading arg1. The vector (arg4,
 * arg3, -arg2) goes through a matrix built by RotMatrixY(heading) and ApplyMatrixSV. */
void *func_8010D5B4(void *arg0, s32 arg1, s16 arg2, s16 arg3, s32 arg4) {
    StgPos in;
    StgPos out;
    s32 mtx[8];
    s16 var_s2;
    s16 var_s1;
    s32 var_a0;

    var_a0 = arg1;
    var_s2 = arg2;
    var_s1 = arg4;
    if (arg2 < 0) {
        var_s2 = -arg2;
        var_s1 = -arg4;
        var_a0 += 0x800;
    }
    mtx[0] = 0x1000;
    mtx[1] = 0;
    mtx[2] = 0x1000;
    mtx[3] = 0;
    mtx[4] = 0x1000;
    mtx[5] = 0;
    mtx[6] = 0;
    mtx[7] = 0;
    RotMatrixY(var_a0, (MATRIX *)mtx);
    in.x = var_s1;
    in.y = arg3;
    in.z = -var_s2;
    ApplyMatrixSV((MATRIX *)mtx, (SVECTOR *)&in, (SVECTOR *)&out);
    *(StgPos *)arg0 = out;
    return arg0;
}

/* Takes a record m from func_80031518(); when it is non-NULL: flag = 3, kind = 6, byte 3 = 0,
 * func_8002FEA4(rec, 0x6E, 0, 0), rec pos.y -= 0x3C, m pos = rec pos and m fix = pos << 16; the
 * words at m+0x9C = 0x20 and m+0xA0 = 0x10 and the halfword at m+0x64 = rec f56, then rec pos
 * and fix are restored from pos2 and fix2 and func_8001A050(0xB2, &pos) is called. Returns
 * whether m was non-NULL. */
#ifdef NON_MATCHING
s32 func_8010D694(StgRec *arg0) {
    u8 *temp_v0;
    StgMove *r;
    StgMove *m;
    u16 f56;

    temp_v0 = func_80031518();
    if (temp_v0 != NULL) {
        m = (StgMove *)temp_v0;
        r = (StgMove *)arg0;
        ((ObjHdr *)temp_v0)->flag = 3;
        ((ObjHdr *)temp_v0)->kind = 6;
        temp_v0[3] = 0; /* PS1-layout: pad3 of the pool header (ObjHdr) */
        func_8002FEA4((u8 *)arg0, 0x6E, 0, 0);
        r->pos.y -= 0x3C;
        m->pos = r->pos;
        m->fix.x = (s32)((u32)m->pos.x << 0x10);
        m->fix.y = (s32)((u32)m->pos.y << 0x10);
        m->fix.z = (s32)((u32)m->pos.z << 0x10);
        /* device: carry temp across a store, refused 2026-11-02 */
        f56 = (u16)arg0->f56;
        *(u32 *)(temp_v0 + 0x9C) = 0x20; /* PS1-layout */
        *(u32 *)(temp_v0 + 0xA0) = 0x10; /* PS1-layout */
        *(u16 *)(temp_v0 + 0x64) = f56; /* PS1-layout */
        r->pos = r->pos2;
        r->fix = r->fix2;
        func_8001A050(0xB2, &r->pos);
    }
    return temp_v0 != NULL;
}
#else
INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8010C530", func_8010D694);
#endif

/* Runs the state handler of a stage record: calls the function that the table D_80131E44 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_8010D7AC(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_80131E44[obj->f08])(obj);
}

extern u8 D_80131E50[];

/* Sets shield and motion fields from the actor type descriptor, including life and flags.
 * Runs bank/model setup and the animation helper, then enters state 1. */
/* FUNCTIONAL: equivalence checked against the asm by the functest (src/pc/functest/st1a_Stg_actor_init.c). The best plain form is 8 differing lines (score 240, docs/hard-m7-sweep82.md): the four word stores at
 * +0x358 / +0x35C / +0x368 / +0x36C land late in cc1's order, the target has them right after the store of fB2 and before the second type lookup. The same asm is st09's Stg_actor_init and st14's Stg_actor_init
 * (they differ in the address stored at +0x78).
 *
 * The set-up of an actor record (PS1-layout offsets): the shield halfwords 0x158..0x15C = 0x200 and 0x15E = 0x4210, the motion halfwords +0x44..+0x58 cleared, the first byte |= 2, the bank wrapper
 * func_8002F9C4, func_80036478 on the sub-block at +0x348 (4, -0x60), the table address at +0x78, +0x74 = 0; the life 0x6E and the gauge 0xB0 are byte +8 of the object type record (looked up through
 * D_80098844 and the record's byte +2) times 16, 0xB2 = 0, the words +0x358 / +0x35C / +0x368 / +0x36C cleared, +0x37C = 0x100, +0x37E = 0x40, the word +0x378 = byte +0xB of the type record | 0x01000000
 * (read after the clears), func_800322A8 on the record, then the state f08 = 1, f09 = state = f0B = 0. */
#ifdef NON_MATCHING
void Stg_actor_init(StgRec *actor) {
    u32 type_flags;

    actor->f158 = 0x02000200;
    actor->f15C = 0x200;
    actor->f15E = 0x4210;
    actor->f54 = 0;
    actor->f58 = 0;
    actor->f48 = 0;
    actor->f46 = 0;
    actor->f44 = 0;
    actor->f50 = 0;
    actor->f4E = 0;
    actor->f4C = 0;
    actor->f00 |= 2;
    func_8002F9C4((u8 *)actor, 0);
    func_80036478((u8 *)actor + 0x348 /* PS1-layout */, 4, -0x60);
    actor->f78 = PS1_A(D_80131E50);
    actor->f74 = 0;
    actor->fB0 = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8] << 4;
    actor->f6E = actor->fB0;
    actor->fB2 = 0;
    *(u32 *)((u8 *)actor + 0x358) /* PS1-layout */ = 0;
    *(u32 *)((u8 *)actor + 0x35C) /* PS1-layout */ = 0;
    *(u32 *)((u8 *)actor + 0x368) /* PS1-layout */ = 0;
    *(u32 *)((u8 *)actor + 0x36C) /* PS1-layout */ = 0;
    type_flags = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xB] | 0x01000000;
    actor->f37C = 0x100;
    actor->f37E = 0x40;
    *(u32 *)((u8 *)actor + 0x378) /* PS1-layout: the word over f378 and f37A */ = type_flags;
    func_800322A8((u8 *)actor, 0, 0);
    actor->f08 = 1;
    actor->f09 = 0;
    actor->state = 0;
    actor->f0B = 0;
}
#else
INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8010C530", Stg_actor_init);
#endif

/* Per-frame step of a stage object (its kind is not known; the mode handlers are the table D_80131E5C, indexed by f09): saves the position, fixed-point position and rotation
 * (pos2, fix2, rot2), sets the colour halfword f15E to 0x4210 and copies the animation number fAC to fAD (the previous one), then runs func_8010DA60. Unless f08 is 2 it
 * steps the chase record at +0x348 (StgChase348: func_8003648C, result stored in hit at +0x358), calls the mode handler, restarts the animation when fAC changed (func_800322A8; the plain tick
 * func_80032488 otherwise), runs func_8010DDAC and func_8010DD24 and, with f00 bit 1 set, draws the object (func_8002C8CC).
 * The same function as st14's func_8010B840 (identical asm: tools/families.py). */
void func_8010D914(StgRec *rec) {
    StgMove *mv = (StgMove *)rec; /* PS1-layout */
    StgChase348 *tail = (StgChase348 *)((u8 *)rec + 0x348); /* PS1-layout; D7 ruling: a typed sub-record, two field uses (chase, hit) */

    mv->pos2 = mv->pos;
    mv->fix2 = mv->fix;
    mv->rot2 = mv->rot;
    rec->f15E = 0x4210;
    rec->fAD = rec->fAC;
    rec->pad75[0] = rec->f74; /* PS1-layout: the byte after f74, copied */
    func_8010DA60(rec);
    if (rec->f08 != 2) {
        tail->hit = func_8003648C(tail->chase, (u8 *)rec);
        PS1_FN(StgFn, D_80131E5C[rec->f09])(rec);
        if ((u8)rec->fAC != rec->fAD) {
            func_800322A8((u8 *)rec, (u8)rec->fAC, 0);
        } else {
            func_80032488(rec);
        }
        func_8010DDAC(rec);
        func_8010DD24(rec);
        if (rec->f00 & 2) {
            func_8002C8CC((u8 *)rec, 0x78, 0x200, 0);
        }
    }
}

/* Damage check: fB2 is decremented while nonzero; dmg is the low 24 bits of the word at +0x368
 * and 0 returns. With f09 == 6 or 8 it only calls func_8001A050(0xA3, &pos). With f09 == 7: f6E
 * is reduced by dmg, func_8001A050(0xA0, &pos) is called, f15E = 0x7FFF; at f6E <= 0 it fills a
 * func_80031618() record (kind 5, f2 0x80, f3 0, f38 = pos), calls func_80047148, sets f08 = 2,
 * f09 = 0, state = 0; else f386 += dmg and, if mask 0x20000000 of the word is set or f386 >= 16
 * times the limit (byte 9 of the type record), fAC = 5, func_8010DC90(rec), f09 = 8, state = 0.
 * For other f09, fB2 += dmg and the same two tests (the size test on fB2 in place of f386) set fAC = 3, fB2 = f386 =
 * 0, the word at
 * +0x378 = byte 0xB of the type record | 0x01000000, func_8010DC90(rec), f09 = 6, state = 0;
 * otherwise func_8001A050(0xA3, &pos). */
void func_8010DA60(StgRec *r) {
    s32 dmg;
    u8 st;
    s32 hit;
    u8 lim;
    s16 t;
    StgFx *fx;

    if (r->fB2 != 0) {
        r->fB2 = r->fB2 - 1;
    }
    dmg = *(u32 *)((u8 *)r + 0x368) & 16777215; /* PS1-layout: the word over f368 and f36A */
    if (dmg == 0) {
        return;
    }
    st = r->f09;
    hit = st == 6; /* the flag form, not st == 6 || st == 8: that one compiles to two branches */
    if (st == 8) {
        hit = 1;
    }
    if (hit) {
        func_8001A050(0xA3, &r->pos);
        return;
    }
    lim = PS1_P(u8, PS1_P(u32, D_80098844)[r->f02])[9];
    if (st == 7) {
        r->f6E = (u16)r->f6E - dmg;
        func_8001A050(0xA0, &r->pos);
        r->f15E = 0x7FFF;
        if (r->f6E <= 0) {
            fx = (StgFx *)func_80031618();
            if (fx != 0) {
                fx->kind = 5;
                fx->f2 = 0x80;
                fx->f3 = 0;
                fx->f38 = r->pos;
            }
            func_80047148(r, &r->pos);
            r->f08 = 2;
            r->f09 = 0;
            r->state = 0;
            return;
        }
        t = ((StgRec386 *)r)->f386 + dmg; /* PS1-layout */
        ((StgRec386 *)r)->f386 = t;
        if ((*(u32 *)((u8 *)r + 0x368) & 0x20000000) /* PS1-layout */ || (t >= lim * 16)) {
            r->fAC = 5;
            func_8010DC90(r);
            r->f09 = 8;
            r->state = 0;
            return;
        }
    } else {
        t = (u16)r->fB2 + dmg;
        r->fB2 = t;
        if ((*(u32 *)((u8 *)r + 0x368) & 0x20000000) /* PS1-layout */ || (t >= lim * 16)) {
            r->fAC = 3;
            r->fB2 = 0;
            ((StgRec386 *)r)->f386 = 0;
            *(u32 *)((u8 *)r + 0x378) = PS1_P(u8, PS1_P(u32, D_80098844)[r->f02])[0xB] | 0x01000000; /* PS1-layout: the word over f378 and f37A */
            func_8010DC90(r);
            r->f09 = 6;
            r->state = 0;
            return;
        }
        func_8001A050(0xA3, &r->pos);
    }
}

/* Calls func_8001A050(0x197, &pos), then func_80031F84(&pos, rec + 0x370, f56, 0); when its
 * result has any of mask 0xFFFF0000, f56 = (result + 0x800) & 0xFFF, else f56 = the result. Sets
 * f44 = 0x80, f46 = -0x280, f4E = 0x40 and calls func_8010E588(rec). */
void func_8010DC90(void *arg) {
    StgRec *arg0 = (StgRec *)arg;
    StgPos *temp_s0;
    s32 temp_v0;

    temp_s0 = &arg0->pos;
    func_8001A050(0x197, temp_s0);
    temp_v0 = func_80031F84(temp_s0, (u8 *)arg0 + 0x370 /* PS1-layout */, arg0->f56, 0);
    if (temp_v0 & 0xFFFF0000) {
        arg0->f56 = (s16) ((temp_v0 + 0x800) & 0xFFF);
    } else {
        arg0->f56 = (s16) temp_v0;
    }
    arg0->f44 = 0x80;
    arg0->f46 = -0x280;
    arg0->f4E = 0x40;
    func_8010E588(arg0);
}

/* Clears the word at +0x368, copies pos to +0x360 and lowers the halfword f362 by 0x50, then
 * calls func_800341BC(rec + 0x360, 0x50, 0, 0x8000, f01, rec + 0x368, the word at +0x378 |
 * 0x04080000, 0x800000, 0). */
void func_8010DD24(StgRec *r) {
    *(u32 *)((u8 *)r + 0x368) = 0; /* PS1-layout: a word over f368 and f36A */
    *(StgPos *)((u8 *)r + 0x360) /* PS1-layout */ = ((StgMove *)r)->pos;
    r->f362 = r->f362 - 0x50;
    func_800341BC((u8 *)r + 0x360 /* PS1-layout: the address of record +0x360 passed to func_800341BC as a byte pointer */, 0x50, 0, 0x8000, r->f01, (u8 *)r + 0x368 /* PS1-layout: the address of record +0x368 (f368) passed to func_800341BC as a byte pointer */, *(u32 *)((u8 *)r + 0x378) /* PS1-layout: a word over f378 and f37A */ | 0x04080000, 0x800000, 0);
}

/* Ground check: builds a flag word at +0x35C (bit 0 when func_8004B414 returns a bit in 0xF00). If f74 is 0, compares the
 * ground height from func_80048E6C with the halfword at +0x2E: equal snaps pos.y and fix.y to it; unequal with pad75[0] == 0
 * restores pos/fix from pos2/fix2 and sets bit 2 of the flag word. Then (still only when f74 is 0) sets bit 1 of the flag word. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_8010DDAC(StgRec *r) {
    u8 *s1;
    s32 v;

    *(u32 *)((u8 *)r + 0x35C) = 0; /* PS1-layout */
    s1 = (u8 *)r + 0x348; /* PS1-layout */
    if (func_8004B414((u8 *)r) & 0xF00) {
        *(u32 *)((u8 *)r + 0x35C) |= 1; /* PS1-layout */
    }
    if ((s8)r->f74 == 0) {
        v = func_80048E6C((u8 *)r);
        if (v != *(s16 *)((u8 *)r + 0x2E)) { /* PS1-layout */
            if ((s8)r->pad75[0] == 0) {
                ((StgMove *)r)->pos = ((StgMove *)r)->pos2;
                ((StgMove *)r)->fix = ((StgMove *)r)->fix2;
                *(u32 *)((u8 *)r + 0x35C) |= 4; /* PS1-layout */
            }
        } else {
            ((StgMove *)r)->pos.y = v;
            ((StgMove *)r)->fix.y = (s32)((u32)v << 0x10);
        }
        *(u32 *)(s1 + 0x14) |= 2; /* PS1-layout */
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8010C530", func_8010DDAC);
#endif

/* When the word at +0x358 is nonzero: fAC = 1, f44 = 0x20, f46 = 0, f4E = 0, f09 = 3, state = 0. */
void func_8010DEA4(StgRec *arg0) {
    if (*(u32 *)((u8 *)arg0 + 0x358) /* PS1-layout */ != 0) {
        arg0->fAC = 1;
        arg0->f44 = 0x20;
        arg0->f46 = 0;
        arg0->f4E = 0;
        arg0->f09 = 3;
        arg0->state = 0;
    }
}

/* Decrements the halfword f37C; at 0 it calls func_8010E5F8(rec), else func_8010DEA4(rec). */
void func_8010DEDC(StgRec *arg0) {
    u16 temp_v0;

    temp_v0 = arg0->f37C - 1;
    arg0->f37C = temp_v0;
    if (!(temp_v0 & 0xFFFF)) {
        func_8010E5F8(arg0);
        return;
    }
    func_8010DEA4(arg0);
}

void func_8010E5E0(StgRec *arg0);

/* When the word at +0x35C has mask 0x5 set it calls func_8010E624(rec) and returns. Otherwise it
 * decrements f37E; at 0 it calls func_8010E5E0(rec) and returns; else func_8002FEA4(rec, f44,
 * f46, f48) and func_8010DEA4(rec). */
void func_8010DF28(StgRec *arg0) {
    u16 temp_v0;

    if (*(u32 *)((u8 *)arg0 + 0x35C) /* PS1-layout */ & 5) {
        func_8010E624(arg0);
        return;
    }
    temp_v0 = (u16) arg0->f37E - 1;
    arg0->f37E = temp_v0;
    if (temp_v0 == 0) {
        func_8010E5E0(arg0);
        return;
    }
    func_8002FEA4((u8 *)arg0, (s32) arg0->f44, (s32) arg0->f46, (s32) arg0->f48);
    func_8010DEA4(arg0);
}

/* Compares f56 with the halfword at +0x384: when equal it calls func_8010E5F8(rec); otherwise
 * f56 moves by +0x10 when that halfword is >= f56, else by -0x10, then f56 &= 0xFFF and
 * func_8010DEA4(rec) is called. */
void func_8010DFB8(StgRec *arg0) {
    /* kept s16: widening changes the code (the function shrinks by 4 bytes) */
    s16 cur;
    s32 goal;

    cur = arg0->f56;
    goal = *(s16 *)((u8 *)arg0 + 0x384); /* PS1-layout */
    if (cur == goal) {
        func_8010E5F8(arg0);
        return;
    }
    if (goal >= cur) {
        arg0->f56 = cur + 0x10;
    } else {
        arg0->f56 = cur - 0x10;
    }
    arg0->f56 = (u16)arg0->f56 & 0xFFF;
    func_8010DEA4(arg0);
}

/* When the word at +0x35C has mask 0x5 set it calls func_8010E624(rec) and returns. Otherwise
 * f56 = (f56 + func_80031BEC(&pos, &player pos, f56, 0x40)) & 0xFFF and func_8002FEA4(rec, f44,
 * f46, f48); then when func_80031DCC(rec + 0x1C, f56, 0x400, &player fix, D_800B5206[0], 0x800)
 * is nonzero and (u32)f80 <= 0xF4240: f380 = 0x10, fAC = 2, f09 = 4, state = 0. */
void func_8010E01C(StgRec *arg0) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    if (*(u32 *)((u8 *)arg0 + 0x35C) /* PS1-layout */ & 5) {
        func_8010E624(arg0);
        return;
    }
    arg0->f56 = ((u16)arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl->pos, arg0->f56, 0x40)) & 0xFFF;
    func_8002FEA4((u8 *)arg0, (s32)arg0->f44, (s32)arg0->f46, (s32)arg0->f48);
    if ((func_80031DCC((VECTOR *)((u8 *)arg0 + 0x1C /* PS1-layout */), arg0->f56, 0x400, (VECTOR *)&pl->fix, D_800B5206[0], 0x800) != 0) && ((u32)arg0->f80 <= 0xF4240U)) {
        arg0->f380 = 0x10;
        arg0->fAC = 2;
        arg0->f09 = 4;
        arg0->state = 0;
    }
}

/* Runs the state handler of a stage record: calls the function that the table D_80131E80 holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void func_8010E100(StgRec *obj) {
    PS1_FN(StgFn, D_80131E80[obj->state])(obj);
}

/* f56 = (f56 + func_80031BEC(&pos, D_800B51C4, f56, 0x40)) & 0xFFF; calls func_8001A050(0x196,
 * &pos) when fA4 is 0 or 4. Decrements f380; at 0 it sets f380 = 0x3C, f44 = 0x200, f46 = 0, f4E
 * = 0, the word at +0x378 = byte 0xA of the type record | 0x01000000, and steps the state byte. */
void func_8010E13C(StgRec *arg0) {
    s32 var_a1;
    u16 temp_v0;
    u8 temp_v1;
    u8 temp_v2;
    u8 temp_v3;

    arg0->f56 = (s16)(((u16)arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x40)) & 0xFFF);
    temp_v1 = arg0->fA4;
    var_a1 = temp_v1 == 0;
    if (temp_v1 == 4) {
        var_a1 = 1;
    }
    if (var_a1 != 0) {
        func_8001A050(0x196, (StgPos *)&arg0->pos);
    }
    temp_v0 = arg0->f380 - 1;
    arg0->f380 = temp_v0;
    if (!(temp_v0 & 0xFFFF)) {
        arg0->f380 = 0x3C;
        arg0->f44 = 0x200;
        arg0->f46 = 0;
        arg0->f4E = 0;
        temp_v2 = arg0->state;
        temp_v3 = PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[0xA];
        arg0->state = (u8)(temp_v2 + 1);
        *(u32 *)((u8 *)arg0 + 0x378) = temp_v3 | 0x01000000; /* PS1-layout */
    }
}

/* Hit test: the end flag is set when the word at +0x35C has mask 0x1 (with mask 0x80 of f06 it
 * also calls func_800398F8(0x1E, 0x3E8, 0x1388, &pos)), when the same word has mask 0x4, or when
 * f380 decremented reaches 0; func_8001A050(0x196, &pos) is called when fA4 is 0 or 4. With the
 * flag set: fAC = 0, f380 = 0x30, the word at +0x378 = byte 0xB of the type record | 0x01000000,
 * state byte stepped and return; otherwise func_8002FEA4(rec, f44, f46, f48). */
void func_8010E21C(StgRec *arg0) {
    s32 var_a0;
    s32 var_s1;
    u16 temp_v0;
    u8 temp_v1;
    u8 temp_v2;
    u8 temp_v3;
    StgTail348 *temp_s2;

    var_s1 = 0;
    temp_s2 = (StgTail348 *)((u8 *)arg0 + 0x348); /* PS1-layout: the sub-record at +0x348, viewed as StgTail348 */
    if (*(u32 *)((u8 *)arg0 + 0x35C) & 1) { /* PS1-layout: a word over 0x35C and 0x35E */
        var_s1 = 1;
        if (arg0->f06 & 0x80) {
            func_800398F8(0x1E, 0x3E8, 0x1388, (s16 *)((u8 *)arg0 + 0x14)); /* PS1-layout: position at +0x14 */
        }
    }
    temp_v1 = arg0->fA4;
    var_a0 = temp_v1 == 0;
    if (temp_v1 == 4) {
        var_a0 = 1;
    }
    if (var_a0 != 0) {
        func_8001A050(0x196, (StgPos *)&arg0->pos);
    }
    if (*(u32 *)((u8 *)temp_s2 + 0x14) & 4) { /* PS1-layout: a word over the padC bytes of the tail */
        var_s1 = 1;
    }
    temp_v0 = temp_s2->u38.h.f380 - 1;
    temp_s2->u38.h.f380 = temp_v0;
    if (!(temp_v0 & 0xFFFF)) {
        var_s1 = 1;
    }
    if (var_s1 != 0) {
        arg0->fAC = 0;
        temp_v3 = PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[0xB];
        temp_s2->u38.h.f380 = 0x30;
        *(u32 *)((u8 *)temp_s2 + 0x30) = temp_v3 | 0x01000000; /* PS1-layout: a word over the padC bytes of the tail */
        temp_v2 = arg0->state;
        arg0->state = (u8)(temp_v2 + 1);
        return;
    }
    func_8002FEA4((u8 *)arg0, (s32)arg0->f44, (s32)arg0->f46, (s32)arg0->f48);
}

/* Decrements the halfword f380; at 0 it calls func_8010E658(rec). */
void func_8010E354(StgRec *arg0) {
    u16 temp;

    temp = arg0->f380 - 1;
    arg0->f380 = temp;
    if (!(temp & 0xFFFF)) {
        func_8010E658((StgRec *)arg0);
    }
}

/* Sets f44 = 0 when the word at +0x35C has mask 0x5 set. Decrements f382; at 0 it calls
 * func_8010E5F8(rec) and returns; else f56 = (f56 + func_80031BEC(&pos, &player pos, f56, 0x80))
 * & 0xFFF and func_8002FEA4(rec, f44, f46, f48). */
void func_8010E390(StgRec *arg0) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    u16 temp_v0;

    if (*(u32 *)((u8 *)arg0 + 0x35C) /* PS1-layout */ & 5) {
        arg0->f44 = 0;
    }
    temp_v0 = arg0->f382 - 1;
    arg0->f382 = temp_v0;
    if (temp_v0 == 0) {
        func_8010E5F8(arg0);
        return;
    }
    arg0->f56 = ((u16)arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl->pos, arg0->f56, 0x80)) & 0xFFF;
    func_8002FEA4((u8 *)arg0, (s32)arg0->f44, (s32)arg0->f46, (s32)arg0->f48);
}

/* Calls func_8010E470(rec) when the state byte is 0, else func_8010E4F0(rec). */
void func_8010E430(StgRec *arg0) {
    if (arg0->state == 0) {
        func_8010E470(arg0);
    } else {
        func_8010E4F0(arg0);
    }
}

#ifdef NON_MATCHING
/* Applies the landing impulse, then advances the actor. */
void func_8010E470(StgRec *arg0) {
    func_8010E564(arg0);
    if ((s8)arg0->f74 == 0) {
        if (arg0->f09 == 6) {
            arg0->f44 = 0x40;
            arg0->f46 = -0xe0;
        } else {
            arg0->f44 = 0x40;
            arg0->f46 = -0xa0;
        }
        arg0->f4E = 0x20;
        arg0->state++;
    }
    func_8010E588(arg0);
}
#else
INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8010C530", func_8010E470);
#endif

/* Calls func_8010E564(rec). When the signed byte f74 is 0: with f09 == 6 it sets fAC = 4, f09 =
 * 7, state = 0, otherwise it calls func_8010E624(rec). When f74 is nonzero it calls
 * func_8010E588(rec). */
void func_8010E4F0(StgRec *arg0) {
    func_8010E564(arg0);
    if ((s8) arg0->f74 == 0) {
        if (arg0->f09 == 6) {
            arg0->fAC = 4;
            arg0->f09 = 7;
            arg0->state = 0;
            return;
        }
        func_8010E624(arg0);
        return;
    }
    func_8010E588(arg0);
}

/* When the word at +0x35C has mask 0x1 set, clears f44 and f48. */
void func_8010E564(StgRec *arg0) {
    if (*(u32 *)((u8 *)arg0 + 0x35C) /* PS1-layout */ & 1) {
        arg0->f44 = 0;
        arg0->f48 = 0;
    }
}

/* Sets f74 = 1, calls func_8002FEA4(rec, f44, f46, f48) and adds f4E to f46. */
void func_8010E588(StgRec *arg0) {
    arg0->f74 = 1;
    func_8002FEA4((u8 *)arg0, arg0->f44, arg0->f46, arg0->f48);
    arg0->f46 = (u16) arg0->f46 + (u16) arg0->f4E;
}

/* Empty handler; its arguments are unused and it makes no calls.
 * The owning object is unidentified. */
void func_8010E5D8(StgRec *unused) {}

/* Sets f37C = 0x100, fAC = 0, f09 = 0, state = 0. */
void func_8010E5E0(StgRec *arg0) {
    arg0->f37C = 0x100;
    arg0->fAC = 0;
    arg0->f09 = 0;
    arg0->state = 0;
}

/* Sets fAC = 1, f44 = 0x18, f46 = 0, f4E = 0, f37E = 0x40, f09 = 1, state = 0. */
void func_8010E5F8(StgRec *arg0) {
    arg0->fAC = 1;
    arg0->f44 = 0x18;
    arg0->f46 = 0;
    arg0->f4E = 0;
    arg0->f37E = 0x40;
    arg0->f09 = 1;
    arg0->state = 0;
}

/* Sets fAC = 1 (when it was not), f09 = 2, state = 0, and the halfword at +0x384 = (f56 + 0x800)
 * & 0xFFF. */
void func_8010E624(StgRec *arg0) {
    if ((u8) arg0->fAC != 1) {
        arg0->fAC = 1;
    }
    arg0->f09 = 2;
    arg0->state = 0;
    *(s16 *)((u8 *)arg0 + 0x384) = (s16) (((u16) arg0->f56 + 0x800) & 0xFFF); /* PS1-layout */
}

/* Sets fAC = 2, f44 = -0x80, f382 = 0xC, f46 = 0, f4E = 0, f09 = 5, state = 0. */
void func_8010E658(StgRec *arg0) {
    arg0->fAC = 2;
    arg0->f44 = -0x80;
    arg0->f382 = 0xC;
    arg0->f46 = 0;
    arg0->f4E = 0;
    arg0->f09 = 5;
    arg0->state = 0;
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of func_80031824, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_8010E688(StgRec *rec) {
    func_80031824((u8 *)rec);
}

/* The group at +0x348 of the record (PS1-layout, partial): the flags (bit 0: fire the effect, bit 1: a second effect, bit 5: the touch test of the group at +0x388),
 * the colour halfwords and the vector the effects are fired from (a copy of f180[0], moved by the heading), then the two request words that are cleared every frame. */
typedef struct {
    u16 flags;      /* 0x00 */
    u8 pad02[0xE];
    u16 f10;        /* 0x10 */
    u8 pad12[2];
    s16 f14;        /* 0x14 */
    u8 pad16[2];
    u16 vx;         /* 0x18 */
    u16 vy;         /* 0x1A */
    u16 vz;         /* 0x1C */
    u16 vw;         /* 0x1E */
    u32 f20;        /* 0x20 */
    u8 pad24[0xC];
    u32 f30;        /* 0x30 */
    u32 f34;        /* 0x34: the effect request at f30 is two words (func_800341BC writes the second) */
} StgGrp348;
PS1_LAYOUT(StgGrp348, 0x38);

/* The per-frame step of an object of the stage 9 / stage 26 overlay that walks on the ground: copies the motion block, keeps the animation number and the state
 * byte, picks a random halfword into the group at +0x348 (+0x34A), calls its handler D_80131E98[f08], makes the 16.16 position from the halfword one, tests the record at
 * +0x388 (flag 0x20 of the group), restarts the animation when fAC changed or advances it (func_80032488), reads the ground height (func_80048E6C) and, with
 * f74 == 0, follows it: farther than 0x100 from the ground clears f03, below it rises by 0x28 a frame up to it, else sits on it. At the end the group's effect
 * requests are issued (flag 1: the 0x6E effect; flag 2 moves the point 100 units along the heading and issues the 0x50 effect) and their request words are cleared. */
void func_8010E6A8(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h; /* the table D_8012D62C calls it with the object header */
    StgGrp348 *g;
    s32 ground;

    arg0->fAD = arg0->fAC;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    *((u8 *)arg0 + 0x75) = arg0->f74; /* PS1-layout */
    arg0->f15E = 0x4210;
    *(u16 *)((u8 *)arg0 + 0x34A) = rand(); /* PS1-layout: the halfword over f2 and cnt of sub */
    PS1_FN(StgFn, D_80131E98[arg0->f08])(arg0);
    g = (StgGrp348 *)((u8 *)arg0 + 0x348); /* PS1-layout: the group at +0x348, viewed as StgGrp348 */
    ((StgMove *)arg0)->fix.x = (u32)arg0->pos.x << 16;
    ((StgMove *)arg0)->fix.y = (u32)arg0->pos.y << 16;
    ((StgMove *)arg0)->fix.z = (u32)arg0->pos.z << 16;
    if (func_8003648C((u8 *)arg0 + 0x388 /* PS1-layout */, (u8 *)arg0) != 0) {
        g->flags |= 0x20;
    } else {
        g->flags &= 0xFFDF;
    }
    if (arg0->fAD != (u8)arg0->fAC) { /* (u8) kept on fAC (fAD is an u8 already): without it 22 differing lines, 828 -> 836 B */
        func_800322A8((u8 *)arg0, (u8)arg0->fAC, 0); /* (u8) kept: without it 6 differing lines, 828 -> 836 B */
    } else {
        func_80032488(arg0);
    }
    func_8004B414((u8 *)arg0);
    ground = func_80048E6C((u8 *)arg0);
    if (*(s8 *)&arg0->f74 == 0) {
        if ((arg0->pos.y - (s16)ground < 0 ? -(arg0->pos.y - (s16)ground) : (arg0->pos.y - (s16)ground)) > 0x100) { /* (s16)ground kept: the original narrows the height to a halfword; without it 13 to 18 differing lines, 828 -> 832 or 840 B */
            arg0->f03 = 0;
        }
        if (arg0->pos.y < (s16)ground) { /* (s16) kept: without it 16 differing lines, 828 -> 832 B */
            arg0->pos.y += 0x28;
            if ((s16)ground < arg0->pos.y) { /* (s16) kept: without it 6 differing lines */
                arg0->pos.y = ground;
            }
        } else {
            arg0->pos.y = ground;
        }
    }
    func_8002C8CC((u8 *)arg0, 0x80, 0x200, 0);
    if (g->flags & 1) {
        *(SVECTOR *)((u8 *)g + 0x18) = arg0->f180[0]; /* PS1-layout: the vector vx..vw */
        func_800341BC((u8 *)g + 0x18 /* PS1-layout: the vector vx..vw */, 0x6E, 0, 0x8000, arg0->f01, (u8 *)g + 0x20 /* PS1-layout: f20 and the word after it */, g->f10 | 0x04880000, 0x800000, 0);
        if (g->flags & 2) {
            g->vx += (rsin(arg0->f56 + 0x800) * 100) >> 12;
            g->vz += (rcos(arg0->f56 + 0x800) * 100) >> 12;
            func_800341BC((u8 *)g + 0x18 /* PS1-layout: the vector vx..vw */, 0x50, 0, 0x8000, arg0->f01, (u8 *)g + 0x30 /* PS1-layout: f30 and the word after it */, g->f14 | 0x04880000, 0x800000, 0);
        }
    }
    g->f20 = 0;
    g->f30 = 0;
}

/* Initialiser: clears f54, f58, f64, f66 and f74/f75, sets bit 1 of f00 and f56 from f0C, calls func_8002F9C4, sets f158, f15A and f15C to
 * 0x200 and f15E to 0x4210, and calls func_80036478 on +0x388. From the per-kind record D_80098844[f02] it takes byte 8 times 16 (stored in
 * f6E, fB0 and fB2) and the bytes 0xB and 0xC (f354.z and f35C). Sets pos.y to the ground height (func_80048E6C), f08 to 1, f09 and the
 * state to 0, calls func_800322A8(rec, 5, 0), sets the sub-record f4 = 0xB4, f6 = 0 and flag bit 0, clears f350, f354.w, f35E and the words
 * at +0x368, +0x36C, +0x378 and +0x37C, and saves pos at +0x398. */
void Stg_ground_obj_init(StgRec *rec) {
    s32 hit_points;
    s32 ground_y;
    u8 *kind_rec;

    rec->f54 = 0;
    rec->f58 = 0;
    rec->f64 = 0;
    rec->f66 = 0;
    rec->f74 = 0;
    *(u8 *)((u8 *)rec + 0x75) = 0; /* PS1-layout */
    rec->f00 |= 2;
    rec->f56 = ((u32)(s32)rec->f0C << 9) & 0xE00;
    func_8002F9C4((u8 *)rec, 0);
    *(u16 *)&rec->f158 = 0x200;
    *(u16 *)((u8 *)rec + 0x15A) = 0x200; /* PS1-layout */
    rec->f15C = 0x200;
    func_80036478((u8 *)rec + 0x388 /* PS1-layout */, 3, -0xC8);
    kind_rec = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02]);
    hit_points = kind_rec[8] << 4; /* PS1-layout: a byte of an entry of the D_80098844 table: no record type */
    rec->f78 = (s32)PS1_A(D_80131E8C);
    rec->f6E = hit_points;
    rec->fB0 = hit_points;
    rec->fB2 = hit_points;
    ground_y = func_80048E6C((u8 *)rec);
    rec->pos.y = ground_y;
    rec->f20 = (u32)ground_y << 0x10;
    rec->f08 = 1;
    rec->f09 = 0;
    rec->state = 0;
    rec->f0B = 0;
    rec->f15E = 0x4210;
    func_800322A8((u8 *)rec, 5, 0);
    rec->sub.f4 = 0xB4;
    rec->sub.f6 = 0;
    rec->sub.flags |= 1;
    rec->f354.z = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[0xB];
    rec->f35C = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[0xC];
    rec->f354.w = 0;
    rec->f35E = 0;
    *(u32 *)((u8 *)rec + 0x368) = 0; /* PS1-layout */
    *(u32 *)((u8 *)rec + 0x36C) = 0; /* PS1-layout */
    *(u32 *)((u8 *)rec + 0x378) = 0; /* PS1-layout */
    *(u32 *)((u8 *)rec + 0x37C) = 0; /* PS1-layout */
    rec->f350 = 0;
    *(StgPos *)((u8 *)rec + 0x398) = rec->pos; /* PS1-layout */
}

s32 func_800302E4(u8 *, u8 *);
/* When f03 is nonzero and func_800302E4 between pos and the point saved at +0x398 is 0xB or more: f08 = 6, f09 = 0. Otherwise func_8010FB10
 * decides: a negative result gives f08 = 5, a positive one f08 = 2 and fAC = 0, both with f09 = 0. With a zero result and sub-record flag
 * 0x20 set, it adds func_80031BEC(own pos, player pos, f56, 0x34) to f56 (mod 0x1000) and, when fA7 is negative, clears fAC and increments
 * f08. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_8010EB74(StgRec *rec) {
    StgSub *sub = &rec->sub;
    s8 res; /* matching: res stays a signed byte (widening it removes the original sign extension of the call result, changes six listing lines and shrinks the function from 232 to 224 bytes) */
    s32 next;

    if (rec->f03 != 0 && func_800302E4((u8 *)&rec->pos, (u8 *)rec + 0x398 /* PS1-layout */) >= 0xB) {
        next = 6;
        goto set_state;
    }
    res = func_8010FB10(rec);
    if (res != 0) {
        if (res < 0) {
            next = 5;
set_state:
            rec->f08 = next;
            rec->f09 = 0;
        } else {
            rec->f08 = 2;
            rec->f09 = 0;
            rec->fAC = 0;
        }
        return;
    }
    if (sub->flags & 0x20) {
        PL_WORK *pl = (PL_WORK *)D_800B51B0;

        rec->f56 = (rec->f56 + (s16)func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x34)) & 0xFFF;
        if (rec->fA7 < 0) {
            rec->fAC = 0;
            rec->f08 += 1;
        }
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8010C530", func_8010EB74);
#endif

/* Calls func_8010FB10(arg0) (read as an s8): when negative, sets f08 = 5, f09 = 0 and returns.
 * Otherwise calls D_80131EB8[f09](arg0), then decrements sub.f4 and f350, each only when
 * nonzero. */
void func_8010EC5C(StgRec *arg0) {
    if ((s8)func_8010FB10(arg0) < 0) {
        arg0->f08 = 5;
        arg0->f09 = 0;
        return;
    }
    PS1_FN(StgFn, D_80131EB8[arg0->f09])(arg0);
    if (arg0->sub.f4 != 0) {
        arg0->sub.f4 -= 1;
    }
    if (arg0->f350 != 0) {
        arg0->f350 -= 1;
    }
}

/* When fA7 is negative: sets fAC = 1, f350 = 0, sub.f4 = (the halfword at +0x34A & 0x1F) + 0x1E,
 * and increments f09. */
void func_8010ECF0(StgRec *arg0) {
    if (arg0->fA7 < 0) {
        s32 n = arg0->f09; /* read first and stored last, to match the load/store order */
        arg0->fAC = 1;
        arg0->f350 = 0;
        n++;
        arg0->sub.f4 = (*(u16 *)((u8 *)arg0 + 0x34A) /* PS1-layout */ & 0x1F) + 0x1E;
        arg0->f09 = n;
    }
}

/* When fA7 is negative: takes func_80031BEC(pos, D_800B51C4, f56, 0x400) as an s16 and, when its
 * absolute value is 0x69 or more, sets fAC = 0x10; then increments f09 either way. */
void func_8010ED2C(StgRec *arg0) {
    s16 temp_v0;

    if (arg0->fA7 < 0) {
        temp_v0 = (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x400);
        if (temp_v0 >= 0) {
            if (temp_v0 >= 0x69) {
                goto block_5;
            }
        } else if (-temp_v0 >= 0x69) {
block_5:
            arg0->fAC = 0x10;
        }
        arg0->f09 = (u8)(arg0->f09 + 1);
    }
}

/* Adds func_80031BEC(pos, D_800B51C4, f56, 0x34) to f56 (mod 0x1000). When fA4 is 5 or 0x14,
 * calls func_8001A050(0x1B6, &pos). When the s16 result has an absolute value below 0x34, sets
 * fAC = 3 and increments f09. */
void func_8010EDBC(StgRec *arg0) {
    s32 temp_v0;
    s32 temp_v0_2;
    u8 temp_v1;

    temp_v0 = func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x34);
    arg0->f56 = (s16) (((u16) arg0->f56 + temp_v0) & 0xFFF);
    temp_v1 = arg0->fA4;
    if ((temp_v1 == 5) || (temp_v1 == 0x14)) {
        func_8001A050(0x1B6, &arg0->pos);
    }
    temp_v0_2 = (s16) temp_v0;
    if (temp_v0_2 >= 0) {
        if (temp_v0_2 < 0x34) {
            goto block_7;
        }
    } else if (-temp_v0_2 < 0x34) {
block_7:
        arg0->fAC = 3;
        arg0->f09 = (u8) (arg0->f09 + 1);
    }
}

/* When fA7 is negative and f350 is 0: takes a pool slot with func_80031518 and, if it is non-
 * NULL, sets its flag = 1, kind = 9, byte 3 = 3, copies f180[1] to its pos, sets its fix to pos
 * << 16, calls func_8002FFC4 with f56 & 0xFFF, 0x800, 0x140, 0, and stores f56 in the halfword
 * at +0x64. Then, null or not, sets f350 = 0xF, fAC = 4 and increments f09. */
void func_8010EE8C(StgRec *arg0) {
    u8 *temp_v0;
    StgMove *m;

    if ((arg0->fA7 < 0) && (arg0->f350 == 0)) {
        temp_v0 = func_80031518();
        if (temp_v0 != NULL) {
            m = (StgMove *)temp_v0;
            ((ObjHdr *)temp_v0)->flag = 1;
            ((ObjHdr *)temp_v0)->kind = 9;
            temp_v0[3] = 3; /* PS1-layout: pad3 of the pool header (ObjHdr) */
            m->pos = *(StgPos *)&arg0->f180[1];
            m->fix.x = (s32)((u32)m->pos.x << 0x10);
            m->fix.y = (s32)((u32)m->pos.y << 0x10);
            m->fix.z = (s32)((u32)m->pos.z << 0x10);
            func_8002FFC4((s16 *)&m->pos, (s32 *)&m->fix, arg0->f56 & 0xFFF, 0x800, 0x140, 0);
            *(u16 *)(temp_v0 + 0x64) = (u16)arg0->f56; /* PS1-layout */
        }
        arg0->f350 = 0xF;
        arg0->fAC = 4;
        arg0->f09 = (u8)(arg0->f09 + 1);
    }
}

/* When fA7 is negative: sets fAC = 2 and increments f09. */
void func_8010EF90(StgRec *arg0) {
    if (arg0->fA7 < 0) {
        arg0->fAC = 2;
        arg0->f09 = (u8) (arg0->f09 + 1);
    }
}

/* When fA7 is negative: sets fAC = 1 and f09 = 1; when sub.f4 is also 0, sets f08 = 3 if f03 is
 * nonzero else 6, and f09 = 0. */
void func_8010EFB8(StgRec *arg0) {
    if (arg0->fA7 < 0) {
        arg0->fAC = 1;
        arg0->f09 = 1;
        if (arg0->sub.f4 == 0) {
            if (arg0->f03 != 0) {
                arg0->f08 = 3;
            } else {
                arg0->f08 = 6;
            }
            arg0->f09 = 0;
        }
    }
}

/* Calls func_8010FC90(arg0) (an s8). When the result is negative it sets f08 = 4, f09 = 0, fAC =
 * 9, sub.f4 = 0, clears mask 0x02 of sub.flags and returns. When the result is 0 and
 * func_8010FB10(arg0) (an s8) is negative it sets f08 = 5, f09 = 0 and returns. In every other
 * case it calls D_80131ED0[f09](arg0). */
void func_8010EFFC(StgRec *arg0) {
    s8 temp_v0;

    temp_v0 = func_8010FC90(arg0);
    if (temp_v0 != 0) {
        if (temp_v0 < 0) {
            arg0->f08 = 4;
            arg0->f09 = 0;
            arg0->fAC = 9;
            arg0->sub.f4 = 0;
            arg0->sub.flags = arg0->sub.flags & 0xFFFD;
            return;
        }
    } else if ((s8)func_8010FB10(arg0) < 0) {
        arg0->f08 = 5;
        arg0->f09 = 0;
        return;
    }
    PS1_FN(StgFn, D_80131ED0[arg0->f09])(arg0);
}

/* Sets fAC = 5, sets mask 0x02 of sub.flags, sets sub.f4 = (the halfword at +0x34A & 0x1F) +
 * 0x1E and increments f09. */
void func_8010F0A4(StgRec *arg0) {
    u8 n = arg0->f09;
    u16 flags;
    u16 h;

    arg0->fAC = 5;
    flags = arg0->sub.flags;
    h = *(u16 *)((u8 *)arg0 + 0x34A); /* PS1-layout */
    n = (u8) (n + 1);
    arg0->sub.flags = (u16) (flags | 2);
    arg0->sub.f4 = (s16) ((h & 0x1F) + 0x1E);
    arg0->f09 = n;
}

/* When fA7 is negative: decrements sub.f4 and, when it reaches 0, sets fAC = 0 and increments
 * f09. */
void func_8010F0D8(StgRec *arg0) {
    s16 temp_v0;

    if (arg0->fA7 < 0) {
        temp_v0 = arg0->sub.f4 - 1;
        arg0->sub.f4 = temp_v0;
        if (((u32)temp_v0 << 0x10) == 0) {
            arg0->fAC = 0;
            arg0->f09 = (u8) (arg0->f09 + 1);
        }
    }
}

/* When fA7 is negative: sets f08 = 1, f09 = 0 and clears mask 0x02 of sub.flags. */
void func_8010F11C(StgRec *r) {
    if (r->fA7 < 0) {
        r->f08 = 1;
        r->f09 = 0;
        r->sub.flags &= 0xFFFD;
    }
}

/* Stepped forward drift: the scale follows the sub step count; the mode is chosen from the facing flag when the animation ends. */
void func_8010F148(StgRec *r) {
    s16 sp; /* s16: as s32 22 lines differ */
    s16 n; /* s16: as s32 10 lines differ, 256 vs 248 B */

    if (!((s32)((u32)func_8010FB10(r) << 0x18) < 0)) {
        n = r->sub.f4 + 1;
        sp = -(n < 0x1B) & 3;
        r->sub.f4 = n;
        if (n < 0x15) {
            sp = 6;
        }
        if (n < 0xF) {
            sp = 9;
        }
        if (n < 9) {
            sp = 7;
        }
        if (n < 4) {
            sp = 0;
        }
        r->pos.x = r->pos.x + ((rsin(*(s32 *)&r->f354 + 0x800) * sp) >> 0xC);
        r->pos.z = r->pos.z + ((rcos(*(s32 *)&r->f354 + 0x800) * sp) >> 0xC);
        if (r->fA7 < 0) {
            if (r->f03 == 0) {
                r->f08 = 2;
            } else {
                r->f08 = 6;
            }
            r->f09 = 0;
        }
    } else {
        r->f08 = 5;
        r->f09 = 0;
    }
}

/* Runs the state handler of a stage record: calls the function that the table D_80131EDC holds at the record's byte f09 (offset 0x09), with the record as its argument. */
void func_8010F248(StgRec *obj) {
    PS1_FN(StgFn, D_80131EDC[obj->f09])(obj);
}

/* Sets fAC = 0xD when mask 0x08 of sub.flags is set, else 0xA; sets f74 = 1, sub.f4 = 0, sub.f6
 * = 0 and increments f09. */
void func_8010F284(StgRec *arg0) {
    StgSub *sub = &arg0->sub;

    if (sub->flags & 8) {
        arg0->fAC = 0xD;
    } else {
        arg0->fAC = 0xA;
    }
    arg0->f74 = 1;
    sub->f4 = 0;
    sub->f6 = 0;
    arg0->f09++;
}

/* Stepped drift and rise: forward scale and height step follow the two sub counters; the mode comes from the flags. */
void func_8010F2CC(StgRec *r) {
    s16 sc; /* s16: as s32 26 lines differ */
    s32 dy;
    s16 a; /* s16: as s32 17 lines differ */
    s32 b;
    s32 lo;
    u16 n; /* u16: as u32 5 lines differ */

    a = r->sub.f4;
    dy = 0;
    sc = -(a < 9) & 0x18;
    if (a < 5) {
        sc = 0x38;
    }
    b = r->sub.f6; /* read once: rereading f6 at each use is 27 lines off, 280 vs 276 B */
    if (b < 9) {
        dy = 0x15;
    }
    if (b < 5) {
        dy = -0x15;
    }
    r->sub.f4 = a + 1;
    n = r->sub.f6 + 1;
    r->sub.f6 = n;
    r->pos.x = r->pos.x + ((rsin(*(s32 *)&r->f354 + 0x800) * sc) >> 0xC);
    lo = rcos(*(s32 *)&r->f354 + 0x800) * sc;
    r->pos.y = r->pos.y + dy;
    r->pos.z = r->pos.z + (lo >> 0xC);
    if (r->fA7 < 0) {
        if (!(r->sub.flags & 8)) {
            r->fAC = 0xB;
        } else {
            r->fAC = 0xE;
        }
        r->f74 = 0;
        r->f09++;
    }
}

/* Forward drift that spawns an effect or sets the mode when the animation ends. */
void func_8010F3E0(StgRec *r) {
    StgSub *sub;
    StgFx *fx;

    r->pos.x = (u16)r->pos.x + ((rsin(*(s32 *)&r->f354 + 0x800) * 5) >> 0xC);
    r->pos.z = (u16)r->pos.z + ((rcos(*(s32 *)&r->f354 + 0x800) * 5) >> 0xC);
    sub = &r->sub;
    if (r->fA7 < 0) {
        if (r->f6E == 0) {
            fx = (StgFx *)func_80031618();
            if (fx != 0) {
                fx->kind = 5;
                fx->f2 = 0x80;
                fx->f3 = 0x41;
                fx->f38 = r->pos;
            }
            /* The two arms are identical on purpose: they reproduce the original's two return paths; one shared return changes the code. */
            if (sub) {
                r->f08 = 7;
                r->f09 = 0;
                return;
            } else {
                r->f08 = 7;
                r->f09 = 0;
                return;
            }
        }
        if (!(r->sub.flags & 8)) {
            r->fAC = 0xC;
        } else {
            r->fAC = 0xF;
        }
        sub->f4 = 0;
        r->f09++;
    }
}

/* Stg_push_step: per-frame step of a stage record (obj) that is pushed along its heading f354, a mode handler reached through the overlay's handler table.
 * The frame counter sub.f4 (step) gives the push distance: 0 below 5, 0x15 below 0xB, 0xA below 0xE, 0 from then on. The counter is incremented, and obj's position x and z
 * move by the push times the sine and cosine (4096 = 1.0) of the heading. When the animation ends (fA7 negative) the mode f08 becomes 2 if f03 is 0, else 6,
 * and f09 is cleared. What the mode values stand for is not known. */
void Stg_push_step(StgRec *obj) {
    s16 step;
    s16 push;

    step = obj->sub.f4;
    push = -(step < 0xE) & 0xA;
    if (step < 0xB) {
        push = 0x15;
    }
    if (step < 5) {
        push = 0;
    }
    obj->sub.f4 = step + 1;
    obj->pos.x = (u16)obj->pos.x + ((rsin(*(s32 *)&obj->f354) * push) >> 0xC);
    obj->pos.z = (u16)obj->pos.z + ((rcos(*(s32 *)&obj->f354) * push) >> 0xC);
    if (obj->fA7 < 0) {
        /* codegen: the mode is stored in each arm (step shared temporary takes another register) */
        if (obj->f03 == 0) {
            obj->f08 = 2;
        } else {
            obj->f08 = 6;
        }
        obj->f09 = 0;
    }
}

/* When f03 is nonzero: calls func_8001A050(0xA3, &pos) once for each of the words at +0x368 and
 * +0x378 that has any of mask 0x38000000 set. When f03 is 0: func_8010FC90 (an s8) negative sets
 * f08 = 4, f09 = 0, fAC = 9, sub.f4 = 0, clears mask 0x02 of sub.flags and returns;
 * func_8010FC90 equal to 0 with func_8010FB10 (an s8) negative sets f08 = 5, f09 = 0 and
 * returns. Every other path ends by calling D_80131EEC[f09](arg0). */
void func_8010F5C8(StgRec *arg0) {
    s8 temp_v0;

    if (arg0->f03 != 0) {
        if (*(u32 *)((u8 *)arg0 + 0x368) /* PS1-layout */ & 0x38000000) {
            func_8001A050(0xA3, &arg0->pos);
        }
        if (*(u32 *)((u8 *)arg0 + 0x378) /* PS1-layout */ & 0x38000000) {
            func_8001A050(0xA3, &arg0->pos);
        }
    } else {
        temp_v0 = func_8010FC90(arg0);
        if (temp_v0 != 0) {
            if (temp_v0 < 0) {
                arg0->f08 = 4;
                arg0->f09 = 0;
                arg0->fAC = 9;
                arg0->sub.f4 = 0;
                arg0->sub.flags = arg0->sub.flags & 0xFFFD;
                return;
            }
        } else if ((s8)func_8010FB10(arg0) < 0) {
            arg0->f08 = 5;
            arg0->f09 = 0;
            return;
        }
    }
    PS1_FN(StgFn, D_80131EEC[arg0->f09])(arg0);
}

/* When f03 is nonzero: f56 = (f56 + (s16) func_80031BEC(pos, the point at +0x398, f56, 0x100)) &
 * 0xFFF. Then sets fAC = 6, sets mask 0x02 of sub.flags and increments f09. */
void func_8010F6CC(StgRec *arg0) {
    if (arg0->f03 != 0) {
        arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)((u8 *)arg0 + 0x398) /* PS1-layout */, arg0->f56, 0x100)) & 0xFFF;
    }
    arg0->fAC = 6;
    arg0->sub.flags |= 2;
    arg0->f09++;
}

/* When f03 is nonzero, turns f56 toward the point at +0x398 as func_8010F6CC does. When fA7 is
 * negative and f03 is nonzero, it sets sub.f4 to the larger of two quotients (each 0 when its
 * divisor is 0), the distance from pos.x to the halfword at +0x398 over 6 times the magnitude of
 * rsin(f56 + 0x800) shifted right by 12, and the same for pos.z, the halfword at +0x39C and
 * rcos. When fA7 is negative and f03 is 0, it sets sub.f4 = (the halfword at +0x34A & 0x1F) +
 * 0x1E. In both cases it then sets fAC = 8 and increments f09. */
void func_8010F744(StgRec *arg0) {
    SeekTail *sub;
    s16 vx;
    s16 vz;
    s32 dx;
    s32 dz;
    s16 d;
    s16 a;
    s16 b;

    sub = (SeekTail *)((u8 *)arg0 + 0x348); /* PS1-layout */
    if (arg0->f03 != 0) {
        arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)((u8 *)arg0 + 0x398) /* PS1-layout */, arg0->f56, 0x100)) & 0xFFF;
    }
    if (arg0->fA7 < 0) {
        vz = 0;
        if (arg0->f03 != 0) {
            vx = 0;
            /* The rsin call is repeated in the condition and in each arm: the repeats reproduce the original call sequence (one shared result changes the code). */
            if ((rsin(arg0->f56 + 0x800) * 6) < 0) {
                d = -((rsin(arg0->f56 + 0x800) * 6) >> 0xC);
            } else {
                d = (u32)(rsin(arg0->f56 + 0x800) * 3) >> 0xB;
            }
            if (d != 0) {
                a = arg0->pos.x;
                b = sub->x;
                dx = a - b;
                if (dx < 0) {
                    dx = b - a;
                }
                vx = dx / d;
            }
            /* The rcos call is repeated in the condition and in each arm: the repeats reproduce the original call sequence (one shared result changes the code). */
            if ((rcos(arg0->f56 + 0x800) * 6) < 0) {
                d = -((rcos(arg0->f56 + 0x800) * 6) >> 0xC);
            } else {
                d = (u32)(rcos(arg0->f56 + 0x800) * 3) >> 0xB;
            }
            if (d != 0) {
                a = arg0->pos.z;
                b = sub->z;
                dz = a - b;
                if (dz < 0) {
                    dz = b - a;
                }
                vz = dz / d;
            }
            if (vx < vz) {
                sub->counters.f4 = vz;
            } else {
                sub->counters.f4 = vx;
            }
        } else {
            arg0->sub.f4 = (*(u16 *)((u8 *)arg0 + 0x34A) & 0x1F) + 0x1E; /* PS1-layout */
        }
        arg0->fAC = 8;
        arg0->f09 = arg0->f09 + 1;
    }
}

/* When f03 == 0 or sub.f4 != 0: pos.x and pos.z advance by (rsin and rcos of f56 + 0x800) * 6 >>
 * 12, and a nonzero sub.f4 is decremented. Then func_8001A050(0x1B6, &pos) when the byte fA4 is 5
 * or 0x14; and when fA7 < 0 and sub.f4 is 0: fAC = 7, f09 += 1.
 * FUNCTIONAL: this C was MATCHING with an if/else whose two arms are the same statements (D12, refused);
 * kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 7b91e5edd is the
 * equivalence proof; functest st13_func_801102D4 runs this copy too. */
#ifdef NON_MATCHING
void func_8010F9A8(StgRec *r) {
    StgSub *sub;
    s16 t;
    u8 k;

    /* The two arms are identical on purpose: the branch keeps the later sub->f4 reload from being folded into r->sub.f4. */
    /* device: identical if/else arms (D12), refused 2026-11-05 */
    if (r->pos.z) {
        sub = &r->sub;
    } else {
        sub = &r->sub;
    }
    if (r->f03 == 0 || (s16)r->sub.f4 != 0) {
        r->pos.x = (u16)r->pos.x + ((rsin(r->f56 + 0x800) * 6) >> 0xC);
        r->pos.z = (u16)r->pos.z + ((rcos(r->f56 + 0x800) * 6) >> 0xC);
        t = sub->f4;
        if (t != 0) {
            sub->f4 = t - 1;
        }
    }
    k = r->fA4;
    if (k == 5 || k == 0x14) {
        func_8001A050(0x1B6, &r->pos);
    }
    if (r->fA7 < 0 && sub->f4 == 0) {
        r->fAC = 7;
        r->f09++;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8010C530", func_8010F9A8);
#endif

/* When fA7 is negative: sets f08 = 2, f09 = 0 and clears mask 0x02 of sub.flags. */
void func_8010FAB0(StgRec *r) {
    if (r->fA7 < 0) {
        r->f08 = 2;
        r->f09 = 0;
        r->sub.flags &= 0xFFFD;
    }
}

/* Calls func_80047148(rec, rec + 0x180), then func_80031824(rec). */
void func_8010FADC(StgRec *arg0) {
    u8 *rec = (u8 *)arg0; /* PS1-layout: the byte view of the record for the untyped callees and the +0x180 address */

    func_80047148(rec, rec + 0x180); /* PS1-layout */
    func_80031824(rec);
}

extern u32 D_80098844;
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with a comment that justifies the code by the compiler's output (D10) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
s32 func_8010FB10(StgRec *rec) {
    u8 *ext;
    u32 flags;
    u32 step;
    s32 hit;
    s32 lim; /* int, not u8: the compare below is signed (slt) */
    /* kept s8: widening replaces the return-path byte sign extension and shrinks the function by 4 bytes */
    s8 ret;

    ret = 0;
    ext = (u8 *)rec + 0x348 /* PS1-layout */; /* kept in a register from the start, the tail reads +0x354 through it */
    flags = *(u32 *)((u8 *)rec + 0x368) /* PS1-layout */;
    step = flags & 0x00FFFFFF; /* the low 24 bits of the word: a step count, not an OT link */
    lim = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[9]; /* PS1-layout: limit byte at descriptor +9 */
    if (step != 0 && (flags & 0x38000000)) {
        u32 left;
        /* store order kept for the match: the halfword copy fB2 = f6E has to be loaded separately from the one the subtraction reads */
        rec->f354.w = (u16)rec->f354.w + step;
        rec->fB2 = (u16)rec->f6E;
        left = (u16)rec->f6E - step;
        rec->f6E = left;
        if ((s16)left < 0) {
            rec->f6E = 0;
        }
        hit = func_80031F84(&rec->pos, (u8 *)rec + 0x370 /* PS1-layout */, rec->f56, 0);
        *(u32 *)&rec->f354 = hit;
        rec->f15E = 0x7FFF;
        /* assignment inside the short-circuit condition kept: a plain ret = 1 before the if changes the scheduling */
        if (lim < (s32)(u16)rec->f354.w || (ret = 1, rec->f6E == 0)) {
            ret = -1;
            rec->f354.w = 0;
            func_8001A050(0xA2, &rec->pos);
            if (*(u32 *)&rec->f354 & 0xFFFF0000) {
                rec->sub.flags |= 0x10;
            } else {
                rec->sub.flags |= 8;
            }
        } else {
            func_8001A050(0xA0, &rec->pos);
        }
        hit = *(u32 *)(ext + 0xC) /* PS1-layout */;
        if (hit & 0xFFFF0000) {
            *(u32 *)(ext + 0xC) = hit + 0x800; /* PS1-layout */
        }
        /* word-wide high-half clear kept: a halfword store sh replaces the lhu/nop/sw and shrinks the function by 8 bytes */
        *(u32 *)(ext + 0xC) = *(u16 *)(ext + 0xC); /* PS1-layout */
    }
    return ret;
}
#else
INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8010C530", func_8010FB10);
#endif

/* Returns an s8, 0 by default. Takes the word at +0x378, its low 24 bits as step and the byte at
 * index 0xA of the D_80098844[f02] record as the limit. When step is nonzero and the word has
 * any of mask 0x38000000: adds step to f35E, stores func_80031F84(pos, +0x380, f56, 0) in the
 * word at f354 (adding 0x800 when its upper halfword is nonzero) and then keeps only its low
 * halfword. If the limit is below f35E or the word at +0x378 has mask 0x20000000, sets the
 * result to -1 and f35E = 0; otherwise sets 1 and moves pos.x and pos.z by 0x19 times the sine
 * and cosine of (the angle + 0x800), shifted right by 12. In that step case it then calls
 * func_8001A050(0xA3, &pos). */
s8 func_8010FC90(StgRec *arg0) {
    u32 flags;
    u32 step;
    s32 hit;
    s32 ang;
    s32 lim;
    s8 ret; /* matching: ret stays a signed byte (widening it replaces the return-path sll/sra with a move and shrinks the function from 336 to 332 bytes, even with an explicit return cast) */

    ret = 0;
    flags = *(u32 *)((u8 *)arg0 + 0x378) /* PS1-layout */;
    step = flags & 0x00FFFFFF; /* the low 24 bits of the word: a step count, not an OT link */
    lim = PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[0xA];
    if (step != 0 && (flags & 0x38000000)) {
        arg0->f35E = arg0->f35E + step;
        hit = func_80031F84(&arg0->pos, (u8 *)arg0 + 0x380 /* PS1-layout */, arg0->f56, 0);
        *(u32 *)&arg0->f354 = hit; /* matching: word stores over the two halfwords at f354, including the later angle-only word store (named halfword stores change eleven listing lines and grow the function from 336 to 356 bytes; replacing just the final clear/store changes five lines and grows it by 4 bytes) */
        if (hit & 0xFFFF0000) {
            *(u32 *)&arg0->f354 = hit + 0x800;
        }
        ang = (u16)arg0->f354.x;
        *(u32 *)&arg0->f354 = ang;
        if (lim < arg0->f35E || (*(u32 *)((u8 *)arg0 + 0x378) /* PS1-layout */ & 0x20000000)) {
            ret = -1;
            arg0->f35E = 0;
        } else {
            ret = 1;
            arg0->pos.x = arg0->pos.x + ((rsin(ang + 0x800) * 0x19) >> 12);
            arg0->pos.z = arg0->pos.z + ((rcos(*(u32 *)&arg0->f354 + 0x800) * 0x19) >> 12);
        }
        func_8001A050(0xA3, &arg0->pos);
    }
    return ret;
}

/* Switches on f08. Case 0 sets mask 0x02 of f00, takes f03 and f02 from D_80131EFD / D_80131EFC
 * at f0C * 3, calls func_8002F9C4(rec, rec + 3), sets f02 = 0x49, zeroes rot.x, ang.x, ang.y,
 * f70 and the words at +0x64 and +0x74, sets f158 and the word at +0x15C, makes fix and fix2
 * from pos << 16, calls func_800322A8(rec, 0, 0), then sets f08 = 2 with f0D = 0x40 when f0C is
 * 4, else increments f08. Case 1 refreshes fix and fix2 from pos, then calls func_80032488 and
 * func_8002C8CC(rec, D_80131EFE[f0C * 3], 0x200, 0). Case 2 decrements f0D, calls
 * func_8002FEA4(rec, 0x20, 0, 0), sets f08 = 1 when f0D reaches 0, then makes the same
 * func_80032488 and func_8002C8CC calls. */
#ifdef NON_MATCHING
void func_8010FDE0(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    StgMove *m = (StgMove *)arg0;

    switch (arg0->f08) {
    case 0:
        arg0->f00 |= 2;
        arg0->f03 = D_80131EFD[arg0->f0C * 3];
        arg0->f02 = D_80131EFC[arg0->f0C * 3];
        func_8002F9C4((u8 *)arg0, (u8 *)arg0 + 3 /* PS1-layout */);
        arg0->f02 = 0x49;
        m->rot.x = 0;
        *(s32 *)((u8 *)arg0 + 0x64) = 0; /* PS1-layout: a word over f64 and f66 */
        m->ang.x = 0;
        m->ang.y = 0;
        *(s32 *)((u8 *)arg0 + 0x64) = 0; /* PS1-layout: stored a second time, as the original does */
        arg0->f70 = 0;
        *(s32 *)((u8 *)arg0 + 0x74) = 0; /* PS1-layout */
        arg0->f158 = 0x02000200;
        /* device: cast word store at +0x15C, refused 2026-11-04 */
        *(u32 *)((u8 *)arg0 + 0x15C) = 0x42100200; /* PS1-layout: a word over f15C and f15E */
        m->fix.x = m->fix2.x = (s32)((u32)m->pos.x << 16);
        m->fix.z = m->fix2.z = (s32)((u32)m->pos.z << 16);
        m->fix.y = m->fix2.y = (s32)((u32)m->pos.y << 16);
        func_800322A8((u8 *)arg0, 0, 0);
        if (arg0->f0C == 4) {
            arg0->f0D = 0x40;
            arg0->f08 = 2;
            return;
        }
        arg0->f08 = (u8)(arg0->f08 + 1);
        return;
    case 1:
        m->fix.x = m->fix2.x = (s32)((u32)m->pos.x << 16);
        /* z before y: the order the original loads and stores them in */
        m->fix.z = m->fix2.z = (s32)((u32)m->pos.z << 16);
        m->fix.y = m->fix2.y = (s32)((u32)m->pos.y << 16);
        func_80032488(arg0);
        func_8002C8CC((u8 *)arg0, D_80131EFE[arg0->f0C * 3], 0x200, 0);
        return;
    case 2:
        arg0->f0D = (s8)(arg0->f0D - 1);
        func_8002FEA4((u8 *)arg0, 0x20, 0, 0);
        if (arg0->f0D == 0) {
            arg0->f08 = 1;
        }
        /* the tail of case 1 written out again (the original jumps into it); cc1 merges the two */
        func_80032488(arg0);
        func_8002C8CC((u8 *)arg0, D_80131EFE[arg0->f0C * 3], 0x200, 0);
        return;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8010C530", func_8010FDE0);
#endif

/* Copies pos, fix and rot to pos2, fix2 and rot2, sets f15E = 0x4210 and f3B2 = rand(), calls
 * D_80131F14[f08] with the record as a byte pointer, then clears the word at +0x350. */
void func_8010FFD8(ObjHdr *arg0) {
    StgRec *r = (StgRec *)arg0;

    ((StgMove *)r)->pos2 = ((StgMove *)r)->pos;
    ((StgMove *)r)->fix2 = ((StgMove *)r)->fix;
    ((StgMove *)r)->rot2 = ((StgMove *)r)->rot;
    r->f15E = 0x4210;
    r->f3B2 = rand();
    PS1_FN(StgFnU8, D_80131F14[r->f08])((u8 *)r);
    *(u32 *)((u8 *)r + 0x350) = 0; /* PS1-layout: a word over f350 and f352 */
}

extern u8 D_80131F74[];

typedef struct StgTmr {
    s16 f0; /* the state timer (record +0x1D8) */
    s16 f2; /* countdown of the current step */
    s8 f4;  /* frames until the next effect */
    u8 f5;
    u8 f6;  /* effect counter, wraps at 0x10 */
    u8 f7;
} StgTmr;
PS1_LAYOUT(StgTmr, 8);

/* The same function as st1d's func_8010B988 (identical asm under masking of the relocations): the set-up of an actor record: clears the
 * counters at +0x54 / +0x58 and the motion words +0x350 / +0x354, sets flag 2, registers the record (func_8002F9C4) and starts the animation. */
#ifdef NON_MATCHING
void func_80110090(u8 *p) {
    StgRec *actor = (StgRec *)p; /* the table D_80131F14 calls it with a byte pointer */
    StgTmr *tmr;
    u8 *group;
    s32 hit_points;

    actor->f54 = 0;
    actor->f58 = 0;
    actor->f00 |= 2;
    actor->f0F = actor->f03 & 0xF;
    group = (u8 *)actor + 0x348; /* PS1-layout: the group at +0x348 */
    tmr = (StgTmr *)((u8 *)actor + 0x1D8); /* PS1-layout: the state timer record at +0x1D8, taken up front like the group, as the sibling steps do (func_8010BAEC, func_8010C070) */
    func_8002F9C4((u8 *)actor, (u8 *)actor + 0xF); /* PS1-layout: the address of f0F as a byte pointer */
    actor->f158 = 0x02000200;
    /* device: cast word store at +0x15C, refused 2026-11-04 */
    *(u32 *)((u8 *)actor + 0x15C) = 0x200; /* PS1-layout: a word over f15C and f15E, f15E is set below */
    *(u32 *)((u8 *)actor + 0x350) = 0; /* PS1-layout */
    *(u32 *)((u8 *)actor + 0x354) = 0; /* PS1-layout */
    if (!(actor->f03 & 0xF0)) {
        *(s8 *)((u8 *)actor + 0x3B4) = 0x28; /* PS1-layout */
    } else {
        *(s8 *)((u8 *)actor + 0x3B4) = 8; /* PS1-layout */
    }
    *(s16 *)(group + 0x66) = 0; /* PS1-layout */
    tmr->f0 = 0;
    *((u8 *)actor + 0x73) = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xA]; /* PS1-layout */
    func_80036478(group + 0x18, 7, -0x60); /* PS1-layout */
    hit_points = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8] << 5;
    actor->fAC = 0;
    actor->f08 = 1;
    actor->f15E = 0x4210;
    actor->f78 = PS1_A(D_80131F74);
    actor->f09 = 0;
    actor->f74 = 0;
    actor->f44 = 0x140;
    actor->fAD = 0;
    actor->f6E = hit_points;
    actor->fB0 = hit_points;
    actor->fB2 = hit_points;
    func_800322A8((u8 *)actor, (u8)actor->fAC, 0); /* the (u8) cast makes the reload an lbu, as the original (formlint: without it 1 differing line) */
    *(u32 *)(group + 0x60) = func_8004B414((u8 *)actor); /* PS1-layout */
    *(s16 *)(group + 0x64) = (actor->f56 + 0x800) & 0xFFF; /* PS1-layout */
}
#else
INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8010C530", func_80110090);
#endif

/* Per frame: sets or clears mask 0x10 of the byte at +0x3B4 from func_8003648C(rec + 0x360, rec)
 * being nonzero, and decrements the halfword at +0x3AE when it is nonzero. When the low 24 bits
 * of the word at +0x350 (dmg) are nonzero: saves f6E in fB2 and subtracts dmg from f6E. If f6E
 * is then 0 or below, it clears mask 0x08 of the byte at +0x3B4, sets fAC = 9, f09 = 5, fAD = 9,
 * calls func_800322A8(rec, fAC, 0) and clears f1D8 and the byte at +0x1DD. Otherwise it adds dmg
 * to the halfword at +0x3AE; when mask 0x04 of the byte at +0x3B4 is clear and the sum is at
 * least 0x10 times byte 9 of the D_80098844[f02] record, it sets that mask, clears the halfword,
 * sets fAC = 9, f09 = 4, state = 0, fAD = 9, calls func_800322A8 and func_8001A050(0xA2, &pos);
 * else it calls func_8001A050(0xA0, &pos) and, when f09 is not 2 or 4, sets f09 = 3 (and fAC =
 * fAD = 1 with func_800322A8 when fAC is 0). That branch ends with f15E = 0x7FFF. Then calls
 * D_80131F20[f09], func_80032488, func_8004B414 and func_80048E6C (pos.y = result, f20 = it <<
 * 16), func_8002C8CC when mask 0x02 of f00 is set, and func_800341BC when mask 0x08 of the byte
 * at +0x3B4 is set. */
void func_801101F4(u8 *h) {
    StgRec *arg0 = (StgRec *)h;
    u8 *s1;
    u8 *s2;
    s32 dmg;
    u16 tm;
    u8 fl;
    u8 st;
    s16 ht;

    s1 = (u8 *)arg0 + 0x348; /* PS1-layout */
    s2 = (u8 *)arg0 + 0x1D8; /* PS1-layout */
    if (func_8003648C((u8 *)arg0 + 0x360, (u8 *)arg0) == 0) { /* PS1-layout */
        *((u8 *)arg0 + 0x3B4) = *((u8 *)arg0 + 0x3B4) & 0xEF; /* PS1-layout */
    } else {
        *((u8 *)arg0 + 0x3B4) = *((u8 *)arg0 + 0x3B4) | 0x10; /* PS1-layout */
    }
    if (*(u16 *)(s1 + 0x66) != 0) { /* PS1-layout */
        *(u16 *)(s1 + 0x66) = *(u16 *)(s1 + 0x66) - 1; /* PS1-layout */
    }
    dmg = *(u32 *)(s1 + 8) & 16777215; /* PS1-layout: the damage word's low 24 bits */
    if (dmg != 0) {
        /* Matching form: f6E is read twice (the old value to fB2, then the subtraction); one temporary compiles to a single load. */
        arg0->fB2 = (u16)arg0->f6E;
        arg0->f6E = (u16)arg0->f6E - dmg;
        if (arg0->f6E <= 0) {
            *(s1 + 0x6C) = *(s1 + 0x6C) & 0xF7; /* PS1-layout */
            arg0->fAC = 9;
            arg0->f09 = 5;
            arg0->fAD = 9;
            func_800322A8((u8 *)arg0, (u8)arg0->fAC, 0);
            *(u16 *)s2 = 0; /* PS1-layout */
            *(s2 + 5) = 0; /* PS1-layout */
        } else {
            fl = *(s1 + 0x6C); /* PS1-layout */
            tm = *(u16 *)(s1 + 0x66) + dmg; /* PS1-layout */
            *(u16 *)(s1 + 0x66) = tm; /* PS1-layout */
            if (!(fl & 4) && tm >= PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[9] * 0x10) { /* PS1-layout: byte +9 of the translated per-kind record */
                *(s1 + 0x6C) = fl | 4; /* PS1-layout */
                *(u16 *)(s1 + 0x66) = 0; /* PS1-layout */
                arg0->fAC = 9;
                arg0->f09 = 4;
                arg0->state = 0;
                arg0->fAD = 9;
                func_800322A8((u8 *)arg0, (u8)arg0->fAC, 0);
                func_8001A050(0xA2, &arg0->pos);
            } else {
                func_8001A050(0xA0, &arg0->pos);
                st = arg0->f09;
                if (st != 2 && st != 4) {
                    arg0->f09 = 3;
                    if ((u8)arg0->fAC == 0) {
                        arg0->fAC = 1;
                        arg0->fAD = 1;
                        func_800322A8((u8 *)arg0, (u8)arg0->fAC, 0);
                    }
                }
            }
            arg0->f15E = 0x7FFF;
        }
    }
    if (*(s1 + 0x6C) & 8) { /* PS1-layout */
        st = arg0->f09;
        if (st != 2 && ((*(u32 *)(s1 + 0x60) & 0xF00) || st == 1)) { /* PS1-layout */
            arg0->f09 = 1;
        }
    }
    PS1_FN(StgFn, D_80131F20[arg0->f09])(arg0);
    func_80032488(arg0);
    if (arg0->fA6 & 0x40) {
        func_8001A050(0x1BD, &arg0->pos);
    }
    *(s32 *)(s1 + 0x60) = func_8004B414((u8 *)arg0); /* PS1-layout */
    ht = func_80048E6C((u8 *)arg0);
    arg0->pos.y = ht;
    arg0->f20 = (s32)((u32)(s32)ht << 0x10);
    if ((*(s1 + 0x6C) & 8) && arg0->f09 != 1 && (*(u32 *)(s1 + 0x60) & 0xF00)) { /* PS1-layout */
        *(s16 *)(s1 + 0x64) = (arg0->f56 + 0x800) & 0xFFF; /* PS1-layout */
        if (arg0->f56 - arg0->f5E > 0) {
            arg0->f0C = 0;
        } else {
            arg0->f0C = 1;
        }
    }
    if (arg0->f00 & 2) {
        func_8002C8CC((u8 *)arg0, 0xA0, 0x200, 0);
    }
    if (*(s1 + 0x6C) & 8) { /* PS1-layout */
        *(u16 *)s1 = *(u16 *)&arg0->f180[0].vx; /* PS1-layout */
        *(s16 *)(s1 + 2) = *(u16 *)&arg0->f180[0].vy - 0x2E; /* PS1-layout */
        *(u16 *)(s1 + 4) = *(u16 *)&arg0->f180[0].vz; /* PS1-layout */
        func_800341BC(s1, 0xE0, 0, 0x8000, arg0->f01, s1 + 8 /* PS1-layout */, *((s8 *)arg0 + 0x73) | 0x04080000, 0, 0); /* PS1-layout */
    }
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of func_80031824, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_8011057C(u8 *rec) {
    func_80031824(rec);
}

/* When mask 0x20 of the byte at +0x3B4 is set: counts f1D8 down, and when it is already 0 picks
 * state 1, 2 or 3 from f3B2 & 0xF below 4, 7 and 10, else state = 0, fAC = 0 with
 * func_800322A8(rec, 0, 0), and reloads f1D8 = 0x78; while state is nonzero it sets fAC = 1 once
 * (func_800322A8), turns f56 by +0x20 (state 1) or -0x20 (state 2) mod 0x1000 and calls
 * func_8002FEA4(rec, f44, 0, 0). Whether or not that ran, when mask 0x10 of the byte at +0x3B4
 * is set it sets mask 0x20 there, f09 = 2, f0B = 0 and f1D8 = 0. */
void func_8011059C(StgRec *arg0) {
    u8 *s2 = (u8 *)arg0 + 0x348; /* PS1-layout */
    s16 t;
    u32 k;
    u8 st;
    u8 flags;
    s16 *tmr = &arg0->f1D8; /* the stores of 0x78 and 0 go through this pointer, the other accesses name the field: matching form */

    if (*((u8 *)arg0 + 0x3B4) /* PS1-layout */ & 0x20) {
        t = arg0->f1D8;
        if (t == 0) {
            k = arg0->f3B2 & 0xF;
            if (k < 4U) {
                arg0->state = 1;
            } else if (k < 7U) {
                arg0->state = 2;
            } else if (k < 0xAU) {
                arg0->state = 3;
            } else {
                arg0->state = 0;
                arg0->fAC = 0;
                func_800322A8((u8 *)arg0, 0, 0);
            }
            *tmr = 0x78;
        } else {
            arg0->f1D8 = t - 1;
        }
        if (arg0->state != 0) {
            if ((u8)arg0->fAC != 1) {
                arg0->fAC = 1;
                func_800322A8((u8 *)arg0, 1, 0);
                arg0->fAD = arg0->fAC;
            }
            st = arg0->state;
            if (st == 1) {
                arg0->f56 = (arg0->f56 + 0x20) & 0xFFF;
            } else if (st == 2) {
                arg0->f56 = (arg0->f56 - 0x20) & 0xFFF;
            }
            func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
        }
    }
    flags = s2[0x6C]; /* PS1-layout: record +0x3B4: the unnamed bytes at 0x3B4 (pad3B4) */
    if (flags & 0x10) {
        s2[0x6C] = flags | 0x20; /* PS1-layout: record +0x3B4: the unnamed bytes at 0x3B4 (pad3B4) */
        arg0->f09 = 2;
        arg0->f0B = 0;
        *tmr = 0;
    }
}

/* When f56 equals the halfword at +0x3AC: sets f09 = 0 and f1D8 = 0 and returns. Otherwise turns
 * f56 by +0x20 (f0C is 0) or -0x20 (f0C nonzero), mod 0x1000. */
void func_8011072C(StgRec *arg0) {
    s16 temp_v1; /* NEEDED: `temp_v1` stays s16: as s32 it changes 6 differing lines, size 76 -> 68 B */

    temp_v1 = arg0->f56;
    if (temp_v1 == *(s16 *)((u8 *)arg0 + 0x3AC) /* PS1-layout */) {
        arg0->f09 = 0;
        arg0->f1D8 = 0;
        return;
    }
    /* the store is written in each arm: a shared one puts the sum in v0 and drops the a1 copy */
    if (arg0->f0C == 0) {
        arg0->f56 = (temp_v1 + 0x20) & 0xFFF;
    } else {
        arg0->f56 = (temp_v1 - 0x20) & 0xFFF;
    }
}

extern u32 D_80131F38[];
void func_801110B4(StgRec *arg0, s32 arg1);

/* The timer words at record +0x1D8 (f1D8, f1DA, f1DC, f1DE) as one view: the original reaches f1DA..f1DE through a pointer kept in s1 (f1D8 itself is
 * stored both ways), so the three states below go through this view and the first and the last through the record. */
typedef struct {
    s16 f0;
    s16 f2;
    s8 f4;
    u8 pad5;
    u8 f6;
    u8 pad7;
} Stg1D8;
PS1_LAYOUT(Stg1D8, 8);

/* Per frame. When mask 0x10 of the byte at +0x3B4 is set or f0B is nonzero, it adds
 * func_80031BEC(pos, D_800B51B0 pos, f56 & 0xFFF, 0x20) to f56 (masked 0xFFF) when f0B < 2,
 * calls func_8002FEA4 when f0B is 0, and while f1D8 is 0 calls D_80131F38[f03 & 0xF] and steps
 * the f0B 1, 2 and 3 sequences (f0E, fA7 == -1, the counters at +0x1DA..+0x1DE, func_801110B4,
 * func_8001A050); a nonzero f1D8 is decremented instead. When neither holds it clears f09, state
 * and f1D8. */
void func_80110778(StgRec *arg0) {
    Stg1D8 *t = (Stg1D8 *)((u8 *)arg0 + 0x1D8); /* PS1-layout */

    if ((*((u8 *)arg0 + 0x3B4) /* PS1-layout */ & 0x10) || (arg0->f0B != 0)) {
        if (arg0->f0B < 2U) {
            arg0->f56 = (s16)(((u16)arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&((PL_WORK *)D_800B51B0)->pos, arg0->f56 & 0xFFF, 0x20)) & 0xFFF);
        }
        if (arg0->f0B == 0) {
            func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
        }
        if (arg0->f1D8 == 0) {
            PS1_FN(StgFn, D_80131F38[arg0->f03 & 0xF])(arg0);
            if (arg0->f0B == 1) {
                if (arg0->fA6 & 1) {
                    arg0->f0E = 1;
                }
                if ((s8)arg0->f0E == 1) {
                    if (arg0->fA6 != 4) {
                        if (t->f4 == 0) {
                            func_801110B4(arg0, 0);
                            t->f4 = 4 - (arg0->f03 & 0xF);
                        } else {
                            t->f4 = t->f4 - 1;
                        }
                    } else {
                        arg0->f0E = 2;
                    }
                } else if (arg0->fA7 == -1) {
                    arg0->fAC = 1;
                    arg0->fAD = 1;
                    func_800322A8((u8 *)arg0, (u8)arg0->fAC, 0);
                    arg0->f1D8 = 0x2D;
                    arg0->f0B = 0;
                }
            }
            if (arg0->f0B == 2) {
                if ((s8)arg0->f0E == 0) {
                    if (arg0->fA7 == -1) {
                        arg0->fAC = 4;
                        arg0->fAD = 4;
                        func_800322A8((u8 *)arg0, (u8)arg0->fAC, 0);
                        arg0->f0E = 1;
                        t->f2 = 0x18;
                    }
                } else if ((s8)arg0->f0E == 1) {
                    if (t->f2 != 0) {
                        if (t->f4 == 0) {
                            func_801110B4(arg0, 1);
                            t->f4 = 3;
                        } else {
                            t->f4 = t->f4 - 1;
                        }
                        t->f2 = (u16)t->f2 - 1;
                    } else {
                        arg0->fAC = 5;
                        arg0->fAD = 5;
                        func_800322A8((u8 *)arg0, (u8)arg0->fAC, 0);
                        arg0->f0E = 2;
                    }
                } else if (arg0->fA7 == -1) {
                    arg0->fAC = 1;
                    arg0->fAD = 1;
                    func_800322A8((u8 *)arg0, (u8)arg0->fAC, 0);
                    t->f0 = 0x2D;
                    arg0->f0B = 0;
                }
            }
            if (arg0->f0B == 3) {
                u8 flags = arg0->fA6; /* matching form: an unsigned byte copy of the signed fA6 (lbu, not lb); a word local changes one instruction byte */
                s32 id = 0x1BF;
                s32 n;

                /* the sound id is chosen inside the condition so one call serves the three flag tests (separate arms compile to three calls) */
                if ((flags & 8) || (id = 0x1C0, (flags & 0x10) != 0) || (id = 0x1C1, (flags & 0x20) != 0)) {
                    func_8001A050(id, &arg0->pos);
                }
                if ((s8)arg0->f0E == 0) {
                    if (arg0->fA7 == -1) {
                        arg0->fAC = 7;
                        arg0->fAD = 7;
                        func_800322A8((u8 *)arg0, (u8)arg0->fAC, 0);
                        n = arg0->f03; /* read before the f0E and f1DE stores: the original loads it first, a plain use in the sum comes after them */
                        arg0->f0E = 1;
                        t->f6 = 0;
                        t->f2 = ((n & 0xF) + 4) * 4 + 1;
                    }
                } else if ((s8)arg0->f0E == 1) {
                    s16 cnt = t->f2; /* matching form: a halfword; an s32 local changes scheduling and register allocation and shrinks the function from 1260 to 1252 bytes */

                    if (cnt != 0) {
                        if (cnt != 1) {
                            if (t->f4 == 0) {
                                func_8001A050(0x1C2, &arg0->pos);
                                func_801110B4(arg0, 2);
                                t->f2 = (u16)t->f2 - 1;
                                t->f6 = t->f6 + 1;
                                func_801110B4(arg0, 2);
                                t->f2 = (u16)t->f2 - 1;
                                t->f6 = t->f6 + 1;
                                func_801110B4(arg0, 2);
                                t->f2 = (u16)t->f2 - 1;
                                t->f6 = t->f6 + 1;
                                func_801110B4(arg0, 2);
                                t->f4 = 0x1E;
                                t->f6 = t->f6 + 1;
                                t->f2 = (u16)t->f2 - 1;
                                if (t->f6 >= 0x10U) {
                                    t->f6 = 0;
                                }
                            } else {
                                t->f4 = t->f4 - 1;
                            }
                        } else {
                            if (t->f4 == 0) {
                                t->f2 = cnt - 1;
                            } else {
                                t->f4 = t->f4 - 1;
                            }
                        }
                    } else {
                        arg0->fAC = 8;
                        arg0->fAD = 8;
                        func_800322A8((u8 *)arg0, (u8)arg0->fAC, 0);
                        arg0->f0E = 2;
                    }
                } else if (arg0->fA7 == -1) {
                    arg0->fAC = 1;
                    arg0->fAD = 1;
                    func_800322A8((u8 *)arg0, (u8)arg0->fAC, 0);
                    t->f0 = 0x2D;
                    arg0->f0B = 0;
                }
            }
        } else {
            arg0->f1D8 = arg0->f1D8 - 1;
        }
    } else {
        arg0->f09 = 0;
        arg0->state = 0;
        arg0->f1D8 = 0;
    }
}

/* When f0B is 0, clears f1DC and f0E, then picks from f3B2 & 7. A value of 0 sets fAC = fAD = 2
 * and f0B = 1, 1..4 sets fAC = fAD = 3 and f0B = 2, and 5..7 sets fAC = fAD = 6 and f0B = 3.
 * Each arm then calls func_800322A8(rec, fAC, 0). */
void func_80110C64(StgRec *arg0) {
    u32 temp_v0;

    if (arg0->f0B == 0) {
        arg0->f1DC = 0;
        temp_v0 = arg0->f3B2 & 7;
        arg0->f0E = 0;
        /* the mode byte and the call are written in each arm; one shared call compiles differently */
        if (temp_v0 == 0) {
            arg0->fAC = 2;
            arg0->f0B = 1;
            arg0->fAD = 2;
            func_800322A8((u8 *)arg0, (u8)arg0->fAC, 0);
        } else if (temp_v0 < 5U) {
            arg0->fAC = 3;
            arg0->f0B = 2;
            arg0->fAD = 3;
            func_800322A8((u8 *)arg0, (u8)arg0->fAC, 0);
        } else {
            arg0->fAC = 6;
            arg0->f0B = 3;
            arg0->fAD = 6;
            func_800322A8((u8 *)arg0, (u8)arg0->fAC, 0);
        }
    }
}

/* When f0B is 0, clears f1DC and f0E. If (f3B2 & 0xF) < 5 it sets fAC = fAD = 2 and f0B = 1,
 * else it sets fAC = fAD = 3 and f0B = 2 (the following (f3B2 & 7) < 0xA test is always true, so
 * the fAC = 6, f0B = 3 arm never runs). Each arm then calls func_800322A8(rec, fAC, 0). */
void func_80110CF4(StgRec *arg0) {
    u16 temp_v1;

    if (arg0->f0B == 0) {
        temp_v1 = arg0->f3B2;
        arg0->f1DC = 0;
        arg0->f0E = 0;
        /* the stores and the call are written in each arm: a shared tail takes the mode from a constant, the original reloads fAC */
        if ((temp_v1 & 0xF) < 5) {
            arg0->fAC = 2;
            arg0->f0B = 1;
            arg0->fAD = 2;
            func_800322A8((u8 *)arg0, (u8)arg0->fAC, 0);
        } else if ((temp_v1 & 7) < 0xA) { /* always true ((temp_v1 & 7) < 8), so the last arm is unreachable; kept as the original code: the expected asm has the andi 7 / sltiu 0xA test and an else changes 14 lines and the size */
            arg0->fAC = 3;
            arg0->f0B = 2;
            arg0->fAD = 3;
            func_800322A8((u8 *)arg0, (u8)arg0->fAC, 0);
        } else {
            arg0->fAC = 6;
            arg0->f0B = 3;
            arg0->fAD = 6;
            func_800322A8((u8 *)arg0, (u8)arg0->fAC, 0);
        }
    }
}

/* When f0B is 0, clears f1DC and f0E, then picks from k = f3B2 & 7. A k below 4 sets fAC = fAD =
 * 2 and f0B = 1, 4 and 5 set fAC = fAD = 3 and f0B = 2, and 6 and 7 set fAC = fAD = 6 and f0B =
 * 3. Each arm then calls func_800322A8(rec, fAC, 0). */
void func_80110D8C(StgRec *arg0) {
    u32 k;

    if (arg0->f0B == 0) {
        arg0->f1DC = 0;
        k = arg0->f3B2 & 7;
        arg0->f0E = 0;
        if (k < 4) {
            arg0->fAC = 2;
            arg0->f0B = 1;
            arg0->fAD = 2;
            func_800322A8((u8 *)arg0, (u8) arg0->fAC, 0);
        } else if (k < 6) {
            arg0->fAC = 3;
            arg0->f0B = 2;
            arg0->fAD = 3;
            func_800322A8((u8 *)arg0, (u8) arg0->fAC, 0);
        } else {
            arg0->fAC = 6;
            arg0->f0B = 3;
            arg0->fAD = 6;
            func_800322A8((u8 *)arg0, (u8) arg0->fAC, 0);
        }
    }
}

/* Adds func_80031BEC(pos, D_800B51C4, f56 & 0xFFF, 0x20) to f56 (masked 0xFFF). If mask 0x10 of
 * the byte at +0x3B4 is set, it sets f09 = 2, f0B = 0, f1D8 = 0, ORs mask 0x20 into that byte
 * and returns. Otherwise, if the low halfword of the func_80031BEC result is 0, it clears f09,
 * state and f1D8. */
void func_80110E20(StgRec *r) {
    s32 temp_v0;
    u8 *flags;

    flags = (u8 *)r + 0x3B4; /* PS1-layout */
    temp_v0 = func_80031BEC((SVECTOR *)&((StgMove *)r)->pos, (SVECTOR *)D_800B51C4, r->f56 & 0xFFF, 0x20);
    r->f56 = (s16) ((r->f56 + temp_v0) & 0xFFF);
    if (*flags & 0x10) {
        r->f09 = 2;
        r->f0B = 0;
        r->f1D8 = 0;
        *flags = (u8) (*flags | 0x20);
        return;
    }
    if (((u32)temp_v0 << 0x10) == 0) {
        r->f09 = 0;
        r->state = 0;
        r->f1D8 = 0;
    }
}

/* When fA7 == -1 or state == 1, it sets state = 1, clears mask 0x04 of the byte at +0x3B4 and,
 * if fAD != 1, sets fAC = fAD = 1 and calls func_800322A8(rec, fAC, 0). It then sets f09 = 2,
 * f0B = 0, f1D8 = 0 and ORs mask 0x20 into the byte at +0x3B4. */
void func_80110EB8(StgRec *r) {
    u8 *flags;

    flags = (u8 *)r + 0x3B4; /* PS1-layout */
    if ((r->fA7 == -1) || (r->state == 1)) {
        r->state = 1;
        *flags = (u8) (*flags & 0xFB);
        if (r->fAD != 1) {
            r->fAC = 1;
            r->fAD = 1;
            func_800322A8((u8 *)r, (s32) (u8) r->fAC, 0);
        }
        r->f09 = 2;
        r->f0B = 0;
        r->f1D8 = 0;
        *flags = (u8) (*flags | 0x20);
    }
}

/* When f1D8 is 0, it takes a record from func_80031618 and, if one is returned, fills it (kind
 * 5, f2 0x80, f3 0x40, f0D, f38 from an entry of f180: entry 0 and f0D 3 when f1DD is 8, else
 * entry D_80131F44[f1DD * 2] and f0D D_80131F45[f1DD * 2]). When f1DD is 8 it also calls
 * func_80047148(rec, &f180[0]) and sets f08 = 2. It then sets f1D8 = 4 and increments f1DD. A
 * nonzero f1D8 is decremented instead. */
void func_80110F54(StgRec *arg0) {
    StgFx *fx;
    u8 idx;
    u8 *sub = (u8 *)arg0 + 0x1D8; /* PS1-layout: the sub-record at 0x1D8 (halfword timer, byte at +5 is f1DD) */

    if (arg0->f1D8 == 0) {
        if (arg0->f1DD == 8) {
            fx = (StgFx *)func_80031618();
            if (fx != 0) {
                fx->kind = 5;
                fx->f2 = 0x80;
                fx->f3 = 0x40;
                fx->f0D = 3;
                fx->f38.x = arg0->f180[0].vx;
                fx->f38.y = arg0->f180[0].vy;
                fx->f38.z = arg0->f180[0].vz;
            }
            func_80047148(arg0, &arg0->f180[0]);
            arg0->f08 = 2;
        } else {
            idx = D_80131F44[arg0->f1DD * 2];
            fx = (StgFx *)func_80031618();
            if (fx != 0) {
                fx->kind = 5;
                fx->f2 = 0x80;
                fx->f3 = 0x40;
                fx->f0D = D_80131F45[arg0->f1DD * 2];
                fx->f38.x = arg0->f180[idx].vx;
                fx->f38.y = arg0->f180[idx].vy;
                fx->f38.z = arg0->f180[idx].vz;
            }
        }
        *(s16 *)sub = 4;
        sub[5]++; /* PS1-layout */
        return;
    }
    arg0->f1D8--;
}

/* Takes a record from func_80031518 and, if one is returned, sets kind 3, f2 1, f4 0 and fF
 * (0x10 after func_8001A050(0x1BE, pos) when mask 2 of arg1 is clear, else 9). It computes cos
 * and sin of f56 plus an angle (0x800 plus a value from f6A of the tail at +0x348 by f03 & 0xF
 * when the low byte of arg1 is 0, 0x800 when it is 1, else D_80131F54[f1DE]). It then places the
 * record at f180[0] (fF 0x10) or f180[1], runs func_8002FFC4 and sets PL_WORK fC4 from them,
 * ending in func_80030EE8(rec, &fC4, 0x30) or func_80030968(rec, player, 0x14, 0, 0xFF). */
void func_801110B4(StgRec *arg0, s32 arg1) {
    PL_WORK *pl;
    StgBurst *o;
    StgBurst *tmp;
    s32 len;
    s32 ang;
    s32 sinv;
    s32 v;
    u8 *e;
    StgBurstSub *sub;
    s32 flags;

    sinv = 0; /* one variable for the angle offset and then the sine (separate ones take other registers) */
    len = SquareRoot0(arg0->f80);
    tmp = (StgBurst *)func_80031518(); /* o = tmp comes after the locals below: assigning o here schedules its register copy before them */
    flags = arg1;
    sub = (StgBurstSub *)((u8 *)arg0 + 0x348); /* PS1-layout */
    pl = (PL_WORK *)D_800B51B0;
    o = tmp;
    e = (u8 *)arg0 + 0x1D8; /* PS1-layout */
    if (o != 0) {
        o->kind = 3;
        o->f2 = 1;
        o->f4 = 0;
        if (!(arg1 & 2)) {
            func_8001A050(0x1BE, &arg0->pos);
            v = 0x10;
        } else {
            v = 9;
        }
        o->fF = v;
        /* the cosine is stored back into arg1 (its register is free after flags = arg1): a separate local takes another register */
        if ((flags & 0xFF) == 0) {
            switch (arg0->f03 & 0xF) {
            case 0:
                sinv = (sub->f6A & 0x3F) - 0x20;
                break;
            case 1:
                sinv = (sub->f6A & 0x7F) - 0x40;
                break;
            case 2:
                sinv = (sub->f6A & 0x3FF) - 0x200;
                break;
            }
            ang = (s16)sinv + 0x800;
            arg1 = rcos(arg0->f56 + ang);
            sinv = rsin(arg0->f56 + ang);
        } else if ((flags & 0xFF) == 1) {
            arg1 = rcos(arg0->f56 + 0x800);
            sinv = rsin(arg0->f56 + 0x800);
        } else {
            arg1 = rcos(arg0->f56 + D_80131F54[((StgRec *)((u8 *)e - 0x1D8))->f1DE] /* PS1-layout */);
            sinv = rsin(arg0->f56 + D_80131F54[((StgRec *)((u8 *)e - 0x1D8))->f1DE] /* PS1-layout */);
        }
        if (o->fF == 0x10) {
            o->pos.x = arg0->f180[0].vx;
            o->pos.y = arg0->f180[0].vy;
            o->pos.z = arg0->f180[0].vz;
            o->fix.x = (u32)o->pos.x << 16;
            o->fix.y = (u32)o->pos.y << 16;
            o->fix.z = (u32)o->pos.z << 16;
            func_8002FFC4((s16 *)&o->pos, (s32 *)&o->fix, (u16)arg0->f56 & 0xFFF, 0x550, 0, 0);
            pl->fC4.x = (u16)o->pos.x + ((sinv * len) >> 12);
            if ((flags & 0xFF) == 0) {
                pl->fC4.y = pl->f3AA + ((sub->f6A & 0x3F) + 0xFFE0);
            } else {
                pl->fC4.y = (u16)pl->f3EA + 0x30;
            }
            pl->fC4.z = (u16)o->pos.z + ((arg1 * len) >> 12);
            func_80030EE8((u8 *)o, &pl->fC4, 0x30);
            return;
        }
        o->pos.x = arg0->f180[1].vx;
        o->pos.y = arg0->f180[1].vy;
        o->pos.z = arg0->f180[1].vz;
        o->fix.x = (u32)o->pos.x << 16;
        o->fix.y = (u32)o->pos.y << 16;
        o->fix.z = (u32)o->pos.z << 16;
        func_8002FFC4((s16 *)&o->pos, (s32 *)&o->fix, (u16)arg0->f56 & 0xFFF, 0x550, 0, 0);
        pl->fC4.x = (u16)o->pos.x + ((sinv * ((sub->f6A & 0x3FF) + 0x80)) >> 12);
        pl->fC4.y = o->pos.y;
        pl->fC4.z = (u16)o->pos.z + ((arg1 * ((sub->f6A & 0x3FF) + 0x80)) >> 12);
        func_80030968((u8 *)o, pl, 0x14, 0, 0xFF);
    }
}

/* Per frame. Copies pos, fix and rot to pos2, fix2 and rot2, sets fAD = fAC, calls
 * D_80131F80[f08](rec, D_800C4C48, tail at +0x348) and func_80111C40(rec, tail). It then calls
 * func_800322A8(rec, fAC, halfword at +0x34A) if fAC != fAD, else func_80032488(rec). When the
 * byte at +0x35A is nonzero and mask 0x02 of f00 is set, it calls func_8002C8CC(rec, 0x26,
 * 0x200, 0). */
void func_8011146C(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    u8 *s1;
    StgMove *m = (StgMove *)arg0;

    m->pos2 = m->pos;
    m->fix2 = m->fix;
    m->rot2 = m->rot;
    arg0->fAD = arg0->fAC;
    s1 = (u8 *)arg0 + 0x348; /* PS1-layout */
    PS1_FN(StgFnArgs, D_80131F80[arg0->f08])(arg0, D_800C4C48, s1);
    func_80111C40(arg0, s1);
    if ((u8)arg0->fAC != arg0->fAD) {
        func_800322A8((u8 *)arg0, (u8)arg0->fAC, *(s16 *)((u8 *)arg0 + 0x34A) /* PS1-layout */);
    } else {
        func_80032488(arg0);
    }
    if ((s1[0x12] /* PS1-layout */ != 0) && (arg0->f00 & 2)) {
        func_8002C8CC((u8 *)arg0, 0x26, 0x200, 0);
    }
}

/* Init. Sets mask 0x02 of f00, calls func_8002F9C4(rec, NULL), sets f158 = 0x02000200, the word
 * at +0x15C = 0x42100200, f78 = 0, fAC = 0 and fAD = 0xFF. In arg2 it clears the halfwords at +2
 * and +0 and sets the byte at +0x12 to 1. It calls func_80111BF0 and func_80111C18 with index 1,
 * then sets f0C = 0, f08 = 1 and clears f09, state and f0B. */
#ifdef NON_MATCHING
void func_801115A0(StgRec *arg0, void *arg1, void *arg2) {
    arg0->f00 |= 2;
    func_8002F9C4((u8 *)arg0, NULL);
    arg0->f158 = 0x02000200;
    /* device: cast word store at +0x15C, refused 2026-11-04 */
    *(u32 *)((u8 *)arg0 + 0x15C) = 0x42100200; /* PS1-layout: a word over f15C and f15E */
    arg0->f78 = 0;
    arg0->fAC = 0;
    arg0->fAD = 0xFF;
    /* Matching form: offset 2 is cleared before offset 0 (the reverse order changes two listing lines). */
    *(s16 *)((u8 *)arg2 + 0x2) = 0; /* PS1-layout */
    *(s16 *)((u8 *)arg2 + 0x0) = 0; /* PS1-layout */
    *((u8 *)arg2 + 0x12) = 1; /* PS1-layout */
    func_80111BF0(arg0, arg2, 1);
    func_80111C18(arg0, (StgInitB *)arg2, 1);
    arg0->f0C = 0;
    arg0->f08 = 1;
    arg0->f09 = 0;
    arg0->state = 0;
    arg0->f0B = 0;
}
#else
INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8010C530", func_801115A0);
#endif

void func_80111D88(StgRec *arg0);

/* Steps on f09 (0..6), driven by f09 and f10 of arg1. Each step calls func_80111C18(arg0, arg2,
 * n) with an n chosen from f10 and sometimes sets fAC (1, 2 or 3) with the halfword at arg2 + 2
 * cleared. A matching f10 can advance f09. Steps 3 and 4 set fAD = 0xFF, step 5 at f10 0x121
 * also calls func_80111BF0 with 2, and step 6 calls func_80111D88 and increments f0C (f10 of 40
 * also clears mask 0x02 of f00 and the byte at arg2 + 0x12, 45 also increments f09). */
void func_80111658(StgRec *arg0, void *arg1, void *arg2) {
    switch (arg0->f09) {
    case 0:
        if ((((StgRec *)arg1)->f09 == 2) && (((StgRec *)arg1)->f10 == 0x14)) {
            arg0->fAC = 1;
            *(s16 *)((u8 *)arg2 + 0x2) = 0; /* PS1-layout */
            arg0->f09 += 1;
        }
        break;
    case 1:
        if (((StgRec *)arg1)->f09 == 2) {
            switch (((StgRec *)arg1)->f10) {
            case 0x10E:
                arg0->fAC = 2;
                *(s16 *)((u8 *)arg2 + 0x2) = 0; /* PS1-layout */
                break;
            case 0xF0:
            case 0x140:
            case 0x7A:
            case 0x22:
                func_80111C18(arg0, arg2, 6);
                break;
            case 0x127:
            case 0x6E:
            case 0x181:
            case 0xC8:
                func_80111C18(arg0, arg2, 1);
                break;
            }
        } else if (((StgRec *)arg1)->f09 == 7) {
            if (((StgRec *)arg1)->f10 == 1) {
                func_80111C18(arg0, arg2, 7);
                arg0->f09 += 1;
            }
        }
        break;
    case 2:
        if (((StgRec *)arg1)->f09 == 7) {
            switch (((StgRec *)arg1)->f10) {
            case 0xD5:
            case 0x125:
            case 0x67:
                func_80111C18(arg0, arg2, 7);
                break;
            case 0x193:
            case 0x111:
            case 0xC3:
            case 0x4A:
                func_80111C18(arg0, arg2, 5);
                break;
            }
        } else if (((StgRec *)arg1)->f09 == 9) {
            if (((StgRec *)arg1)->f10 == 1) {
                arg0->fAC = 3;
                *(s16 *)((u8 *)arg2 + 0x2) = 0; /* PS1-layout */
                func_80111C18(arg0, arg2, 2);
                arg0->f09 += 1;
            }
        }
        break;
    case 3:
        arg0->fAD = 0xFF;
        if (((StgRec *)arg1)->f09 == 9) {
            switch (((StgRec *)arg1)->f10) {
            case 0x41:
            case 0x78:
            case 0xA:
                func_80111C18(arg0, arg2, 8);
                break;
            case 0xD2:
            case 0xFA:
                func_80111C18(arg0, arg2, 9);
                break;
            case 0x13E:
            case 0x186:
                func_80111C18(arg0, arg2, 0xA);
                break;
            case 0x1AE:
            case 0x172:
            case 0x131:
            case 0xE1:
            case 0xBE:
            case 0x5A:
            case 0x30:
                func_80111C18(arg0, arg2, 2);
                break;
            }
        } else if (((StgRec *)arg1)->f09 == 10) {
            if (((StgRec *)arg1)->f10 == 1) {
                func_80111C18(arg0, arg2, 2);
                arg0->f09 += 1;
            }
        }
        break;
    case 4:
        arg0->fAD = 0xFF;
        switch (((StgRec *)arg1)->f10) {
        case 0xAA:
            func_80111C18(arg0, arg2, 0xB);
            arg0->f09 += 1;
            break;
        case 0x3C:
        case 0x11:
            func_80111C18(arg0, arg2, 0xB);
            break;
        case 0x96:
        case 0x2D:
            func_80111C18(arg0, arg2, 2);
            break;
        }
        break;
    case 5:
        switch (((StgRec *)arg1)->f10) {
        case 0xF8:
            func_80111C18(arg0, arg2, 2);
            break;
        case 0x118:
            func_80111C18(arg0, arg2, 0xB);
            break;
        case 0x121:
            func_80111BF0(arg0, arg2, 2);
            func_80111C18(arg0, arg2, 4);
            arg0->f09 += 1;
            break;
        }
        break;
    case 6:
        if (((StgRec *)arg1)->f09 == 0xB) {
            switch (((StgRec *)arg1)->f10) {
            /* identical bodies kept apart: one shared case label gives the jump table one entry for all three */
            case 25:
                func_80111D88(arg0);
                arg0->f0C += 1;
                break;
            case 30:
                func_80111D88(arg0);
                arg0->f0C += 1;
                break;
            case 35:
                func_80111D88(arg0);
                arg0->f0C += 1;
                break;
            case 40:
                arg0->f00 &= 0xFD;
                *((u8 *)arg2 + 0x12) = 0; /* PS1-layout */
                func_80111D88(arg0);
                arg0->f0C += 1;
                break;
            case 45:
                func_80111D88(arg0);
                arg0->f0C += 1;
                arg0->f09 += 1;
                break;
            }
        }
        break;
    }
}

/* Clears arg1 fE and fC, sets fD = -1 and f04 = D_801320F0[arg2]. */
void func_80111BF0(void *arg0, StgInitA *arg1, s32 arg2) {
    arg1->fE = 0;
    arg1->fC = 0;
    arg1->fD = -1;
    arg1->f04 = D_801320F0[arg2];
}

/* Clears arg1 f11 and fF, sets f10 = -1 and f08 = D_80132100[arg2]. */
void func_80111C18(void *arg0, StgInitB *arg1, s32 arg2) {
    arg1->f11 = 0;
    arg1->fF = 0;
    arg1->f10 = -1;
    arg1->f08 = D_80132100[arg2];
}

/* Two scrolling-text cursors in one block (PS1-layout): the address of a byte string at +4 and +8, the byte last read at +0xC and +0xF,
 * the byte last used at +0xD and +0x10, the index into each string at +0xE and +0x11. */
typedef struct {
    u8 pad0[0x4];
    u32 str1;       /* 0x04 */
    u32 str2;       /* 0x08 */
    u8 cur1;        /* 0x0C */
    s8 prev1;       /* 0x0D */
    s8 idx1;        /* 0x0E */
    u8 cur2;        /* 0x0F */
    s8 prev2;       /* 0x10 */
    s8 idx2;        /* 0x11 */
} StgTextCur2;
PS1_LAYOUT(StgTextCur2, 0x14);

/* Advances two string cursors (strings at +4 and +8). For each it reads the byte after the
 * current index and, unless that is 0x7E, sets the index to 0 if the byte is 0x7F, else to index
 * + 1. It stores the byte at the index as cur and, when cur (as s8) differs from prev, calls
 * func_8002D320(arg0 f88, 0x50004 or 0x70006, func_8002D404(cur, 0x3E, 0x3A, 4)). It then stores
 * prev = cur. */
void func_80111C40(StgRec *arg0, u8 *cursors) {
    StgTextCur2 *arg1 = (StgTextCur2 *)cursors;
    s8 idx = arg1->idx1; /* matching: the index locals stay signed bytes (an s32 idx changes twelve listing lines and frame offsets; an s32 idx2 changes eighteen lines and shrinks the function from 328 to 320 bytes) */
    s32 c = PS1_P(s8, arg1->str1)[idx + 1];
    s8 idx2; /* a second pair of locals: reusing idx and c for the second cursor changes the scheduling; matching: the index locals stay signed bytes (an s32 idx changes twelve listing lines and frame offsets; an s32 idx2 changes eighteen lines and shrinks the function from 328 to 320 bytes) */
    s32 c2;

    if (c != 0x7E) {
        if (c == 0x7F) {
            arg1->idx1 = 0;
        } else {
            arg1->idx1 = idx + 1;
        }
    }
    arg1->cur1 = PS1_P(u8, arg1->str1)[arg1->idx1];
    if ((s8)arg1->cur1 != arg1->prev1) {
        func_8002D320(arg0->f88, 0x50004, func_8002D404((s8)arg1->cur1, 0x3E, 0x3A, 4));
    }
    arg1->prev1 = arg1->cur1;
    idx2 = arg1->idx2;
    /* `arg1->str2` is read 2 times: cached in a local it gives 7 differing lines (328 -> 324 B) (formlint) */
    c2 = PS1_P(s8, arg1->str2)[idx2 + 1];
    if (c2 != 0x7E) {
        if (c2 == 0x7F) {
            arg1->idx2 = 0;
        } else {
            arg1->idx2 = idx2 + 1;
        }
    }
    arg1->cur2 = PS1_P(u8, arg1->str2)[arg1->idx2];
    if ((s8)arg1->cur2 != arg1->prev2) {
        func_8002D320(arg0->f88, 0x70006, func_8002D404((s8)arg1->cur2, 0x3E, 0x3A, 4));
    }
    arg1->prev2 = arg1->cur2;
}

/* Takes a record from func_80031618 and, if one is returned, sets kind 5, f2 0x80, f3 0x41, f0D
 * 3 and f38 x, y, z to the pos plus the D_80132130, D_80132132 and D_80132134 entries indexed
 * f0C * 4. */
void func_80111D88(StgRec *arg0) {
    StgFx *fx;

    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 5;
        fx->f2 = 0x80;
        fx->f3 = 0x41;
        fx->f0D = 3;
        fx->f38.x = (u16)((StgMove *)arg0)->pos.x + D_80132130[arg0->f0C * 4];
        fx->f38.y = (u16)((StgMove *)arg0)->pos.y + D_80132132[arg0->f0C * 4];
        fx->f38.z = (u16)((StgMove *)arg0)->pos.z + D_80132134[arg0->f0C * 4];
    }
}

/* Switch on f08. At 0 it sets mask 0x02 of f00, calls func_8002F9C4(rec, NULL), sets f158 and
 * the word at +0x15C, zeroes rot.x, the words at +0x44, +0x48, +0x64, +0x74 and f70, sets fix
 * and fix2 to pos << 16, calls func_800322A8(rec, 0, 0) and increments f08, then falls into 1.
 * At 1 it calls func_80033A28(rec), stores f58 in the scratchpad halfword at 0x12C and calls
 * func_8003346C(rec). */
#ifdef NON_MATCHING
void func_80111E44(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;

    switch (arg0->f08) {
    case 0:
        arg0->f00 |= 2;
        func_8002F9C4((u8 *)arg0, NULL);
        arg0->f158 = 0x02000200;
        /* device: cast word store at +0x15C, refused 2026-11-04 */
        *(u32 *)((u8 *)arg0 + 0x15C) = 0x42100200; /* PS1-layout */
        ((StgMove *)arg0)->rot.x = 0;
        *(u32 *)((u8 *)arg0 + 0x64) = 0; /* PS1-layout: word over f64/f66 */
        *(u32 *)((u8 *)arg0 + 0x44) = 0; /* PS1-layout: word over f44/f46 */
        *(u32 *)((u8 *)arg0 + 0x48) = 0; /* PS1-layout: word over f48/f4A */
        *(u32 *)((u8 *)arg0 + 0x64) = 0; /* PS1-layout; matching: the original stores f64 twice */
        arg0->f70 = 0;
        *(u32 *)((u8 *)arg0 + 0x74) = 0; /* PS1-layout */
        ((StgMove *)arg0)->fix.x = ((StgMove *)arg0)->fix2.x = (u32)((StgMove *)arg0)->pos.x << 16;
        /* matching: z is written before y (in source order y-before-z loads pos.z first and swaps the registers, 6 lines); each value is stored to fix2 then fix */
        ((StgMove *)arg0)->fix.z = ((StgMove *)arg0)->fix2.z = (u32)((StgMove *)arg0)->pos.z << 16;
        ((StgMove *)arg0)->fix.y = ((StgMove *)arg0)->fix2.y = (u32)((StgMove *)arg0)->pos.y << 16;
        func_800322A8((u8 *)arg0, 0, 0);
        arg0->f08++;
        /* fallthrough */
    case 1:
        func_80033A28((u8 *)arg0);
        *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x12C)) = arg0->f58;
        func_8003346C((u8 *)arg0);
        return;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8010C530", func_80111E44);
#endif

/* Clears f08 and f09 and stores the word D_80132164[arg1] at +0. */
#ifdef NON_MATCHING
void func_80111F40(StgRec *arg0, s32 arg1) {
    u32 v;

    arg0->f08 = 0;
    /* device: carry temp across a store, refused 2026-11-02 */
    v = D_80132164[arg1];
    arg0->f09 = 0;
    *(u32 *)((u8 *)arg0 + 0x0) = v; /* PS1-layout: a word over f00 and the bytes after it */
}
#else
INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8010C530", func_80111F40);
#endif

/* Clears state and f0B and stores the word D_801321B8[arg1] at +4. */
#ifdef NON_MATCHING
void func_80111F60(StgRec *arg0, s32 arg1) {
    u32 v;

    arg0->state = 0;
    /* device: carry temp across a store, refused 2026-11-02 */
    v = D_801321B8[arg1];
    arg0->f0B = 0;
    *(u32 *)((u8 *)arg0 + 0x4) = v; /* PS1-layout: a word over f04..f07 */
}
#else
INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8010C530", func_80111F60);
#endif

/* Two message-script tracks of one record (PS1-layout): script pointer, position, frames left. */
typedef struct {
    u32 tab0;       /* 0x00 */
    u32 tab1;       /* 0x04 */
    s8 pos0;        /* 0x08 */
    s8 wait0;       /* 0x09 */
    s8 pos1;        /* 0x0A */
    s8 wait1;       /* 0x0B */
} StgScriptPair;
PS1_LAYOUT(StgScriptPair, 0xC);
/* Steps two script tracks (tables at +0 and +4, positions at +8 and +0xA, waits at +9 and +0xB).
 * For each, a zero wait reads the table byte at the position and, unless it is 0x7E, resets the
 * position to 0 if it is 0x7F, calls func_8002D320(arg0 f88, 0x50004 or 0x70006,
 * func_8002D404(byte, 0x3E, 0x3A, 4)), loads the wait from the next byte and advances the
 * position by 2. A nonzero wait is decremented. */
void func_80111F80(void *rec, void *cur) {
    StgRec *arg0 = (StgRec *)rec;
    StgScriptPair *arg1 = (StgScriptPair *)cur;

    if (arg1->wait0 == 0) {
        if (PS1_P(s8, arg1->tab0)[arg1->pos0] != 0x7E) {
            if (PS1_P(s8, arg1->tab0)[arg1->pos0] == 0x7F) {
                arg1->pos0 = 0;
            }
            func_8002D320(arg0->f88, 0x50004, func_8002D404(PS1_P(s8, arg1->tab0)[arg1->pos0], 0x3E, 0x3A, 4));
            arg1->wait0 = PS1_P(u8, arg1->tab0)[arg1->pos0 + 1];
            arg1->pos0 = arg1->pos0 + 2;
        }
    } else {
        arg1->wait0 = arg1->wait0 - 1;
    }
    if (arg1->wait1 == 0) {
        if (PS1_P(s8, arg1->tab1)[arg1->pos1] != 0x7E) {
            if (PS1_P(s8, arg1->tab1)[arg1->pos1] == 0x7F) {
                arg1->pos1 = 0;
            }
            func_8002D320(arg0->f88, 0x70006, func_8002D404(PS1_P(s8, arg1->tab1)[arg1->pos1], 0x3E, 0x3A, 4));
            arg1->wait1 = PS1_P(u8, arg1->tab1)[arg1->pos1 + 1];
            arg1->pos1 = arg1->pos1 + 2;
        }
    } else {
        arg1->wait1 = arg1->wait1 - 1;
    }
}

/* Sets f20 to 0xFED50000 minus (rsin((scratchpad halfword at +2 & 0x7C) << 6) << 6) and pos.y to
 * f20 >> 16. */
void func_801120E4(StgRec *arg0) {
    s32 temp_v1;

    temp_v1 = 0xFED50000 - (s32)((u32)rsin((*(u16 *)MEMMAP_PTR(SCRATCHPAD(2)) & 0x7C) << 6) << 6);
    arg0->f20 = temp_v1;
    arg0->pos.y = (s16) (temp_v1 >> 0x10);
}

void func_801124D0(StgRec *arg0, StgRec *arg1);

/* Sets mask 0x02 of f00, calls func_8002F9C4(rec, NULL), sets f158 = 0x02000200, the word at
 * +0x15C = 0x42100200 and f78 = 0, increments f08 and calls func_801124D0(arg0, arg1). */
#ifdef NON_MATCHING
void func_80112134(StgRec *arg0, StgRec *arg1) {
    arg0->f00 |= 2;
    func_8002F9C4((u8 *)arg0, NULL);
    arg0->f158 = 0x02000200;
    /* device: cast word store at +0x15C, refused 2026-11-04 */
    *(u32 *)((u8 *)arg0 + 0x15C) = 0x42100200; /* PS1-layout: a word over f15C and f15E; matching: separate halfword stores f15C = 0x200, f15E = 0x4210 change 13 lines and the size */
    arg0->f78 = 0;
    arg0->f08 = arg0->f08 + 1;
    func_801124D0(arg0, arg1);
}
#else
INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8010C530", func_80112134);
#endif

/* Calls func_801120E4, then func_800322A8(rec, 0, 0) if D_800C4C58 is 1, else
 * func_80032488(rec). On D_800C4C58 of 1 it calls func_80111F60(arg1, 0) and func_80111F40(arg1,
 * 0), on 0x3C func_80111F60(arg1, 4) and on 0xAA func_80111F60(arg1, 0). */
void func_801121AC(StgRec *arg0, StgRec *arg1) {
    func_801120E4(arg0);
    if (D_800C4C58 == 1) {
        func_800322A8((u8 *)arg0, 0, 0);
    } else {
        func_80032488(arg0);
    }
    switch (D_800C4C58) {
    case 0x1:
        func_80111F60(arg1, 0);
        func_80111F40(arg1, 0);
        return;
    case 0x3C:
        func_80111F60(arg1, 4);
        return;
    case 0xAA:
        func_80111F60(arg1, 0);
        return;
    }
}

/* The separate arms with the same call are kept for the match (the original has a stub per case). */
void func_80112284(StgRec *arg0, StgRec *arg1) {
    func_801120E4(arg0);
    func_80032488(arg0);
    switch (D_800C4C58) {
    case 1:
        func_80111F60(arg1, 4);
        func_80111F40(arg1, 0);
        break;
    case 0x32:
        func_80111F60(arg1, 0);
        break;
    case 0x8C:
        func_80111F60(arg1, 0);
        break;
    case 0xD2:
        func_80111F60(arg1, 0);
        break;
    case 0x122:
        func_80111F60(arg1, 0);
        break;
    case 0x3C:
    case 0x96:
    case 0xDC:
    case 0x140:
        func_80111F60(arg1, 4);
        break;
    }
}

/* When D_800C4C58 is 1, calls func_80111F60(arg1, 5) and func_80111F40(arg1, 1). It then always
 * calls func_8002FEA4(rec, 0, f46, 0) and func_80032488(rec). */
void func_801123AC(StgRec *arg0, StgRec *arg1) {
    if (D_800C4C58 == 1) {
        func_80111F60(arg1, 5);
        func_80111F40(arg1, 1);
    }
    func_8002FEA4((u8 *) arg0, 0, arg0->f46, 0);
    func_80032488(arg0);
}

/* When D_800C4C58 is 1, calls func_80111F60(arg1, 1) and func_80111F40(arg1, 1). It then always
 * calls func_8002FEA4(rec, f44, f46, 0) and func_80032488(rec). */
void func_80112420(StgRec *arg0, StgRec *arg1) {
    if (D_800C4C58 == 1) {
        func_80111F60(arg1, 1);
        func_80111F40(arg1, 1);
    }
    func_8002FEA4((u8 *) arg0, arg0->f44, arg0->f46, 0);
    func_80032488(arg0);
}

/* Calls func_8002FEA4(rec, f44, f46, 0), then func_80032488(rec); arg1 is unused. */
void func_80112494(StgRec *arg0, StgRec *arg1) {
    func_8002FEA4((u8 *)arg0, arg0->f44, arg0->f46, 0);
    func_80032488(arg0);
}

/* Reads the byte D_800C4C48[9] and, when the D_801321D0 entry it indexes is nonzero, copies pos,
 * fix and rot to pos2, fix2 and rot2 and calls that entry with (arg0, arg1). */
void func_801124D0(StgRec *arg0, StgRec *arg1) {
    u8 *p51 = &D_800C4C48[9]; /* D_800C4C51, the scene record's byte +9 */
    u32 *tbl = D_801321D0;

    if (tbl[*p51] != 0) {
        ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
        ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
        ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
        PS1_FN(StgFnRec2, tbl[*p51])(arg0, arg1);
    }
}

/* Calls D_801321F8[f08](rec, tail at +0x348), then func_80111F80(rec, tail). */
void func_8011259C(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    void *temp_s1;

    temp_s1 = (u8 *)arg0 + 0x348; /* PS1-layout: the sub-record at +0x348 */
    PS1_FN(StgFnRec2, D_801321F8[arg0->f08])(arg0, (StgRec *)temp_s1);
    func_80111F80(arg0, temp_s1);
}

/* Per-frame step of a stage object of this overlay (an entry of the object table, handler table D_80132200 indexed by the mode byte +8): the position, fixed-point
 * position and rotation are copied to their "previous" slots, the animation number (fAC into fAD) is remembered, and the mode handler runs with the record, the scene
 * record D_800C4C48 and the group at +0x348 (StgFnRec3). The group at +0x348 is also a scrolling-text cursor (StgTextCur) that func_801130D0 advances. If the animation number
 * changed, the new animation is started with the entry halfword at +0x34A (func_800322A8), else it is ticked (func_80032488). With bit 1 of the flag byte f00 set: byte +0x353 = 1 queues a record
 * for the draw pass (func_8002C8CC, 0x24, 0x200) and = 2 queues one for the position 0x70 lower in z (func_8002CA10). The object is not known, so the function keeps its address name. */
void func_801125F8(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    StgMove *mover = (StgMove *)obj;
    u8 *text;
    StgPos draw_pos;

    mover->pos2 = mover->pos;
    mover->fix2 = mover->fix;
    mover->rot2 = mover->rot;
    obj->fAD = obj->fAC;
    text = (u8 *)obj + 0x348; /* PS1-layout */
    PS1_FN(StgFnRec3, D_80132200[obj->f08])(obj, (StgRec *)D_800C4C48, (StgRec *)text);
    func_801130D0(obj, (StgTextCur *)text);
    if ((u8)obj->fAC != obj->fAD) {
        func_800322A8((u8 *)obj, (u8)obj->fAC, *(s16 *)((u8 *)obj + 0x34A) /* PS1-layout */);
    } else {
        func_80032488(obj);
    }
    if (obj->f00 & 2) {
        if (((StgRec *)text)->f0B == 1) {
            func_8002C8CC((u8 *)obj, 0x24, 0x200, 0);
        } else if (((StgRec *)text)->f0B == 2) {
            draw_pos = ((StgMove *)obj)->pos;
            draw_pos.z -= 0x70;
            func_8002CA10(&draw_pos, 0x24, 0x200, 0);
        }
    }
}

/* Init. Sets mask 0x02 of f00, calls func_8002F9C4(rec, NULL), sets f158 = 0x02000200, the word
 * at +0x15C = 0x42100200, f78 = 0, fAC = 1 and fAD = 0xFF. In arg2 it clears the halfwords at +2
 * and +0 and sets f0B = 1. It calls func_801130A8(arg0, arg2, 1), then sets f08 = 1 and clears
 * f09, state and f0B. */
#ifdef NON_MATCHING
void func_8011277C(StgRec *arg0, StgRec *arg1, StgRec *arg2) {
    arg0->f00 |= 2;
    func_8002F9C4((u8 *)arg0, NULL);
    arg0->f158 = 0x2000200;
    /* device: cast word store at +0x15C, refused 2026-11-04 */
    *(u32 *)((u8 *)arg0 + 0x15C) = 0x42100200; /* PS1-layout: a word over f15C and f15E */
    arg0->f78 = 0;
    arg0->fAC = 1;
    arg0->fAD = 0xFF;
    *(u16 *)((u8 *)arg2 + 0x2) = 0; /* PS1-layout: the halfword over f02 and f03 */
    *(u16 *)((u8 *)arg2 + 0x0) = 0; /* PS1-layout: the halfword over f00 and f01 */
    arg2->f0B = 1;
    func_801130A8(arg0, arg2, 1);
    arg0->f08 = 1;
    arg0->f09 = 0;
    arg0->state = 0;
    arg0->f0B = 0;
}
#else
INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8010C530", func_8011277C);
#endif

/* Calls D_80132208[f09](arg0, arg1, arg2). */
void func_80112818(StgRec *arg0, StgRec *arg1, StgRec *arg2) {
    PS1_FN(StgFnRec3, D_80132208[arg0->f09])(arg0, arg1, arg2);
}

/* Sets fAD = 0xFF. When arg1 f09 is 0x15 it calls func_801130A8(arg0, arg2, n) with n from arg1
 * f10 (0x6E gives 1, 0xA0 or 0x3C give 8, 0xA or 0xE6 give 9). When arg1 f09 is 0x17 and f10 is
 * 1 it calls func_801130A8(arg0, arg2, 2) and sets f09 = 1 and state = 0. */
void func_80112854(StgRec *arg0, StgRec *arg1, StgRec *arg2) {
    arg0->fAD = 0xFF;
    if (arg1->f09 == 0x15) {
        switch (arg1->f10) {
        case 0x6E:
            func_801130A8(arg0, arg2, 1);
            break;
        case 0xA0:
        case 0x3C:
            func_801130A8(arg0, arg2, 8);
            break;
        case 0xA:
        case 0xE6:
            func_801130A8(arg0, arg2, 9);
            break;
        }
    } else if (arg1->f09 == 0x17) {
        if (arg1->f10 == 1) {
            func_801130A8(arg0, arg2, 2);
            arg0->f09 = 1;
            arg0->state = 0;
        }
    }
}

/* Sets fAD = 0xFF. When arg1 f09 is 0x17 it calls func_801130A8(arg0, arg2, n) with n from arg1
 * f10 (0xA for four values, 2 for four values, 0xB for 0x14 and 0x113). When arg1 f09 is 0x18
 * and f10 is 1 it calls func_801130A8(arg0, arg2, 1) and sets f09 = 2 and state = 0. */
void func_80112954(StgRec *arg0, StgRec *arg1, StgRec *arg2) {
    arg0->fAD = 0xFF;
    if (arg1->f09 == 0x17) {
        switch (arg1->f10) {
        case 0x32:
        case 0x46:
        case 0x8C:
        case 0xDC:
            func_801130A8(arg0, arg2, 0xA);
            break;
        case 0x3C:
        case 0x73:
        case 0xD2:
        case 0x102:
            func_801130A8(arg0, arg2, 2);
            break;
        case 0x14:
        case 0x113:
            func_801130A8(arg0, arg2, 0xB);
            break;
        }
    } else if (arg1->f09 == 0x18) {
        if (arg1->f10 == 1) {
            func_801130A8(arg0, arg2, 1);
            arg0->f09 = 2;
            arg0->state = 0;
        }
    }
}

/* Switch on state. At 0 it sets fAD = 0xFF and, by arg1 f10, calls func_801130A8(arg0, arg2, 8)
 * or (.., 1) for seven values each, and for 0x262 sets fAC = 2, calls it with 0xC and increments
 * state. At 1, when arg1 f09 is 0x1A and f10 is 1, it sets fAC = 3, calls func_801130A8(arg0,
 * arg2, 3) and sets f09 = 3 and state = 0. */
void func_80112AA0(StgRec *arg0, StgRec *arg1, StgRec *arg2) {
    switch (arg0->state) {
    case 0:
        arg0->fAD = 0xFF;
        switch (arg1->f10) {
        case 0x19F:
        case 0x172:
        case 0x122:
        case 0xE6:
        case 0xA0:
        case 0x7D:
        case 0x32:
            func_801130A8(arg0, arg2, 8);
            return;
        case 0x110:
        case 0x186:
        case 0x1D1:
        case 0x154:
        case 0x82:
        case 0xCA:
        case 0x6E:
            func_801130A8(arg0, arg2, 1);
            return;
        case 0x262:
            arg0->fAC = 2;
            func_801130A8(arg0, arg2, 0xC);
            arg0->state = (u8)(arg0->state + 1);
            return;
        }
        break;
    case 1:
        if ((arg1->f09 == 0x1A) && (arg1->f10 == 1)) {
            arg0->fAC = 3;
            func_801130A8(arg0, arg2, 3);
            arg0->f09 = 3;
            arg0->state = 0;
        }
        return;
    }
}

/* Switch on state. At 0, when fA7 is -1, it calls func_801130A8(arg0, arg2, 4) and increments
 * state. At 1, arg1 f09 0x1A with f10 0x1E calls func_801130A8(arg0, arg2, 0xD), and f09 0x1F
 * with f10 1 calls it with 2 and sets f09 = 4 and state = 0. */
void func_80112C98(StgRec *arg0, StgRec *arg1, StgRec *arg2) {
    switch (arg0->state) {
    case 0:
        if (arg0->fA7 == -1) {
            func_801130A8(arg0, arg2, 4);
            arg0->state++;
        }
        break;
    case 1:
        if (arg1->f09 == 0x1A && arg1->f10 == 0x1E) {
            func_801130A8(arg0, arg2, 0xD);
        } else if (arg1->f09 == 0x1F && arg1->f10 == 1) {
            func_801130A8(arg0, arg2, 2);
            arg0->f09 = 4;
            arg0->state = 0;
        }
        break;
    }
}

/* When arg1 f09 is 0x20 and f10 is 1, sets fAC = 6, clears the halfword at arg2 + 2, calls
 * func_801130A8(arg0, arg2, 2), sets arg2 f0B = 2, f09 = 5 and state = 0. */
void func_80112D7C(StgRec *arg0, StgRec *arg1, StgRec *arg2) {
    if (arg1->f09 == 0x20 && arg1->f10 == 1) {
        arg0->fAC = 6;
        *(u16 *)((u8 *)arg2 + 0x2) = 0; /* PS1-layout; matching: the combined f02/f03 halfword clear (separate named byte clears change twelve listing lines and grow the function from 116 to 120 bytes) */
        func_801130A8(arg0, arg2, 2);
        arg2->f0B = 2;
        arg0->f09 = 5;
        arg0->state = 0;
    }
}

/* Switch on state. At 0 it sets fAD = 0xFF and, by arg1 f10, calls func_801130A8(arg0, arg2,
 * 0x10) for 0xA and (.., 2) for 0x1E, and increments state for 0x3C. At 1, arg1 f09 0x20 with
 * f10 0x47 sets arg2 f0B = 0; f09 0x21 with f10 1 sets f158 = 0x01990199, the word at +0x15C =
 * 0x42100199, fAC = 6, fAD = 0xFF, clears the halfword at arg2 + 2, calls func_801130A8(arg0,
 * arg2, 5) and sets f09 = 6 and state = 0. */
#ifdef NON_MATCHING
void func_80112DF0(StgRec *arg0, StgRec *arg1, StgRec *arg2) {
    switch (arg0->state) {
    case 0:
        arg0->fAD = 0xFF;
        switch (arg1->f10) {
        case 0xA:
            func_801130A8(arg0, arg2, 0x10);
            break;
        case 0x1E:
            func_801130A8(arg0, arg2, 2);
            break;
        case 0x3C:
            arg0->state++;
            break;
        }
        break;
    case 1:
        if (arg1->f09 == 0x20 && arg1->f10 == 0x47) {
            arg2->f0B = 0;
        } else if (arg1->f09 == 0x21 && arg1->f10 == 1) {
            arg0->f158 = 0x01990199;
            /* device: cast word store at +0x15C, refused 2026-11-04 */
            *(u32 *)((u8 *)arg0 + 0x15C) = 0x42100199; /* PS1-layout: the word over f15C and f15E */
            arg0->fAC = 6;
            arg0->fAD = 0xFF;
            *(u16 *)((u8 *)arg2 + 0x2) = 0; /* PS1-layout */
            func_801130A8(arg0, arg2, 5);
            arg0->f09 = 6;
            arg0->state = 0;
        }
        break;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8010C530", func_80112DF0);
#endif

/* Switch on state. At 0, when arg1 f10 is 0x3F, it sets fAC = 7, clears the halfword at arg2 + 2
 * and increments state. At 1, when fA4 is 0xD, it sets fAC = 7, stores 0xD in that halfword and
 * increments state. At 2 it sets fAD = 0xFF and, by arg1 f10, calls func_801130A8 with 0xE
 * (0x50), 5 (0x7D) or 0xF (0x8C), and increments state for 0xA4. At 3, when arg1 f09 is 0x22 and
 * f10 is 1, it sets f09 = 7 and state = 0. */
void func_80112F48(StgRec *arg0, StgRec *arg1, StgRec *arg2) {
    switch (arg0->state) {
    case 0:
        if (arg1->f10 == 0x3F) {
            arg0->fAC = 7;
            *(u16 *)((u8 *)arg2 + 0x2) = 0; /* PS1-layout */
            arg0->state++;
        }
        break;
    case 1:
        if (arg0->fA4 == 0xD) {
            arg0->fAC = 7;
            *(u16 *)((u8 *)arg2 + 0x2) = 0xD; /* PS1-layout */
            arg0->state++;
        }
        break;
    case 2:
        arg0->fAD = 0xFF;
        switch (arg1->f10) {
        case 0x50:
            func_801130A8(arg0, arg2, 0xE);
            break;
        case 0x7D:
            func_801130A8(arg0, arg2, 5);
            break;
        case 0x8C:
            func_801130A8(arg0, arg2, 0xF);
            break;
        case 0xA4:
            arg0->state++;
            break;
        }
        break;
    case 3:
        if (arg1->f09 == 0x22 && arg1->f10 == 1) {
            arg0->f09 = 7;
            arg0->state = 0;
        }
        break;
    }
}

/* Empty handler; its arguments are unused and it makes no calls.
 * The owning object is unidentified. */
void func_801130A0(StgRec *unused, StgRec *unused1, StgRec *unused2) {}

/* Clears arg1 state and f08, stores -1 in its byte f09 and stores the word D_8013231C[arg2] at
 * +4. */
void func_801130A8(void *arg0, StgRec *arg1, s32 arg2) {
    arg1->state = 0;
    arg1->f08 = 0;
    *(s8 *)&arg1->f09 = -1;
    *(u32 *)((u8 *)arg1 + 0x4) = D_8013231C[arg2]; /* PS1-layout: a word over f04..f07 */
}

/* A scrolling-text cursor: the address of a byte string at +4, the byte last read at +8 and last used at +9, the index into the string at +0xA. */
void func_801130D0(StgRec *arg0, StgTextCur *arg1) {
    s8 idx = arg1->idx;
    s8 c = PS1_P(s8, arg1->str)[idx + 1];

    if (c != 0x7E) {
        if (c == 0x7F) {
            arg1->idx = 0;
        } else {
            arg1->idx = idx + 1;
        }
    }
    arg1->cur = PS1_P(u8, arg1->str)[arg1->idx];
    if ((s8)arg1->cur != arg1->prev) {
        func_8002D320(arg0->f88, 0x80007, func_8002D404((s8)arg1->cur, 0x2D, 0x3C, 5));
    }
    arg1->prev = arg1->cur;
}

/* Calls the entry [f08] of the table D_80132370[f03] with (rec, D_800C4C48, pointer to the group
 * at +0x4E0). */
void func_8011318C(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    PS1_FN(StgFnArgs, PS1_P(u32, D_80132370[arg0->f03])[arg0->f08])(arg0, D_800C4C48, (u8 *)arg0 + 0x4E0 /* PS1-layout */);
}

/* Steps on f09. At 0 it clears the byte at arg2 + 0x12, calls func_80114478(arg0, arg2, 0),
 * func_801144A0(arg0, arg2, 0) and func_80114610, and increments f09. At 1 it calls
 * func_801144A0 with 0x11 or 0 chosen by arg1 f09 and f10 (0x12C also increments f09), then
 * func_80114610. At 2, when arg1 f09 is 8, it re-initializes the record (f00 mask 0x02, f158,
 * the word at +0x15C, f15E, fAC = 0x10, f78, fAD), calls func_80114478(.., 1), func_801144A0(..,
 * 0) and func_801144C8, sets the byte at arg2 + 0x12 to 1, clears f09, state and f0B, increments
 * f08 and calls func_800322A8(rec, fAC, halfword at arg2 + 2). */
#ifdef NON_MATCHING
void func_801131DC(StgRec *arg0, void *r1, void *arg2) {
    StgRec *arg1 = (StgRec *)r1;
    s32 v;

    switch (arg0->f09) {
    case 0:
        *((u8 *)arg2 + 0x12) = 0; /* PS1-layout */
        func_80114478(arg0, arg2, 0);
        func_801144A0(arg0, arg2, 0);
        func_80114610((u8 *)arg0, arg2);
        arg0->f09 += 1;
        return;
    case 1:
        if (arg1->f09 == 1) {
            v = arg1->f10;
            if (v == 1) {
                func_801144A0(arg0, arg2, 0x11);
            } else if (v == 0x23) {
                func_801144A0(arg0, arg2, 0);
            }
        } else if (arg1->f09 == 2) {
            switch (arg1->f10) {
            case 0xE6:
            case 0x87:
            case 0x41:
                func_801144A0(arg0, arg2, 0);
                break;
            case 0xFF:
            case 0xD2:
            case 0x50:
            case 0x14:
                func_801144A0(arg0, arg2, 0x11);
                break;
            case 0x12C:
                func_801144A0(arg0, arg2, 0);
                arg0->f09 += 1;
                break;
            }
        }
        func_80114610((u8 *)arg0, arg2);
        return;
    case 2:
        if (arg1->f09 == 8) {
            arg0->f00 |= 2;
            func_8002F9C4((u8 *)arg0, NULL);
            arg0->f158 = 0x02000200;
            /* device: cast word store at +0x15C, refused 2026-11-04 */
            *(u32 *)((u8 *)arg0 + 0x15C) = 0x200; /* PS1-layout: a word over f15C and f15E */
            arg0->f15E = 0x4210;
            arg0->fAC = 0x10;
            arg0->f78 = 0;
            arg0->fAD = 0xFF;
            *(s16 *)((u8 *)arg2 + 0x2) = 0; /* PS1-layout */
            func_80114478(arg0, arg2, 1);
            func_801144A0(arg0, arg2, 0);
            func_801144C8((u8 *)arg0, arg2);
            *((u8 *)arg2 + 0x12) = 1; /* PS1-layout */
            arg0->f09 = 0;
            arg0->state = 0;
            arg0->f0B = 0;
            arg0->f08 += 1;
            func_800322A8((u8 *)arg0, (u8)arg0->fAC, *(s16 *)((u8 *)arg2 + 0x2) /* PS1-layout */);
        }
        return;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8010C530", func_801131DC);
#endif
