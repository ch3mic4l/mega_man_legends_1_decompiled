#include "common.h"
#include "ps1ptr.h"
#include "memmap.h"
#include "psyq/libcd.h"
#include "psyq/libgpu.h"
#include "psyq/libsnd.h"
#include "psyq/libgte.h"
#include "stgqueue.h"
#include "stgspawn.h"
#include "stgscroll.h"
#include "scene.h"
#include "cdqueue.h"
#include "gamehelpers.h"
#include "sndseq.h"
#include "actorhelpers.h"
#include "plwork.h"
#include "objhdr.h"
#include "stgreq_ids.h"
#include "ovl/titlectl.h"

extern u8 D_800C4C48[]; /* the record func_8001DDE4 sets up, 0x60+ bytes (PS1-layout); declared the same in game_80017618.c */
extern u8 D_800C4C49, D_800C4C51, D_800C4C52, D_800C4C53;
extern s32 D_800C4C54, D_800C4C58, D_800C4C5C, D_800C4C60, D_800C4C64, D_800C4CEC;

/* Unless the player's life (the halfword D_800B521E, Player_work + 0x6E; read through the record in place, this unit is -G0) is negative: starts a transition of mode `mode` on the record D_800C4C48 (byte 0 = 1, byte 1 = mode, the other fields cleared, a 16-word block cleared). */
void func_8001DDE4(s32 mode) {
    u8 *rec;
    s32 *clear_word;
    s32 i;

    if (((PL_WORK *)D_800B51B0)->life >= 0) {
        i = 15;
        rec = D_800C4C48;
        clear_word = (s32 *)(rec + 0x3C);
        *rec = 1;
        D_800C4C51 = 0;
        D_800C4C50 = 0;
        D_800C4C49 = mode;
        D_800C4C58 = 0;
        D_800C4C54 = 0;
        D_800C4C64 = 0;
        D_800C4C60 = 0;
        D_800C4C5C = 0;
        D_800C4C4C = 0;
        D_800C4C53 = 0;
        D_800C4C52 = 0;
        D_800C4CEC = 0;
        do {
            clear_word[9] = 0;
            i--;
            clear_word--;
        } while (i >= 0);
    }
}

extern s8 D_800C1B6A;
extern u16 D_800C0C2A;

/* Nonzero when the flag D_800C1B6A is set or the event D_800C4C49 + 0x380 is, and bit 3 of the pad word D_800C0C2A is held. */
s32 func_8001DE84(void) {
    if (D_800C1B6A != 0 || func_8001DA58(D_800C4C49 + 0x380) != 0) {
        if (D_800C0C2A & 8) {
            return 1;
        }
    }
    return 0;
}

/* Does nothing. It is the filler entry of many handler tables of the overlays, which call it as void(TitleCtl *) (the title
 * dispatch, 38 tables), void(StgRec *) (51) or void(s32 *) (6): the PS1 passes whatever a0 holds and nothing is read. One definition has
 * one type, so this one has the title one; on the PC the other two types call their own twins (func_8001DEDC_stg, func_8001DEDC_s32,
 * src/pc/runtime/fntwins.c), which PS1_FN picks by the call type, and tools/tablecheck.py knows them. */
void func_8001DEDC(TitleCtl *arg0) {
}

extern s32 D_800988E8;
extern s32 D_800ACDBC;

/* Clears the 32-word block that ends at D_800ACDBC (its last word), last word first. D_800ACDBC is one s32 as far as C
 * knows, so the cursor is a PS1 address, translated per store (a pointer before the scalar would be out of its bounds on the PC). */
void func_8001DEE4(void) {
    u32 p;
    s32 i;

    D_800988E8 = 0;
    i = 0x1F;
    p = PS1_A(&D_800ACDBC);
    do {
        *PS1_P(s32, p) = 0;
        i--;
        p -= 4;
    } while (i >= 0);
}

extern u32 D_800C4C6C[]; /* extent unknown; incomplete array preserves absolute addressing */
extern u32 D_800ACD40[]; /* extent unknown; incomplete array preserves absolute addressing */

/* Spawns every record of the spawn list `list` (word 0 = the count, word 1 = the address of its 0x14-byte records) with func_8001EAE8 and, for each, copies the slot's actor address (the record's
 * byte 0 picks the slot) from D_800C4C6C to D_800ACD40, clears bit 5 of the actor's byte 6 and flags the slot in the mask D_800988E8 (bit 31 - slot); the loop of func_8001DFEC.
 * Codegen: the dead store `zero = 0` in the loop test and the record address as a u32 sum are what give the registers (found by the permuter, then by hand); `i` is an s16 (an s32 gives 41 differing lines, 204 B instead of 220 B). */
void func_8001DF10(void *data) {
    u32 *list = data;
    s16 i; /* s16: an s32 gives 41 differing lines (see above); asm: `sll v0,s1,16; sra v0,v0,16` narrows the counter (s1/v0) that an addiu steps */
    u8 *rec;
    s32 slot;
    u32 word, addr;
    s32 zero;

    if (list[0] != 0) {
        i = 0;
        do {
            addr = i * 0x14 + list[1]; /* PS1-layout: 0x14-byte records */
            rec = PS1_P(u8, addr);
            slot = rec[0]; /* PS1-layout */
            func_8001EAE8(rec);
            i++;
            word = D_800ACD40[slot] = D_800C4C6C[slot];
            PS1_P(u8, word)[6] &= 0xDF;
            D_800988E8 |= (1U << 31) >> slot;
        } while ((u32)i < list[zero = 0]);
    }
}

/* Spawns spawn record `idx` of the list `list` (the address of its 0x14-byte records is the word +4) with func_8001EAE8, flags its table slot in the mask D_800988E8 (bit 31 - slot) and
 * copies the slot's actor address from D_800C4C6C to D_800ACD40. */
void func_8001DFEC(u32 *list, s32 idx) {
    u8 *recs = PS1_P(u8, list[1]);
    s32 slot = (recs + idx * 0x14)[0]; /* PS1-layout: 0x14-byte records */
    u32 word;

    func_8001EAE8(recs + idx * 0x14);
    word = D_800C4C6C[slot];
    D_800988E8 |= (1U << 31) >> slot;
    D_800ACD40[slot] = word;
}

/* Walks the mask D_800988E8 (bit 31 - slot; func_8001DFEC sets them) from slot 0 up while it is not empty: for a flagged slot, the actor D_800ACD40[slot] is set to
 * state 2 (byte 8) and its handler is called, picked from the scratchpad tables 0x58 / 0x5C (by the bytes +2 and +4), 0x60 and 0x6C (by +2) for the classes 0x20, 0x40,
 * 0x60 and 0xE0 of its animation set (byte +1); class 0x20 with byte +2 = 0x10 is released with func_80031824 instead. The slot's bit is cleared after. */
void func_8001E068(void) {
    s32 slot = 0;

    if (D_800988E8 != 0) {
        do {
            if (D_800988E8 & ((1U << 31) >> slot)) {
                ObjHdr *o = PS1_P(ObjHdr, D_800ACD40[slot]);
                u8 *rec = (u8 *)o; /* PS1-layout: the bytes +1 and +8 of the actor */
                s32 class = func_8002FE74(rec[1]); /* PS1-layout */

                switch (class) {
                case 0x40:
                    rec[8] = 2; /* PS1-layout */
                    PS1_FN(ObjCall, PS1_P(u32, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)))[o->kind])[o->sub])(o);
                    break;
                case 0x20:
                    if (o->kind != 0x10) {
                        rec[8] = 2; /* PS1-layout */
                        PS1_FN(ObjCall, PS1_P(u32, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)))[o->kind])[o->sub])(o);
                    } else {
                        func_80031824(rec);
                    }
                    break;
                case 0x60:
                    rec[8] = 2; /* PS1-layout */
                    PS1_FN(ObjCall, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)))[o->kind])(o);
                    break;
                case 0xE0:
                    rec[8] = 2; /* PS1-layout */
                    PS1_FN(ObjCall, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)))[o->kind])(o);
                    break;
                }
                D_800988E8 &= ~((1U << 31) >> slot);
            }
            slot++;
        } while (D_800988E8 != 0);
    }
}

/* The body of func_8001E068's loop for the single slot `slot`: if the slot's bit is set in the mask D_800988E8, the actor D_800ACD40[slot] is dispatched on its animation-set class
 * (the same tables and the same release of class 0x20 with byte +2 = 0x10 as there) and the bit is cleared. */
void func_8001E20C(s32 arg0) {
    s8 slot = arg0; /* the asm narrows the argument to a byte (sll/sra 24) */
    if (D_800988E8 & ((1U << 31) >> slot)) {
        ObjHdr *o = PS1_P(ObjHdr, D_800ACD40[slot]);
        u8 *rec = (u8 *)o; /* PS1-layout: the bytes +1 and +8 of the actor */

        switch (func_8002FE74(rec[1])) { /* PS1-layout */
        case 0x40:
            rec[8] = 2; /* PS1-layout */
            PS1_FN(ObjCall, PS1_P(u32, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)))[o->kind])[o->sub])(o);
            break;
        case 0x20:
            if (o->kind != 0x10) {
                rec[8] = 2; /* PS1-layout */
                PS1_FN(ObjCall, PS1_P(u32, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)))[o->kind])[o->sub])(o);
            } else {
                func_80031824(rec);
            }
            break;
        case 0x60:
            rec[8] = 2; /* PS1-layout */
            PS1_FN(ObjCall, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)))[o->kind])(o);
            break;
        case 0xE0:
            rec[8] = 2; /* PS1-layout */
            PS1_FN(ObjCall, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)))[o->kind])(o);
            break;
        }
        D_800988E8 &= ~((1U << 31) >> slot);
    }
}

/* Sets scene flag `which` and clears the other flags 0x2E0..0x2EB. */
void func_8001E390(u32 which) {
    u32 n;

    for (n = 0x2E0; n < 0x2EC; n++) {
        if (which == n) {
            func_8001DA8C(n);
        } else {
            func_8001DCD0(n);
        }
    }
}

extern u16 D_800891B4[]; /* extent unknown; incomplete array preserves absolute addressing */
extern u16 D_800C1B70[]; /* the fade level; extent unknown, an incomplete array keeps absolute addressing */
void func_800179FC(void);

/* Adds the table step D_800891B4[which] to the fade level halfword D_800C1B70 (clamped to 0..0xFF) and redraws the darkened palette. */
void func_8001E3F0(s32 which) {
    s32 lvl = D_800C1B70[0] + D_800891B4[(s16)which];

    D_800C1B70[0] = lvl;
    if ((s16)lvl < 0) {
        D_800C1B70[0] = 0;
    } else if ((s16)lvl >= 0x100) {
        D_800C1B70[0] = 0xFF;
    }
    func_800179FC();
}

/* Sets (`set` nonzero) or clears scene flag slot + 0x7E0, and sets (`set` and `set_both` both nonzero) or clears scene flag slot + 0x7C0. */
void func_8001E460(s32 slot, s32 set, s32 set_both) {
    if (set != 0) {
        func_8001DA8C(slot + 0x7E0);
        if (set_both != 0) {
            func_8001DA8C(slot + 0x7C0);
            return;
        }
    } else {
        func_8001DCD0(slot + 0x7E0);
    }
    func_8001DCD0(slot + 0x7C0);
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by pc_functest (src/pc/functest/func_8001E4C4.c). The match attempt (and 5 min of the
 * permuter) stopped at 6 differing lines: the counter is in s2 and the second pointer in s1, where the original has them the other way round. Applies
 * the eight pairs of bytes (a, b) of two tables to func_8001E460 (a, b & 1, (b >> 1) & 1) for b != 0xFF, up to the first zero byte of the first table. */
void func_8001E4C4(u8 *arg0, u8 *arg1) {
    s32 i = 0;

    do {
        u8 a = *arg0;
        u8 b;

        if (a == 0) {
            return;
        }
        b = *arg1;
        if (b != 0xFF) {
            func_8001E460(a, b & 1, (b >> 1) & 1);
        }
        arg1++;
        i++;
        arg0++;
    } while (i < 8);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001DDE4", func_8001E4C4);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. */
extern u8 D_800BC730[], D_800BC733, D_800BC739; /* D_800BC730: an object record (PS1-layout) */
extern u32 D_800C4C6C[];
extern s32 D_800BC740, D_800BC748, D_800BC7D0, D_800BC7D4, D_800BC7D8, D_800BC7E0, D_800BC7E4, D_800BC7E8;
void func_80038324(s32 *arg0, s32 arg1, s32 arg2, s32 arg3);
void func_800384A4(s32 *arg0, s32 *arg1, s32 arg2, void *arg3);

/* Works out the camera's position (arg a) and the object's (arg b), each as 16.16 sums shifted down: a is the current vector plus its
 * offset, or, while D_800BC733 is set, the target object's position (the table D_800C4C6C, indexed by D_800BC739) plus the offset, which
 * is stored back as the current vector. Then calls func_80038324 (object byte +8 zero) or func_800384A4. */
void func_8001E550(void) {
    s32 a[4]; /* a VECTOR: the callees copy/read four words (func_80038324, func_80037FB4's vec[3]) */
    s32 b[3];
    s32 z, c;
    u8 *obj = D_800BC730;

    /* The original leaves this fourth stack word uninitialised, so a[3] reaches D_800A39A0 / D_80098678[3] with whatever the stack held;
     * zero here is a deliberate value, and the boot RAM compare may see that word differ. */
    a[3] = 0;

    if (D_800BC733 == 0) {
        s32 x = D_800BC740 + D_800BC7D0;
        s32 y = D_800BC744[0] + D_800BC7D4;

        a[0] = x >> 16;
        a[1] = y >> 16;
        z = D_800BC748 + D_800BC7D8;
    } else {
        u8 *t = PS1_P(u8, D_800C4C6C[D_800BC739]);

        D_800BC740 = *(s32 *)(t + 0x1C) + D_800BC7E0; /* PS1-layout */
        D_800BC744[0] = *(s32 *)(t + 0x20) + D_800BC7E4;
        a[0] = D_800BC740 >> 16;
        a[1] = D_800BC744[0] >> 16;
        z = *(s32 *)(t + 0x24) + D_800BC7E8;
        D_800BC748 = z;
    }
    a[2] = z >> 16;
    if (obj[8] == 0) {
        func_80038324(a, *(s16 *)(obj + 0x4A), *(s16 *)(obj + 0x42), *(s16 *)(obj + 0x46)); /* PS1-layout */
        return;
    }
    b[0] = (*(s32 *)(obj + 0x70) + *(s32 *)(obj + 0xA0)) >> 16;
    b[1] = (*(s32 *)(obj + 0x74) + *(s32 *)(obj + 0xA4)) >> 16;
    c = *(s32 *)(obj + 0xA8);
    b[2] = (*(s32 *)(obj + 0x78) + c) >> 16;
    func_800384A4(a, b, c, obj);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001DDE4", func_8001E550);
#endif

extern u8 D_800A395C[]; /* [] as in game_800485E4.c (one declaration per global) */
extern u8 D_800BC738;
extern s32 D_800A39A0, D_800A39A4, D_800A39A8, D_800A396C, D_800A3968, D_800A3964;
extern s32 D_800BC7D0, D_800BC7D4, D_800BC7D8, D_800BC748, D_800BC750, D_800BC754, D_800BC758, D_800BC770, D_800BC774, D_800BC778;
extern s32 D_800BC740, D_800BC780, D_800BC784, D_800BC788, D_800BC7B0, D_800BC7B4, D_800BC7B8;
void func_800398E0(s32 arg0);

/* Starts the scene's camera move to the target (arg0, arg1, arg2) (each a 16.16 value from a halfword): mode 3, clears the two three-word
 * rate groups and the flag, copies the current vector D_800A39A0.. and the three angles (low 12 bits) to the move's start values and calls
 * func_800398E0(0). Matching form (farm permuter, m7-farmperm4): the first target word is stored before the mode byte, and the third angle
 * is masked into `ang2` ahead of the last clear (the original schedules those loads and stores so); without the two moves it is 2 differing lines (23 in the first spelling). */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with a comment that justifies the code by the compiler's output (D10) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_8001E6C0(s32 arg0, s32 arg1, s32 arg2) {
    s32 x, y, a, ang2;

    D_800BC7D0 = (u32)arg0 << 16;
    D_800A395C[0] = 3;
    x = D_800A39A0;
    y = D_800A39A4;
    a = D_800A396C;
    D_800BC7D4 = (u32)arg1 << 16;
    D_800BC7D8 = (u32)arg2 << 16;
    D_800BC758 = 0;
    D_800BC754 = 0;
    D_800BC750 = 0;
    D_800BC788 = 0;
    D_800BC784 = 0;
    D_800BC780 = 0;
    D_800BC7B8 = 0;
    D_800BC7B4 = 0;
    ang2 = D_800A3964 & 0xFFF;
    D_800BC7B0 = 0;
    D_800BC738 = 0;
    D_800BC740 = (u32)x << 16;
    D_800BC744[0] = (u32)y << 16;
    D_800BC748 = D_800A39A8 << 16;
    D_800BC770 = (D_800A3968 & 0xFFF) << 16;
    D_800BC774 = (a & 0xFFF) << 16;
    D_800BC778 = (u32)ang2 << 16;
    func_800398E0(0);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001DDE4", func_8001E6C0);
#endif

extern s32 D_800BC740;
extern s32 D_800BC748;

/* Stores x, y and z as the 16.16 fixed-point triple at D_800BC740 / D_800BC744 / D_800BC748. */
void func_8001E7E4(s32 x, s32 y, s32 z) {
    D_800BC740 = x << 16;
    D_800BC744[0] = y << 16;
    D_800BC748 = z << 16;
}

extern s32 D_800BC770;
extern s32 D_800BC774;
extern s32 D_800BC778;

/* Stores x, y and z as the 16.16 fixed-point triple at D_800BC770 / D_800BC774 / D_800BC778. */
void func_8001E810(s32 x, s32 y, s32 z) {
    D_800BC770 = x << 16;
    D_800BC774 = y << 16;
    D_800BC778 = z << 16;
}

extern s32 D_800891F0[]; /* the four base angles, 0x800 = half a turn */

/* The heading of the vector (x1 - x0, z1 - z0) (halfword positions) as a 12-bit angle (0x1000 a full turn): the quadrant s (bit 1 dx < 0, bit 0 dz < 0) picks the base
 * angle from the table, catan of |dz| / |dx| (4.12) is added or taken off; dx == 0 gives 0x800 or -0x800 by the sign of dz. */
s32 func_8001E83C(s32 x0, s32 z0, s32 x1, s32 z1) {
    s32 dx = (s16)x1 - (s16)x0;
    s32 dz = (s16)z1 - (s16)z0;
    s32 num = dz << 12;
    s32 q = 0;

    if (dx < 0) {
        dx = -dx;
        q = 2;
    }
    if (num < 0) {
        num = -num;
        q++;
    }
    if (dx == 0) {
        return (1 - q) << 11;
    }
    if (q == 0 || q == 3) {
        return D_800891F0[q] - catan(num / dx);
    }
    return catan(num / dx) + D_800891F0[q];
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand, by make nonmatching-check and by the native test src/pc/functest/func_8001E968.c
 * (pc_functest); the title-rung RAM compare (M7) is pending. Not matched: 20 differing lines (score 108; m7-swfix25, docs/hard-m7-swfix25.md;
 * 48 before): the asm keeps d in s0 and the result in s1, here the other way round; the rest (class 0xE0's own copy of the live marking, the
 * result 0 until an actor is filled) is the asm's. */
u8 *func_80031418(void);
u8 *func_80031498(void);
u8 *func_80031518(void);
u8 *func_80031734(void);

/* Allocates an actor of class c (0x20, 0x40, 0x60 or 0xE0; anything else gives 0) from its pool, marks it live (byte +0 = 1, byte +2 = b, flag
 * 0x20 of +6) and fills it from the spawn extra block d: the classes 0x20/0x40/0x60 take the word +0 to +0x14, the halfwords +4 and +6 to +0x18
 * and +0x56, clear +0x54 and +0x58 and make the 16.16 position +0x1C/+0x20/+0x24 from the halfwords +0, +2 and +4; class 0xE0 copies the two
 * words to +0x38 and +0x3C. The actor's address goes to the slot a of the table D_800C4C6C. Returns the actor (0 if the pool is full). */
u8 *func_8001E968(s32 a, s32 b, s32 c, u8 *d) {
    u8 *act = 0;
    u8 *p;
    u16 h4;

    switch (c) {
    case 0x20:
        p = func_80031418();
        break;
    case 0x40:
        p = func_80031498();
        break;
    case 0xE0:
        p = func_80031734();
        if (p != 0) {
            /* PS1-layout: the actor's bytes +0, +2, +6 and words +0x38, +0x3C; the block's words +0, +4 */
            p[0] = 1;
            p[2] = b;
            p[6] |= 0x20;
            *(s32 *)(p + 0x38) = *(s32 *)d;
            *(s32 *)(p + 0x3C) = *(s32 *)(d + 4);
            act = p;
            D_800C4C6C[a] = PS1_A(act);
        }
        return act;
    case 0x60:
        p = func_80031518();
        break;
    default:
        return act;
    }
    if (p != 0) {
        /* PS1-layout: the actor's bytes +0, +2, +6, word +0x14, halfwords +0x18, +0x54, +0x56, +0x58 and words +0x1C, +0x20, +0x24; the block's word +0
         * and halfwords +0, +2, +4, +6 */
        p[0] = 1;
        p[2] = b;
        p[6] |= 0x20;
        *(s32 *)(p + 0x14) = *(s32 *)d;
        h4 = *(u16 *)(d + 4); /* read before the zero stores, as the asm (d can be act + 0x50 / + 0x54) */
        *(s16 *)(p + 0x54) = 0;
        *(s16 *)(p + 0x58) = 0;
        *(u16 *)(p + 0x18) = h4;
        *(u16 *)(p + 0x56) = *(u16 *)(d + 6);
        *(s32 *)(p + 0x1C) = (u32)(s32)*(s16 *)d << 16;
        *(s32 *)(p + 0x20) = (u32)(s32)*(s16 *)(d + 2) << 16;
        *(s32 *)(p + 0x24) = (u32)(s32)*(s16 *)(d + 4) << 16;
        act = p;
        D_800C4C6C[a] = PS1_A(act);
    }
    return act;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8001DDE4", func_8001E968);
#endif

u8 *func_8001E968(s32 a, s32 b, s32 c, u8 *d);

/* Spawns an actor from a spawn record (kind +0, +1, class +3, extra block +0xC). For classes 0x20, 0x40, 0x60 and 0xE0 the new
 * actor also gets bytes +3 and +4 from the record's +4 and +2 and the word at +0xC from its +8. Returns the actor (0 if none). */
u8 *func_8001EAE8(u8 *arg0) {
    u8 *act;
    s32 cls;

    act = func_8001E968(arg0[0], arg0[1], arg0[3], arg0 + 0xC); /* PS1-layout */
    if (act == 0) {
        return 0;
    }
    cls = arg0[3];
    switch (cls) {
    case 0x20:
    case 0x40:
    case 0x60:
    case 0xE0:
        act[3] = arg0[4];
        act[4] = arg0[2];
        *(s32 *)(act + 0xC) = *(s32 *)(arg0 + 8);
        break;
    }
    return act;
}

/* Spawns the spawn record `rec` with func_8001EAE8, clears bit 5 of the new actor's byte 6 and restores the table slot of D_800C4C6C that the spawn overwrote (the slot is the record's byte 0).
 * Returns the actor. The overlays declare it void. */
u8 *func_8001EB98(u8 *rec) {
    u32 saved = D_800C4C6C[*rec];
    u8 *actor = func_8001EAE8(rec);

    actor[6] &= 0xDF; /* PS1-layout */
    D_800C4C6C[*rec] = saved;
    return actor;
}

extern u8 D_800BC730[]; /* the camera object (PS1-layout); declared the same in func_8001E550's FUNCTIONAL block */
extern u32 D_800BC7F0[]; /* one word, the address of a word that is -1 while the script is stopped; extent unknown, an incomplete array keeps absolute addressing in the -G32 files */
void func_8003697C(void);
void Fog_second_setup(void);
void Fog_third_setup(void);

#define OW(o) (*(s32 *)(obj + (o)))
#define SCENE_W(o) (*(u32 *)(scene + (o)))
/* Loads a 3-word vector command (after its head word) into the object's words at a, b and c and steps the script past it. */
#define SCRIPT PS1_P(u32, *(u32 *)(obj + 0xC0))
#define LOAD_VEC(a, b, c)         \
    OW(a) = SCRIPT[1];            \
    OW(b) = SCRIPT[2];            \
    OW(c) = SCRIPT[3];            \
    *(u32 *)(obj + 0xC0) += 0x10

/* The camera script player for the object D_800BC730 (PS1-layout; the script pointer is the PS1 address in its word at +0xC0), unless the
 * word D_800BC7F0 points to is -1: runs commands until one blocks. A command is a word whose top byte is the opcode: 0 waits until the scene
 * record's frame word (+0x14) reaches the low 24 bits (an unlisted opcode does nothing and is read again, as in the original); 1 and 2 wait for the scene's bytes +8 / +9 (operand byte) and
 * words +0x18 / +0x1C (operand halfword); 3 and 4 set the object byte +8, 5 and 6 its byte +3; 0x10..0x16 load a 16-byte vector command into
 * the object's position, rate or camera words (0x10 and 0x14 also set byte +3, 0x14 its byte +9); 0x20..0x22 call the fog set-ups; 0xFF stops. Then
 * the three position vectors (+0x10, +0x40, +0x70) are advanced by their rates (+0x20, +0x50, +0x80).
 * MATCHING (m7-lane6big2): the scene record is held in a pointer local, every read of the script goes through the object's word (the asm
 * reloads it after each store: case 0, 0x14 and the vector loads), and case 0 comes first (the asm's block order). Equivalence test (kept
 * from the FUNCTIONAL stage): src/pc/functest/func_8001EC0C.c. */
void func_8001EC0C(void) {
    u8 *scene = D_800C4C48;
    u8 *obj = D_800BC730;
    s32 done;

    if (PS1_P(s32, D_800BC7F0[0])[0] != -1) {
        done = 0;
        do {
            u32 w = SCRIPT[0];

            switch (w >> 24) {
            case 0:
                if (SCENE_W(0x14) >= (SCRIPT[0] & ((1u << 24) - 1))) { /* a 24-bit frame count, not a tag address */
                    *(u32 *)(obj + 0xC0) += 4;
                } else {
                    done = 1;
                }
                break;
            case 1:
                if (scene[8] == ((w & 0xFF0000) >> 16) && SCENE_W(0x18) == (w & 0xFFFF)) {
                    *(u32 *)(obj + 0xC0) += 4;
                } else {
                    done = 1;
                }
                break;
            case 2:
                if (scene[9] == ((w & 0xFF0000) >> 16) && SCENE_W(0x1C) == (w & 0xFFFF)) {
                    *(u32 *)(obj + 0xC0) += 4;
                } else {
                    done = 1;
                }
                break;
            case 3:
                obj[8] = 0;
                *(u32 *)(obj + 0xC0) += 4;
                break;
            case 4:
                obj[8] = 1;
                *(u32 *)(obj + 0xC0) += 4;
                break;
            case 5:
                obj[3] = 0;
                *(u32 *)(obj + 0xC0) += 4;
                break;
            case 6:
                obj[3] = 1;
                *(u32 *)(obj + 0xC0) += 4;
                break;
            case 0x10:
                obj[3] = 0;
                LOAD_VEC(0x10, 0x14, 0x18);
                break;
            case 0x11:
                LOAD_VEC(0x40, 0x44, 0x48);
                break;
            case 0x12:
                LOAD_VEC(0x20, 0x24, 0x28);
                break;
            case 0x13:
                LOAD_VEC(0x50, 0x54, 0x58);
                break;
            case 0x14:
                obj[3] = 1;
                obj[9] = (SCRIPT[0] & 0xFF0000) >> 16;
                LOAD_VEC(0xB0, 0xB4, 0xB8);
                break;
            case 0x15:
                LOAD_VEC(0x70, 0x74, 0x78);
                break;
            case 0x16:
                LOAD_VEC(0x80, 0x84, 0x88);
                break;
            case 0x20:
                func_8003697C();
                *(u32 *)(obj + 0xC0) += 4;
                break;
            case 0x21:
                Fog_second_setup();
                *(u32 *)(obj + 0xC0) += 4;
                break;
            case 0x22:
                Fog_third_setup();
                *(u32 *)(obj + 0xC0) += 4;
                break;
            case 0xFF:
                done = 1;
                break;
            default:
                break; /* an unlisted opcode neither advances nor stops: the original spins on it */
            }
        } while (done == 0);
    }
    OW(0x10) += OW(0x20);
    OW(0x14) += OW(0x24);
    OW(0x18) += OW(0x28);
    OW(0x40) += OW(0x50);
    OW(0x44) += OW(0x54);
    OW(0x48) += OW(0x58);
    OW(0x70) += OW(0x80);
    OW(0x74) += OW(0x84);
    OW(0x78) += OW(0x88);
}
#undef OW
#undef SCENE_W
#undef LOAD_VEC
#undef SCRIPT

/* One step of the scene script player: bumps the four frame counters, and when the current record's frame (the halfword at +2, -1 ends the
 * script) is reached steps to the next 8-byte record, resetting the counters for a new first byte (+8) or second byte (+9) of it. D_800C4CEC
 * holds the address of the current record. */
void func_8001F070(void) {
    u8 *cur = PS1_P(u8, D_800C4CEC);
    s32 n;
    u8 b;

    D_800C4C5C++;
    D_800C4C60++;
    D_800C4C64++;
    n = ++D_800C4C58;
    if (*(s16 *)(cur + 2) != -1 && *(s16 *)(cur + 2) == n) { /* PS1-layout */
        D_800C4CEC = PS1_A(cur + 8);
        if (D_800C4C50 != cur[8]) {
            D_800C4C60 = 0;
            D_800C4C64 = 0;
        }
        D_800C4C50 = cur[8];
        if (D_800C4C51 != cur[9]) {
            D_800C4C64 = 0;
        }
        b = cur[9];
        D_800C4C58 = 0;
        D_800C4C51 = b;
    }
}

/* The advance of func_8001F070 without its counter test: steps D_800C4CEC to the record 8 bytes on, resets the counters D_800C4C60/D_800C4C64 when the byte at +0x08 (D_800C4C50)
 * changes and D_800C4C64 when the byte at +0x09 (D_800C4C51) changes, and clears D_800C4C58. */
void func_8001F158(void) {
    u8 *cur = PS1_P(u8, D_800C4CEC);
    u8 b;

    D_800C4CEC = PS1_A(cur + 8); /* PS1-layout: the 8-byte script records, the bytes at +0x08/+0x09 of the next one */
    if (D_800C4C50 != cur[8]) {
        D_800C4C60 = 0;
        D_800C4C64 = 0;
    }
    D_800C4C50 = cur[8];
    if (D_800C4C51 != cur[9]) {
        D_800C4C64 = 0;
    }
    b = cur[9];
    D_800C4C58 = 0;
    D_800C4C51 = b;
}

/* Clears the scene record's counters and the two bytes at +0x08/+0x09 (D_800C4C50/D_800C4C51). */
void func_8001F1DC(void) {
    D_800C4C58 = 0;
    D_800C4C60 = 0;
    D_800C4C64 = 0;
    D_800C4C50 = 0;
    D_800C4C51 = 0;
}

extern u32 D_800BC7F0[]; /* one word, the address of a word that is -1 while the script is stopped; extent unknown, an incomplete array keeps absolute addressing in the -G32 files */

/* Starts a scene script: D_800BC7F0 is the address `stop_word` (the word that is -1 while the script is stopped), D_800C4CEC the address of the current
 * 8-byte record `records` (the script's first record, which func_8001F070 / func_8001F158 then step through), and the bytes at +0x00/+0x01 of that first
 * record are taken over into D_800C4C50/D_800C4C51 (the byte pair the stage triggers compare with, scene.h). Called by the overlays that run a camera or
 * scene script (st15, st1b, st1e). */
void func_8001F20C(u8 *records, u8 *stop_word) {
    D_800BC7F0[0] = PS1_A(stop_word);
    D_800C4CEC = PS1_A(records);
    /* PS1-layout: the bytes +0x00 and +0x01 of the first record */
    D_800C4C50 = records[0];
    D_800C4C51 = records[1];
}
