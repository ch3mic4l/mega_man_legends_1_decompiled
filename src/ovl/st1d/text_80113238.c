#include "common.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "scene.h"
#include "objhdr.h"
#include "psyq/libc.h"
#include "plwork.h"
#include "ovl/stganim.h"
#include "stgmove.h"
#include "actorhelpers.h"
#include "ovl/st1d_decls.h"
#include "mojislot.h"
s32 func_80042238(u8 *);
void func_80063BC8(s32, s32, s32, s32);
void func_8011309C(StgRec *);
s32 func_80113ACC(StgRec *);
s32 func_80113B18(StgRec *);

/* The state handler of an interactive stage object in st1d (PS1-layout: the group flags are the halfword at +0x308), state byte +8: 0 runs func_8011309C and goes on; 1 picks
 * animation 0, or animation 2 (speed 0x10) with group flag 2 set, by func_80113ACC; 2 waits until the player is bound to the record (PL_WORK f184) and func_80113B18 answers
 * nonzero; 3 takes the player (func_80042238, his state 3, animation 0x30, func_8002EE90(0x3FE, 1)) and marks the record; 5 and 8 play animations 1 and 2 with sounds 0x103 and 0x104
 * until the group flag 2 comes up; 7 acts by the signed bytes +0xD, +0xE and +0xC (func_80063BC8, func_8005C150, scene flag 0x400 + byte +0xC); 6 and 9 step the animation,
 * moving on when the signed byte +0xA7 goes negative; 10 releases the player and clears group flag 2, back to state 1. Every state ends with func_80051B68 and the
 * effect func_800341BC (0x28) with the group's word at +0x320, cleared afterwards. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C matches byte for byte only through a device: `next` carries the f08 read across the f00/f06 stores (the 2026-11-02
 * carry-temp ruling) (m7-retry1a review); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 106d5c4cd is the
 * equivalence proof (no functest). */
void func_80113238(StgRec *arg0) {
    PL_WORK *pl;
    u8 next; /* matching form: the state byte read first, stored last (the plain increment after the two flag stores schedules differently) */
    u8 *grp = (u8 *)arg0 + 0x308; /* PS1-layout: the group record at +0x308 */

    pl = (PL_WORK *)D_800B51B0;
    switch (arg0->f08) {
    case 0:
        func_8011309C(arg0);
        arg0->f08 = arg0->f08 + 1;
        /* fallthrough */
    case 1:
        if (func_80113ACC(arg0) & 0xFF) { /* matching form: the low-byte mask of the return value; plain != 0 tests (here and at the two sites below) change the code and shrink the function from 1080 to 1068 bytes */
            func_800322A8((u8 *)arg0, 0, 0);
        } else {
            func_800322A8((u8 *)arg0, 2, 0x10);
            *(u16 *)grp = *(u16 *)grp | 2;
        }
        arg0->f08 = arg0->f08 + 1;
        /* fallthrough */
    case 2:
        if (pl->f184 != PS1_A(arg0)) {
            break;
        }
        if (func_80113B18(arg0) & 0xFF) { /* matching form: low-byte mask, as above */
            arg0->f08 = arg0->f08 + 1;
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
            next = arg0->f08 + 1;
            arg0->f00 = arg0->f00 | 1;
            arg0->f06 = arg0->f06 | 1;
            arg0->f08 = next;
        }
        break;
    case 4:
        arg0->f08 = arg0->f08 + 1;
        break;
    case 5:
        if (!(*(u16 *)grp & 2)) {
            func_800322A8((u8 *)arg0, 1, 0);
            func_8001A050(0x103, &arg0->pos);
        } else {
            arg0->f08 = arg0->f08 + 1;
        }
        arg0->f08 = arg0->f08 + 1;
        break;
    case 7:
        if (func_80113ACC(arg0) & 0xFF) { /* matching form: low-byte mask, as above */
            s8 v = arg0->f0D; /* matching form: a signed byte local (an s32 local compiles to different registers) */

            if (v == 0) {
                func_80063BC8(PS1_A(&arg0->pos), 2, 0, (s8)arg0->f0E);
            } else if (v == 1) {
                func_80063BC8(PS1_A(&arg0->pos), 2, 0, 0);
            } else if (v & 0x80) {
                s32 n = ((u32)(v & 0x7F) << 8) | arg0->f0E;
                s32 scaled = n * 10; /* matching form: a separate local keeps the compiler from folding (n * 10) / 10 to n */

                func_8005C150(2, 1, scaled / 10, 0);
                func_8001DA8C((s8)arg0->f0C + 0x400);
            } else if ((s8)arg0->f0E == -1) {
                func_8005C150(2, 2, 0, 0);
            } else {
                s32 c = (s8)arg0->f0C;

                if (c == 0x40 || c == 0x42) {
                    func_80063BC8(PS1_A(&arg0->pos), 2, 0, 0xC);
                } else {
                    func_8005C150(2, 0, arg0->f0E, 0);
                }
                func_8001DA8C((s8)arg0->f0C + 0x400);
                pl->f448 = 0x35;
            }
        } else {
            func_8005C150(2, 2, 0, 0);
        }
        arg0->f08 = arg0->f08 + 1;
        break;
    case 8:
        if (D_80098A58 & 0x08000000) {
            break;
        }
        if (!(*(u16 *)grp & 2)) {
            func_800322A8((u8 *)arg0, 2, 0);
            func_8001A050(0x104, &arg0->pos);
        } else {
            arg0->f08 = arg0->f08 + 1;
        }
        arg0->f08 = arg0->f08 + 1;
        break;
    case 6:
    case 9:
        if (arg0->fA7 < 0) {
            arg0->f08 = arg0->f08 + 1;
        }
        func_80032488(arg0);
        break;
    case 10:
        func_8002EE90(0x3FE, 2);
        func_80042314((u8 *)pl);
        pl->f184 = 0;
        pl->f00 = pl->f00 | 2;
        *(u16 *)grp = *(u16 *)grp & 0xFFFD;
        arg0->f08 = 1;
        break;
    }
    func_80051B68((u8 *)arg0, 1, 0, 0);
    func_800341BC((u8 *)&arg0->pos, 0x28, 0, 0x8000, arg0->f01, grp + 0x18 /* PS1-layout */, 0x04000000, 0, 0x80);
    *(u32 *)(grp + 0x18) = 0; /* PS1-layout: the word +0x320 */
}
#else
INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_80113238", func_80113238);
#endif

/* PS1-layout: the sub-record at +0x308 supplies the halfword at +0x16 and the word at +0x4 to a call and takes a zero word at
 * +0x18; the handler D_801155CC[byte +0x8] runs on the record, and the halfword at +0x308 is set or cleared by bit 0. */
void func_80113670(StgRec *h) {
    u8 *record_bytes = (u8 *)h;
    u8 *subrecord_bytes;

    ((StgRec *)record_bytes)->fAD = ((StgRec *)record_bytes)->fAC;
    subrecord_bytes = record_bytes + 0x308; /* PS1-layout: an untyped sub-record at +0x308 reached through a byte pointer (record_bytes is a u8 * parameter) */
    ((StgRec *)record_bytes)->f15E = 0x4210;
    if (((StgRec *)record_bytes)->f08 != 0) {
        if (func_8003648C(&record_bytes[0x328], record_bytes) != 0) { /* PS1-layout: the address of f328 passed to func_8003648C as a byte pointer */
            ((StgRec *)record_bytes)->f308 = ((StgRec *)record_bytes)->f308 | 1;
        } else {
            ((StgRec *)record_bytes)->f308 = ((StgRec *)record_bytes)->f308 & 0xFFFE;
        }
    }
    PS1_FN(StgFn, D_801155CC[((StgRec *)record_bytes)->f08])((StgRec *)record_bytes);
    if (((StgRec *)record_bytes)->f08 == 0) {
        func_80051B68(record_bytes, 1, -1, 0x01000000);
    } else {
        func_800341BC(&subrecord_bytes[8] /* PS1-layout: an untyped sub-record at +0x308 reached through a byte pointer (record_bytes is a u8 * parameter) */, *(s16 *)&subrecord_bytes[0x16] /* PS1-layout: an untyped sub-record at +0x308 reached through a byte pointer (record_bytes is a u8 * parameter) */, 0, 0x8000, ((StgRec *)record_bytes)->f01, &subrecord_bytes[0x18] /* PS1-layout: an untyped sub-record at +0x308 reached through a byte pointer (record_bytes is a u8 * parameter) */, *(s32 *)&subrecord_bytes[0x4] /* PS1-layout: an untyped sub-record at +0x308 reached through a byte pointer (record_bytes is a u8 * parameter) */, 0, 0);
    }
    if (((StgRec *)record_bytes)->fAD == (u8)((StgRec *)record_bytes)->fAC) {
        func_80032488(record_bytes);
    }
    *(u32 *)&subrecord_bytes[0x18] = 0; /* PS1-layout: an untyped sub-record at +0x308 reached through a byte pointer (record_bytes is a u8 * parameter) */
}

extern u32 D_8008CE74;

/* A timed step handler (state byte +9). 0 runs func_8011309C and animation 0; 1 waits until the player is bound to the record and func_80113B18 answers nonzero (else releases him);
 * 3 starts text slot 4, animation 1 and sound 0x103, then 4 releases the player and sets the counter (byte +0xA) to 1; 5 counts it down and at 0 resets to state 1 with
 * counter 0x2D and the group word 0x048C0002. */
#ifdef NON_MATCHING /* device-free body: the group word is stored where it is used (21 lines differ, 344 B vs 352 B); the matching form needs an early pointer to +0x308 kept only for scheduling */
void func_80113788(StgRec *rec) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (rec->f09) {
    case 0:
        func_8011309C(rec);
        func_800322A8((u8 *)rec, 0, 0);
        rec->f09 = rec->f09 + 1;
        break;
    case 1:
        if (pl->f184 == PS1_A(rec)) {
            if (func_80113B18(rec) & 0xFF) { /* low-byte mask of the s32 answer (as above): without it 11 lines differ, 348 B vs 352 B */
                rec->f09 = rec->f09 + 1;
            } else {
                pl->f184 = 0;
            }
        }
        break;
    case 2:
        rec->f09 = rec->f09 + 1;
        break;
    case 3:
        func_8005382C(4, D_8008CE74, -1);
        func_800322A8((u8 *)rec, 1, 0);
        func_8001A050(0x103, &rec->pos);
        rec->f09 = rec->f09 + 1;
        /* fallthrough */
    case 4:
        pl->f184 = 0;
        ((u8 *)rec)[0xA] = 1; /* PS1-layout: byte of f0A, a counter */
        rec->f09 = rec->f09 + 1;
        break;
    case 5:
        ((u8 *)rec)[0xA] = ((u8 *)rec)[0xA] - 1; /* PS1-layout: byte of f0A, a counter */
        if (((u8 *)rec)[0xA] == 0) { /* PS1-layout: byte of f0A, a counter */
            rec->f08 = 1;
            rec->f09 = 0;
            ((u8 *)rec)[0xA] = 0x2D; /* PS1-layout: byte of f0A, a counter */
            *(u32 *)((u8 *)rec + 0x30C) = 0x048C0002; /* PS1-layout: the word over f30C and f30E */
        }
        break;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_80113238", func_80113788);
#endif

void func_80113BB0(StgRec *);
/* Switch on f09. Case 0: f09 += 1, then falls into case 1. Case 1: decrements the byte at +0xA and,
 * when it reaches 0, sets f08 to 3 and f09 to 0. Calls func_80113BB0(arg0) in every case. */
void func_801138E8(StgRec *arg0) {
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
    func_80113BB0(arg0);
}

s32 func_80113CF8(StgRec *);
/* The same function as st09's func_8010A85C (identical asm: tools/families.py). */
/* Waits for the group flag, then alternates allocation attempts through
 * func_80113CF8 with four-step waits. Finally selects f08 = 1 and calls the
 * damage helper on every step; the actor identity is unknown. */
void func_80113958(StgRec *rec) {
    u16 *group_flags;

    group_flags = &rec->f308; /* the original forms this address before the switch (addiu a0,s0,0x308); reading rec->f308 in the case compiles lhu 0x308(s0) instead */
    switch (rec->f09) {
    case 0:
        if (*group_flags & 1) {
            rec->f09 += 1;
        }
        break;
    case 1:
    case 3:
    case 5:
        /* the & 0xFF mask is the original's (andi v0,v0,0xff after the call); without it 10 lines differ and the function shrinks from 220 to 216 bytes */
        if (func_80113CF8(rec) & 0xFF) {
            rec->state = 4;
            rec->f09 += 1;
        }
        break;
    case 2:
    case 4:
    case 6:
        rec->state -= 1;
        if (rec->state == 0) {
            rec->f09 += 1;
        }
        break;
    case 7:
        rec->f08 = 1;
        rec->f09 = 0;
        rec->state = 0x1E;
        break;
    }
    func_80113BB0(rec);
}

/* Takes a record from func_80031618; when there is one: sets its kind to 5, f2 to 0x80, f3 to 0,
 * copies the 8 bytes at +0x310 of arg0 to its f38, then calls func_80047148(arg0, &arg0->pos) and
 * func_80031824(arg0). */
void func_80113A34(StgRec *arg0) {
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

/* Calls func_80031824(arg0). */
void func_80113AAC(StgRec *arg0) {
    func_80031824((u8 *)arg0);
}

/* Returns 1 when Sce_flag_test(f0C + 0x400) is 0 and the signed byte f0E is not -1; otherwise
 * returns 0.
 * FUNCTIONAL: this C was MATCHING with an if/else whose two arms are the same statements (D12, refused);
 * kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit c0523594d is the equivalence proof. */
#ifdef NON_MATCHING
s32 func_80113ACC(StgRec *obj) {
    s32 f0c = obj->f0C;
    if (Sce_flag_test(f0c + 0x400) == 0 && (s8)obj->f0E != -1) {
        return 1;
    }
    /* device: identical if/else arms (D12), refused 2026-11-02 */
    if (f0c) { /* matching: the redundant test with identical zero-return arms stays (a single return 0 changes seven listing lines, including nor/sltu generation and register use) */
        return 0;
    } else {
        return 0;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_80113238", func_80113ACC);
#endif

s32 func_80030418(u8 *, u8 *, s16 *, s32 *);
/* Copies the 8 bytes at +0x180 of arg0 to +0xC4, and the player's pos (D_800B51B0 as PL_WORK) to
 * its fC4; with the three halfwords {2, 9, 4} calls func_80030418(arg0, D_800B51B0, sp20, sp10) and
 * returns 0 when its result has mask 0x10, else 1. */
s32 func_80113B18(StgRec *arg0) {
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

/* Reads the word at f320 (vx, vy); when its low 24 bits are nonzero and mask 0x38000000 of the word
 * is set: fB2 = f6E, f6E -= the low 24 bits, f30A = 0xA, and when f6E is <= 0 (s16) f08 = 4 and f09
 * = 0; then f15E = 0x7FFF (inside the outer test, after the inner one). */
void func_80113BB0(StgRec *rec) {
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

/* Builds a matrix (words 0x1000 at mtx[0], [2], [4]), calls RotMatrixY with yaw (plus 0x800 when
 * z_extent < 0), and applies it with ApplyMatrixSV to the vector (x = x_offset, y = y_offset, z = -z_extent); when
 * z_extent < 0, x is -x_offset and z is z_extent. The result is stored (as a StgPos) at out_position, which is returned. */
void *func_80113C18(void *out_position, s32 yaw, s16 z_extent, s16 y_offset, s32 x_offset) {
    StgPos in;
    StgPos out;
    s32 mtx[8];
    s16 mirrored_z; /* NEEDED (formlint): local mirrored_z: s16 -> s32: 13 differing lines. */
    s16 mirrored_x; /* NEEDED (formlint): local mirrored_x: s16 -> s32: 6 differing lines, size 224 -> 220 B. */
    s32 adjusted_yaw;

    adjusted_yaw = yaw;
    mirrored_z = z_extent;
    mirrored_x = x_offset;
    if (z_extent < 0) {
        mirrored_z = -z_extent;
        mirrored_x = -x_offset;
        adjusted_yaw += 0x800;
    }
    mtx[0] = 0x1000;
    mtx[1] = 0;
    mtx[2] = 0x1000;
    mtx[3] = 0;
    mtx[4] = 0x1000;
    mtx[5] = 0;
    mtx[6] = 0;
    mtx[7] = 0;
    RotMatrixY(adjusted_yaw, (MATRIX *)mtx);
    in.x = mirrored_x;
    in.y = y_offset;
    in.z = -mirrored_z;
    ApplyMatrixSV((MATRIX *)mtx, (SVECTOR *)&in, (SVECTOR *)&out);
    *(StgPos *)out_position = out;
    return out_position;
}

/* Takes a record from func_80031518; when there is one: sets its flag to 3, kind to 6, byte +3 to
 * 0, calls func_8002FEA4(rec, 0x6E, 0, 0), lowers rec's pos.y by 0x3C, copies pos to the record's
 * pos and pos << 16 to its fix, stores f56 in the halfword +0x64 and 0x20, 0x10 in the words +0x9C,
 * +0xA0, then restores rec's pos and fix from pos2 and fix2 and calls func_8001A050(0xB2, &pos).
 * Returns 1 if a record was taken, else 0. */
s32 func_80113CF8(StgRec *rec) {
    u8 *spawned_record;
    StgMove *r;
    StgMove *m;
    u32 f56;

    spawned_record = func_80031518();
    if (spawned_record != NULL) {
        m = (StgMove *)spawned_record;
        r = (StgMove *)rec;
        ((ObjHdr *)spawned_record)->flag = 3;
        ((ObjHdr *)spawned_record)->kind = 6;
        spawned_record[3] = 0; /* PS1-layout: pad3 of the pool header (ObjHdr) */
        func_8002FEA4((u8 *)rec, 0x6E, 0, 0);
        r->pos.y -= 0x3C;
        m->pos = r->pos;
        m->fix.x = (s32)((u32)m->pos.x << 0x10);
        m->fix.y = (s32)((u32)m->pos.y << 0x10);
        m->fix.z = (s32)((u32)m->pos.z << 0x10);
        /* the (u16) cast is needed: without it the s16 field loads with lh, not lhu (1 differing line) */
        f56 = (u16)rec->f56;
        *(u32 *)(spawned_record + 0x9C) = 0x20; /* PS1-layout */
        *(u32 *)(spawned_record + 0xA0) = 0x10; /* PS1-layout */
        *(u16 *)(spawned_record + 0x64) = f56; /* PS1-layout */
        r->pos = r->pos2;
        r->fix = r->fix2;
        func_8001A050(0xB2, &r->pos);
    }
    return spawned_record != NULL;
}
