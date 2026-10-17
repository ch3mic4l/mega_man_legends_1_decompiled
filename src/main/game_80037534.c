#include "common.h"
#include "psyq/libc.h"
#include "ps1ptr.h"
#include "psyq/libgpu.h"
#include "psyq/libgte.h"
#include "memmap.h"
#include "gamehelpers.h"
#include "playerpos.h"
#include "stagedata.h"
#include "movecheck.h"
#include "actorhelpers.h"
#include "plwork.h"
#include "scene.h"

/* One of the player's 16 eight-byte slots at +0x4F4 (PS1-layout); idx selects an eight-byte entry of the s16 array that
 * D_80089EAC[slot] points at, and val is that entry's second halfword. */
typedef struct {
    s8 f0;
    s8 idx;
    s8 f2;
    s8 f3;
    s8 f4;
    u8 pad5;
    s16 val;
} PlayerSlot;
PS1_LAYOUT(PlayerSlot, 8);

extern u32 D_80089EAC[]; /* table of addresses of s16 arrays (C1); extent unknown; incomplete array preserves absolute addressing */

void func_80037534(u8 *arg0) {
    PlayerSlot *slot;
    s32 i;

    slot = (PlayerSlot *)(arg0 + 0x4F4); /* PS1-layout */
    for (i = 0; i < 0x10; i++, slot++) {
        slot->f0 = 0;
        slot->idx = 0;
        slot->f2 = 0;
        slot->f3 = 0;
        slot->f4 = 0;
        slot->val = PS1_P(s16, D_80089EAC[i])[slot->idx * 4 + 1];
    }
}

extern s8 D_800B5322[]; /* Player_work byte (outside the gp window: []) */

/* Re-reads the value of the player slot D_800B5322 selects (the same lookup as func_80037534 makes for all 16 slots, for the one slot). */
void func_80037594(void) {
    u8 *p;
    s32 i;

    i = D_800B5322[0];
    p = D_800B51B0 + (i << 3);
    *(s16 *)(p + 0x4FA) = PS1_P(s16, D_80089EAC[i])[*(s8 *)(p + 0x4F5) * 4 + 1]; /* PS1-layout: the slot's val and idx */
}

s32 func_800375D4(u8 *arg0, s32 arg1) {
    return PS1_P(s16, D_80089EAC[arg1])[*((s8 *)arg0 + (arg1 << 3) + 0x4F4) * 4];
}

s32 func_80037604(u8 *arg0, s32 arg1) {
    return PS1_P(s16, D_80089EAC[arg1])[*((s8 *)arg0 + (arg1 << 3) + 0x4F5) * 4 + 1];
}

s32 func_80037634(u8 *arg0, s32 arg1) {
    return PS1_P(s16, D_80089EAC[arg1])[*((s8 *)arg0 + (arg1 << 3) + 0x4F6) * 4 + 2];
}

s32 func_80037664(u8 *arg0, s32 arg1) {
    return PS1_P(s16, D_80089EAC[arg1])[*((s8 *)arg0 + (arg1 << 3) + 0x4F7) * 4 + 3];
}

void func_8003777C(u16 arg0, s32 arg1);

/* The result of the hit test of an actor record: 0x7FFF when the byte +0xC7 (the top byte of the word at +0xC4) is set; else func_80049C24's hit mask (0: no hit, returned
 * at once); a mask with bits in 0xF0000 (and a positive 16-bit part) goes to func_8003777C with arg1; then func_8004B414 bounces the record. Returns the mask. */
s32 func_80037694(u8 *rec, s32 arg1) {
    s32 mask;

    if (*(u32 *)(rec + 0xC4) & 0xFF000000) {
        return 0x7FFF;
    }
    mask = func_80049C24(rec);
    if (mask != 0) {
        if (mask > 0 && (mask & 0xFFFF) <= 0x7FFF && (mask & 0xF0000)) {
            func_8003777C(mask, arg1);
        }
        func_8004B414(rec);
    } else {
        return 0;
    }
    return mask;
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80037738);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003777C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80037818);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003786C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80037890);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80037BB4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80037C14);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80037C50);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80037CD8);

extern u16 D_80097D24; /* number of pending entries in D_8009A376 */
extern u16 D_8009A376[]; /* the entry stack; [] for the NON_MATCHING link (outside the gp window) */
void func_80037CD8(u16 arg0);

void func_80037F60(void) {
    while (D_80097D24 != 0) {
        func_80037CD8(D_8009A376[D_80097D24]);
    }
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. */
extern s32 D_80098678[]; /* the camera target block (16 bytes; unsized: addressed absolutely in the original) */
extern s32 D_80098688, D_8009868C, D_80098690;
extern SVECTOR D_800A3A10[]; /* the camera angles, passed to RotMatrixYXZ */
extern s32 D_800A39F0[], D_800A3A00[]; /* two 16-byte blocks; the first receives the negated offset after the copy to the second */
void RotMatrixYXZ(SVECTOR *r, MATRIX *m);
MATRIX *TransposeMatrix(MATRIX *m0, MATRIX *m1);
s32 rsin(s32 a);
s32 rcos(s32 a);

#define MUL12(a, b) ((s32)((u32)(a) * (u32)(b)) >> 12)

/* Builds the view matrix for the camera at the vector vec (x, y, z, pad) looking along the angles arg2 (yaw) and arg3 (pitch) from the distance
 * arg1: stores the angles, the rotation (scratchpad 0xC0, its transpose at 0xE0, copied to 0x08), the camera's offset rotated into view
 * (0xF4 and 0x30..0x38) and the negated offsets (0x28..0x2C, D_800A39F0..F8). */
void func_80037FB4(s32 *vec, s32 arg1, s32 arg2, s32 arg3) {
    s32 dist, p[4]; /* a VECTOR: ApplyMatrixLV writes four words */
    MATRIX *rot = MEMMAP_PTR(SCRATCHPAD(0xC0));
    MATRIX *inv = MEMMAP_PTR(SCRATCHPAD(0xE0));
    s32 *cp = MEMMAP_PTR(SCRATCHPAD(0x08));
    s32 *ip = (s32 *)inv;
    s32 *sp = MEMMAP_PTR(SCRATCHPAD(0x30));
    s16 *neg = MEMMAP_PTR(SCRATCHPAD(0x28));
    s32 i;
    u8 sh = *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x74));

    D_80098678[0] = vec[0];
    D_80098678[1] = vec[1];
    D_80098678[2] = vec[2];
    D_80098678[3] = vec[3];
    D_800A3A10[0].vx = -arg3 & 0xFFF;
    D_80098688 = arg1;
    D_8009868C = arg2;
    D_80098690 = arg3;
    D_800A3A10[0].vy = arg2 & 0xFFF;
    D_800A3A10[0].vz = 0;
    RotMatrixYXZ(&D_800A3A10[0], rot);
    TransposeMatrix(rot, inv);
    dist = arg1 << sh;
    p[0] = (-vec[0] << sh) + MUL12(MUL12(dist, rsin(arg2)), rcos(arg3));
    p[1] = (-vec[1] << sh) + MUL12(dist, rsin(arg3));
    p[2] = (-vec[2] << sh) + MUL12(MUL12(dist, rcos(arg2)), rcos(arg3));
    ApplyMatrixLV(inv, (VECTOR *)p, (VECTOR *)MEMMAP_PTR(SCRATCHPAD(0xF4)));
    for (i = 0; i < 8; i++) {
        cp[i] = ip[i];
    }
    p[0] = MUL12(MUL12(arg1, rsin(arg2)), rcos(arg3)) - vec[0];
    p[1] = MUL12(arg1, rsin(arg3)) - vec[1];
    for (i = 0; i < 4; i++) {
        D_800A3A00[i] = D_800A39F0[i];
    }
    neg[0] = -p[0];
    neg[1] = -p[1];
    D_800A39F0[0] = (s16)-p[0];
    p[2] = MUL12(MUL12(arg1, rcos(arg2)), rcos(arg3)) - vec[2];
    D_800A39F0[1] = (s16)-p[1];
    neg[2] = -p[2];
    D_800A39F0[2] = (s16)-p[2];
    ApplyMatrixLV(inv, (VECTOR *)p, (VECTOR *)p);
    sp[0] = p[0];
    sp[1] = p[1];
    sp[2] = p[2];
}
#undef MUL12
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80037FB4);
#endif

extern s32 D_800A39A0[]; /* extent unknown; incomplete array preserves absolute addressing */

/* Copies the 16-byte vector to D_800A39A0 and passes all four arguments on to func_80037FB4. */
void func_80038324(s32 *arg0, s32 arg1, s32 arg2, s32 arg3) {
    memcpy(D_800A39A0, arg0, 16);
    func_80037FB4(arg0, arg1, arg2, arg3);
}

s32 SquareRoot0(s32 x);
s32 ratan2(s32 y, s32 x);

/* Aims the scene camera: copies the 16-byte vector arg0 to D_800A39A0, then hands func_80037FB4 the horizontal distance to the target arg1
 * (the integer square root, refined once by a division), the yaw towards it (plus half a turn) and the negated pitch; the vectors are
 * (x, y, z, pad) word groups. */
void func_80038370(s32 *arg0, s32 *arg1) {
    s32 dx, dz, sq, dist, yaw;
    u8 unused[0x60]; /* the original reserves 0x60 bytes of frame here */

    memcpy(D_800A39A0, arg0, 16);
    dx = arg0[0] - arg1[0];
    dz = arg0[2] - arg1[2];
    sq = dx * dx + dz * dz;
    dist = SquareRoot0(sq);
    if (dist != 0) {
        dist = (sq / dist + dist) >> 1;
    }
    yaw = ratan2(arg1[0] - arg0[0], arg1[2] - arg0[2]) + 0x800;
    func_80037FB4(arg0, dist, yaw, -ratan2(arg1[1] - arg0[1], dist));
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_800384A4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_800384F0);

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. */
extern u32 D_800A3958[]; /* the camera block (0xE4 bytes, PS1-layout): offsets below are from it */
extern s32 D_80098668, D_8009866C, D_80098670, D_80098674, D_8009867C, D_80098680, D_80098688, D_8009868C, D_80098690, D_80098694,
    D_80098698;
extern s32 D_80097D28, D_80097D2C, D_80097D30, D_80097D34, D_80097D38, D_80097D3C, D_80097D40, D_80097D44, D_80097D48, D_80097D4C, D_80097D50,
    D_80097D54;
extern s32 D_8009A598[]; /* the word table (0x40 bytes) cleared below ends here */
extern u8 D_80097D58[];
void func_80039A38(s32 arg0);
void func_800397E8(void);

#define CAMW(off) (*(s32 *)((u8 *)D_800A3958 + (off))) /* PS1-layout */

/* Resets the scene camera block to its start state: clears it, sets mode byte 1, the three rates (0x200, 0x30 and the 0x96 at +0x5C),
 * puts the player's position (D_800B51C4/C6/C8) in the four vector slots (+0x48, +0x68, +0x88, +0x98), zeroes the camera's globals,
 * sets their tuning words, clears the 16-word table ending at D_8009A598 and starts the aim (func_80037FB4 on the +0x48 vector), the
 * record queue (func_80039A38) and the mode (func_800397E8). */
void func_80038648(void) {
    u8 *b = (u8 *)D_800A3958;
    s32 x = D_800B51C4[0];
    s32 y = D_800B51C6[0];
    s32 z = D_800B51C8[0];
    s32 i;

    func_800177CC(b, b + 0xE0);
    b[0] = 1;
    CAMW(0x3C) = 0x200;
    CAMW(0x24) = 0x200;
    CAMW(0xC) = 0x200;
    CAMW(0x44) = 0x30;
    CAMW(0x2C) = 0x30;
    CAMW(0x14) = 0x30;
    CAMW(0x5C) = 0x96;
    b[1] = 0;
    b[2] = 0;
    b[3] = 0;
    CAMW(4) = 0;
    CAMW(8) = 0;
    CAMW(0x18) = 0;
    CAMW(0x20) = 0;
    CAMW(0x1C) = 0;
    CAMW(0x40) = 0;
    CAMW(0x28) = 0;
    CAMW(0x10) = 0;
    CAMW(0xE0) = 0;
    CAMW(0x88) = x;
    CAMW(0x68) = x;
    CAMW(0x48) = x;
    CAMW(0x98) = x;
    CAMW(0x8C) = y;
    CAMW(0x6C) = y;
    CAMW(0x4C) = y;
    CAMW(0x9C) = y;
    CAMW(0x90) = z;
    CAMW(0x70) = z;
    CAMW(0x50) = z;
    CAMW(0xA0) = z;
    b[5] = 0;
    b[6] = 0;
    b[7] = 0;
    b[4] = 1;
    b[0xA] = 0xFF;
    D_80098668 = 0;
    D_8009866C = 0;
    D_80098670 = 0;
    D_80098674 = 0;
    D_80098680 = 0;
    D_8009867C = 0;
    D_80098678[0] = 0;
    D_80098690 = 0;
    D_8009868C = 0;
    D_80098688 = 0;
    D_80098694 = 0;
    D_80097D28 = 0;
    for (i = 0; i < 16; i++) {
        (D_8009A598 - 15)[i] = 0;
    }
    D_80097D30 = 0x30;
    D_80097D38 = 0x300;
    D_80097D3C = 0xA;
    D_80097D40 = 0x14;
    D_80097D44 = 3;
    D_80097D48 = 0x3C;
    D_80097D4C = 1;
    D_80097D50 = 1;
    D_80098698 = 0;
    D_80097D2C = 0x200;
    D_80097D34 = 0x200;
    D_80097D54 = 0x4B0;
    func_80037FB4((s32 *)(b + 0x48), CAMW(0xC), CAMW(0x10), CAMW(0x14));
    func_80039A38(PS1_A(D_80097D58));
    func_800397E8();
}
#undef CAMW
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80038648);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. Has a
 * jump table (the switch on the camera's state byte). */
extern s16 D_800B5264[], D_800B5206[];
extern u16 D_800C0D92[];
extern u8 D_800C4C48[];
extern s8 D_800B55FD[];
extern u8 D_80097D5C[], D_80097D60[];
extern s16 D_80098660, D_80098662, D_80098664;
void func_8001E550(void);
void func_80039A60(void);
void func_800392CC(void);
s32 func_8003A154(s32 arg0, s32 arg1, s32 arg2);
s32 func_8003A218(s32 arg0); /* reads the camera block's word D_800A3968 itself */

#define CAMW(off) (*(s32 *)((u8 *)D_800A3958 + (off))) /* PS1-layout */
#define CAMB(off) (*((u8 *)D_800A3958 + (off)))
#define CAMS8(off) (*((s8 *)D_800A3958 + (off)))
#define CAM_FOLLOW_PLAYER()                                  \
    CAMW(0x48) = D_800B51C4[0];                              \
    CAMW(0x4C) = D_800B51C6[0] - CAMW(0x5C);                 \
    CAMW(0x50) = D_800B51C8[0]
#define CAM_FOLLOW_TARGET()                                           \
    tgt = PS1_P(u8, CAMW(0xE0));                                      \
    CAMW(0x48) = *(s16 *)(tgt + 0x14);                                \
    CAMW(0x4C) = *(s16 *)(tgt + 0x16) - CAMW(0x5C);                   \
    CAMW(0x50) = *(s16 *)(tgt + 0x18)

/* The scene camera's step (the block D_800A3958, PS1-layout; +4 mode, +5 state, +6 a hold flag): after func_80039A60 it does nothing but
 * func_8001E550 unless the mode byte is 1, and func_800392CC while the hold flag is set. Else the state byte picks a follow behaviour: 0 blends
 * the position / angle words (+0xC, +0x10, +0x14 and +0x48..+0x50 from the two goal sets at +0x24.. / +0x3C.. and +0x68.. / +0x88..) by the
 * blend byte +0xA toward the player (stepped by +9; -1 = settled) or, settled and not locked (+1), follows the player with a speed-dependent
 * turn (D_80097D28, from D_800B5264 and func_8003A154 / func_8003A218) and a distance word D_80097D2C (0x200..0x300, grown by 10 while the
 * collision probe func_80049C54 on the +0x98 vector says clear, held 0x3C frames, shrunk otherwise); 1, 2, 3 and 5 wait for the button bit
 * 0x400 of D_800C0D92 to go to the next state (2 and 3 follow the object whose address is at +0xE0, 3 and 5 the player); 4 turns the angle
 * toward the player's by at most 0x60 a frame and then calls func_80039A38; 6 does nothing. Then the camera is aimed with func_80037FB4:
 * blended by the fade bytes +2 / +3 (0x100 - +3 steps, +2 of them) with the second goal set (+0x30, +0x34, +0x38, +0x78..+0x80), the angle
 * taking the short way round, or plain with the shake word +7 taken off the height and counted down by 10. */
void func_80038894(void) {
    s32 v, t, a0, a1, a2, a3, t1, t2, t3, d;
    s32 vec[4]; /* a VECTOR: func_80037FB4 copies four words; the original leaves the fourth unwritten (stack garbage reaches D_80098678[3]) */
    u8 *tgt;

    func_80039A60();
    if (CAMB(4) != 1) {
        func_8001E550();
        D_80098668 = 0;
        return;
    }
    D_80098668++;
    if (CAMB(6) != 0) {
        func_800392CC();
        D_8009866C = CAMB(6);
        return;
    }
    switch (CAMB(5)) {
    case 0:
        if (CAMS8(0xA) >= 0) {
            if (D_800C4C48[0] == 0) {
                if (*(s32 *)D_800B51C4 != *(s32 *)D_800B51DC || D_800B51C8[0] != D_800B51E0[0]) {
                    CAMW(0x88) = D_800B51C4[0];
                    CAMW(0x8C) = D_800B51C6[0] - CAMW(0x5C);
                    CAMW(0x90) = D_800B51C8[0];
                }
            }
            if (CAMS8(0xA) != 0) {
                t = CAMS8(0xA);
                CAMB(0xA) = t + CAMB(9);
                if (CAMS8(0xA) < 0) {
                    CAMB(0xA) = 0;
                }
                t2 = CAMS8(0xA);
                a0 = 0x40 - t2;
                CAMW(0xC) = (CAMW(0x24) * t2 + CAMW(0x3C) * a0) >> 6;
                CAMW(0x14) = (CAMW(0x2C) * t2 + CAMW(0x44) * a0) >> 6;
                CAMW(0x4C) = (CAMW(0x6C) * t2 + CAMW(0x8C) * a0) >> 6;
                if (CAMB(8) == 3) {
                    v = D_800B5206[0] + 0x800;
                } else {
                    v = (CAMW(0x28) * t2 + CAMW(0x40) * a0) >> 6;
                }
                CAMW(0x10) = v;
                a1 = 0x40 - t2;
                CAMW(0x48) = (CAMW(0x68) * t2 + CAMW(0x88) * a1) >> 6;
                CAMW(0x50) = (CAMW(0x70) * t2 + CAMW(0x90) * a1) >> 6;
            } else {
                CAMB(0xA) = 0xFF;
                CAMW(0xC) = CAMW(0x3C);
                CAMW(0x14) = CAMW(0x44);
                CAMW(0x4C) = CAMW(0x8C);
                if (CAMB(8) == 3) {
                    v = D_800B5206[0] + 0x800;
                } else {
                    v = CAMW(0x40);
                }
                CAMW(0x10) = v;
                CAMW(0x50) = CAMW(0x90);
                CAMW(0x48) = CAMW(0x88);
                if (CAMB(1) == 2) {
                    CAMB(1) = 0;
                }
            }
        } else if (CAMB(1) == 0) {
            if (CAMB(8) == 3) {
                CAMW(0x10) = D_800B5206[0] + 0x800;
            } else {
                CAM_FOLLOW_PLAYER();
                if (D_80098668 == 1) {
                    v = D_800B5206[0] + 0x800;
                } else {
                    d = D_800B5264[0];
                    if (d < 0) {
                        d = -d;
                    }
                    D_80098694 = d;
                    if (d != 0) {
                        if (d >= 0x48) {
                            D_80097D28 += 6;
                            if (D_80097D28 >= 0x48) {
                                D_80097D28 = 0x48;
                            }
                        } else {
                            D_80097D28 = d * 7 / 8;
                        }
                    } else {
                        t = func_8003A218(D_800B5206[0] + 0x800);
                        if (t >= 0x200) {
                            D_80097D28 = 0x80;
                        } else {
                            D_80097D28 = t / 4;
                            if (D_80097D28 < 0x18) {
                                D_80097D28 = 0x18;
                            }
                        }
                    }
                    v = func_8003A154(D_800B5206[0] + 0x800, D_80097D28, 0x200);
                }
                CAMW(0x10) = v;
                if (D_800B55FD[0] == 1) {
                    D_80098660 = CAMW(0x98);
                    D_80098662 = CAMW(0x9C);
                    D_80098664 = CAMW(0xA0);
                    if (func_80049C54((u8 *)&D_80098660, (u8 *)&D_80098660, (s32 *)D_80097D60, 0xFFFF) == 0) {
                        D_80097D48 = 0x3C;
                        D_80097D2C += 0xA;
                    } else if (D_80097D48 == 0) {
                        D_80097D2C -= 0xA;
                    } else {
                        D_80097D48--;
                    }
                } else if (D_80097D48 == 0) {
                    D_80097D2C -= 0xA;
                } else {
                    D_80097D48--;
                }
                if (D_80097D2C >= 0x301) {
                    D_80097D2C = 0x300;
                }
                if (D_80097D2C < 0x200) {
                    D_80097D2C = 0x200;
                }
                CAMW(0xC) = D_80097D2C;
            }
        }
        break;
    case 1:
        if (D_800C0D92[0] & 0x400) {
            CAMB(5) = 2;
        }
        break;
    case 2:
        if (D_800C0D92[0] & 0x400) {
            CAMB(5) = 3;
        }
        if (CAMW(0xE0) != 0) {
            CAM_FOLLOW_TARGET();
            CAMW(0x10) = *(s16 *)(tgt + 0x56) + 0x800;
        }
        break;
    case 3:
        if (D_800C0D92[0] & 0x400) {
            CAMB(5) = 5;
            CAM_FOLLOW_PLAYER();
            CAMW(0x10) = D_800B5206[0] + 0x800;
        } else if (CAMW(0xE0) != 0) {
            CAM_FOLLOW_TARGET();
        }
        break;
    case 4:
        a0 = CAMW(0x10) & 0xFFF;
        t = (D_800B5206[0] + 0x800) & 0xFFF;
        if (a0 < t) {
            a2 = t - a0;
            if (a2 > 0x60) {
                a1 = a2 < a0 - (t - 0x1000) ? 0x60 : -0x60;
                CAMW(0x10) += a1;
            } else {
                CAMW(0x10) = t;
                func_80039A38(PS1_A(D_80097D5C));
            }
        } else if (a0 != t && a0 - t > 0x60) {
            a2 = a0 - t;
            a1 = a2 < t - (a0 - 0x1000) ? -0x60 : 0x60;
            CAMW(0x10) += a1;
        } else {
            CAMW(0x10) = t;
            func_80039A38(PS1_A(D_80097D5C));
        }
        CAM_FOLLOW_PLAYER();
        break;
    case 6:
        break;
    default:
        if (D_800C0D92[0] & 0x400) {
            CAMB(5) = 0;
        }
        CAM_FOLLOW_PLAYER();
        CAMW(0x10) = D_800B5206[0] + 0x800;
        break;
    }
    t1 = 0x100 - CAMB(3);
    t2 = CAMB(2);
    t3 = t1 - t2;
    if (t2 != 0) {
        a2 = CAMW(0x10);
        a0 = CAMW(0x34);
        if (a2 < a0) {
            if (a2 - (a0 - 0x1000) < a0 - a2) {
                a2 += 0x1000;
            }
        } else if (a0 - (a2 - 0x1000) < a2 - a0) {
            a2 -= 0x1000;
        }
        vec[0] = (CAMW(0x78) * t3 + CAMW(0x48) * t2) / t1;
        vec[1] = (CAMW(0x7C) * t3 + CAMW(0x4C) * t2) / t1;
        vec[2] = (CAMW(0x80) * t3 + CAMW(0x50) * t2) / t1;
        vec[3] = 0; /* the PS1 leaves it unwritten; 0 here so the native build reads no stray stack. The RAM compare must treat D_80098678[3] as a don't-care while this path runs */
        a1 = (CAMW(0x30) * t3 + CAMW(0xC) * t2) / t1;
        a2 = (CAMW(0x34) * t3 + a2 * t2) / t1;
        a3 = (CAMW(0x38) * t3 + CAMW(0x14) * t2) / t1;
        func_80037FB4(vec, a1, a2, a3);
        return;
    }
    CAMW(0x4C) = CAMW(0x4C) - CAMB(7);
    func_80037FB4((s32 *)((u8 *)D_800A3958 + 0x48), CAMW(0xC), CAMW(0x10) + CAMW(0x1C), CAMW(0x14) + CAMW(0x20));
    if (CAMB(7) != 0) {
        if (CAMB(7) < 0xA) {
            CAMB(7) = 0;
        } else {
            CAMB(7) = CAMB(7) - 0xA;
        }
    }
}

#undef CAMW
#undef CAMB
#undef CAMS8
#undef CAM_FOLLOW_PLAYER
#undef CAM_FOLLOW_TARGET
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80038894);
#endif

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_800392CC);

void func_8003949C(void) {
}

void func_800394A4(void) {
}

extern s32 D_800A396C[], D_800A3964[], D_800A39B4[];
extern s8 D_800A3962[], D_800A3959[];
extern u8 D_800A3960[];
extern s32 D_80097D2C;
typedef struct {
    s32 w[4];
} Vec16; /* the camera block's 16-byte vectors */
PS1_LAYOUT(Vec16, 16);
extern u8 D_800A395E[];
extern s8 D_800A3961[];
extern s32 D_800A3968[], D_800A397C[], D_800A3980[], D_800A3984[], D_800A3994[], D_800A3998[], D_800A399C[];
extern s32 D_800A39A4[], D_800A39A8[], D_800A39C0[], D_800A39E0[], D_800A39E4[];

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked by the native test src/pc/functest/func_800394AC.c (pc_functest); not matched (docs/hard.md): 66 differing lines of 79 (the 16-byte copies come ahead of the
 * stores before them, the base registers of the copies, the loads of D_800A3962, D_800A3964 and D_800A396C at the top). */
/* The camera's turn-around (the state byte D_800A3960 set): D_800A3962 = 0x40 - D_800A3962 (read as unsigned), D_800A397C = D_800A3964, D_800A3984 = D_800A396C, the 16-byte vector D_800A39A0
 * copied to D_800A39C0 and D_800A39E0, D_800A3994 = 0x200, D_800A399C = 0x30, D_800A39B4 = 0x96, state 0, D_800A39E4 = the player's height minus 0x96, D_800A3961 = -8, D_800A3998 = D_800A3980 = D_800A3968;
 * with the state clear it only resets D_800A396C = 0x30, D_800A3964 = 0x200 and D_800A3962 = 0. */
void func_800394AC(void) {
    if (D_800A3960[0] != 0) {
        u32 a = *(u8 *)D_800A3962;
        s32 b = D_800A3964[0];
        s32 c = D_800A396C[0];
        D_800A3962[0] = 0x40 - a;
        D_800A397C[0] = b;
        D_800A3984[0] = c;
        *(Vec16 *)D_800A39C0 = *(Vec16 *)D_800A39A0;
        D_800A3994[0] = 0x200;
        D_800A399C[0] = 0x30;
        *(Vec16 *)D_800A39E0 = *(Vec16 *)D_800A39A0;
        D_800A39B4[0] = 0x96;
        D_800A3960[0] = 0;
        D_800A39E0[1] = D_800B51C6[0] - 0x96; /* through D_800A39E0 (as in func_80039630): the copy above must stay ahead of it */
        D_800A3961[0] = -8;
        D_800A3998[0] = D_800A3968[0];
        D_800A3980[0] = D_800A3968[0];
        return;
    }
    D_800A396C[0] = 0x30;
    D_800A3964[0] = 0x200;
    D_800A3962[0] = 0;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_800394AC);
#endif


/* Resets the camera block's state: the word at D_800A396C (0x30), D_800A3964 (0x200), the byte D_800A3962 (-1), D_800A3960 (0), the word D_800A39B4 (0x96) and the byte D_800A3959 (0). */
void func_800395E8(void) {
    D_800A396C[0] = 0x30;
    D_800A3964[0] = 0x200;
    D_800A3962[0] = -1;
    D_800A3960[0] = 0;
    D_800A39B4[0] = 0x96;
    D_800A3959[0] = 0;
}


#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked by the native test src/pc/functest/func_80039630.c (pc_functest); not matched (docs/hard.md): 90 differing lines of 120 (the order of the loads and stores of the
 * start-up block, the base registers of the two 16-byte copies, the address register of D_800A3960). */
/* The camera's start-up on a new target (the second argument is not read; arg0 is the camera's distance word): with the lock byte D_800A395E set only D_800A396C = arg0; with the byte D_800A3959
 * clear, state D_800A3960 0 loads the defaults (D_800A3962 = 0x40, D_80097D2C = 0x200, D_800A397C = D_800A3964, D_800A3984 = D_800A396C, the 16-byte vector D_800A39A0 copied to D_800A39C0 and
 * D_800A39E0, D_800A3994 = 0x190, D_800A399C = arg0, D_800A39B4 = 0xD2, D_800A39E4 = the player's height minus 0xD2, state 3, D_800A3961 = -8, D_800A3998 = D_800A3980 = D_800A3968); state 3
 * stores arg0 in D_800A396C and D_800A399C and, with D_800A3962 not positive, follows the player (D_800A39A0 = x, +8 = z, +4 = y minus D_800A39B4). */
void func_80039630(s32 arg0, s32 arg1) {
    if (D_800A395E[0] != 0) {
        D_800A396C[0] = arg0;
    } else if (*(u8 *)D_800A3959 == 0) {
        if (D_800A3960[0] == 0) {
            D_800A3962[0] = 0x40;
            D_80097D2C = 0x200;
            D_800A397C[0] = D_800A3964[0];
            D_800A3984[0] = D_800A396C[0];
            *(Vec16 *)D_800A39C0 = *(Vec16 *)D_800A39A0;
            D_800A3994[0] = 0x190;
            D_800A399C[0] = arg0;
            *(Vec16 *)D_800A39E0 = *(Vec16 *)D_800A39A0;
            D_800A39B4[0] = 0xD2;
            D_800A39E0[1] = D_800B51C6[0] - 0xD2; /* through D_800A39E0: the copy above must stay ahead of it */
            D_800A3960[0] = 3;
            D_800A3961[0] = -8;
            D_800A3998[0] = D_800A3968[0];
            D_800A3980[0] = D_800A3968[0];
        } else if (D_800A3960[0] == 3) {
            D_800A396C[0] = arg0;
            D_800A399C[0] = arg0;
            if (D_800A3962[0] <= 0) {
                D_800A39A0[0] = D_800B51C4[0];
                D_800A39A0[2] = D_800B51C8[0];
                D_800A39A0[1] = D_800B51C6[0] - D_800A39B4[0];
            }
        }
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80039630);
#endif

extern s32 D_800A396C[], D_800A3964[]; /* single words of the camera block; [] for the NON_MATCHING link (outside the gp window) */
extern s8 D_800A3962[], D_800B55FD[];

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending.
 * Matches byte for byte with the []-declared externs; kept FUNCTIONAL (unsized externs for scalars). */
void func_800397E8(void) {
    D_800A396C[0] = 0x30;
    D_80097D2C = 0x200;
    D_800A3964[0] = 0x200;
    D_800A3962[0] = -1;
    D_800B55FD[0] = 0;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_800397E8);
#endif

extern s8 D_800A3959[];
extern s32 D_800A39C4[], D_800A39C8[], D_800A39E8[];
extern s16 D_800B5206[];

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand, by make nonmatching-check and by the native test src/pc/functest/func_80039820.c (pc_functest: every edge combination of the four input halfwords, sign extension, yaw + 0x800 as a word); the title-rung RAM compare (M7) is pending.
 * Matches byte for byte with the []-declared externs; kept FUNCTIONAL (unsized externs for scalars). */
void func_80039820(void) {
    D_800A396C[0] = 0x30;
    D_80097D2C = 0x200;
    D_800A3964[0] = 0x200;
    D_800A3962[0] = -1;
    D_800A3959[0] = 0;
    D_800B55FD[0] = 0;
    D_800A39B4[0] = 0x96;
    D_800A39E0[0] = D_800B51C4[0];
    D_800A39C0[0] = D_800B51C4[0];
    D_800A39A0[0] = D_800B51C4[0];
    D_800A39E4[0] = D_800B51C6[0];
    D_800A39C4[0] = D_800B51C6[0];
    D_800A39A4[0] = D_800B51C6[0];
    D_800A39E8[0] = D_800B51C8[0];
    D_800A39C8[0] = D_800B51C8[0];
    D_800A39A8[0] = D_800B51C8[0];
    D_800A3968[0] = D_800B5206[0] + 0x800;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80039820);
#endif

extern s8 D_800A395F[]; /* extent unknown; incomplete array preserves absolute addressing */

void func_800398E0(s32 arg0) {
    if (arg0 > 0) {
        D_800A395F[0] = arg0;
    }
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_800398F8);

extern s32 D_80097D6C;
extern u32 D_80097D70;
extern s32 D_8009869C[]; /* the ring of 8 words (head D_80097D6C, count D_80097D70); unsized because a 32-byte object would be addressed from gp */

s32 func_800399EC(s32 arg0) {
    u32 n = D_80097D70;

    if (n >= 8) {
        return 0;
    }
    D_80097D70 = n + 1;
    D_8009869C[(D_80097D6C + n) & 7] = arg0;
    return 1;
}

/* Empties the ring and queues arg0 (the callers pass the address of a record). */
void func_80039A38(s32 arg0) {
    D_80097D6C = 0;
    D_80097D70 = 0;
    func_800399EC(arg0);
}

extern u32 D_800A3958[], D_8009A478[]; /* two 0xE4-byte blocks, copied between by commands 3 and 4 */

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check and by the native test src/pc/functest/func_80039A60.c (pc_functest: every count and command, the mode byte included; the byte D_800A395D lies at +5 inside the block D_800A3958, so it is written through the block, after the copy, as the asm does); the title-rung RAM compare (M7) is pending. A
 * jump table (cases 0..6) at 4 mod 8 of this file's .rodata, so it cannot match yet (docs/rodata.md). */
/* Takes the oldest queued record off the ring (func_800399EC fills it; the record's first word is a command) and runs it: 1 clears the mode
 * byte D_800A395D; 2 sets it to 4; 3 copies D_800A3958 to D_8009A478 and sets the mode 6; 4 copies D_8009A478 back to D_800A3958 and sets
 * the mode 4; any other command does nothing. */
#define MODE (*((u8 *)D_800A3958 + 5)) /* PS1-layout: the mode byte is inside the block the commands copy, so it is accessed through the block */
void func_80039A60(void) {
    u32 *src, *dst;
    s32 i;

    if (D_80097D70 == 0) {
        return;
    }
    D_80097D70--;
    switch (*(u32 *)PS1_P(u8, D_8009869C[D_80097D6C])) {
    case 1:
        MODE = 0;
        break;
    case 3:
        src = D_800A3958;
        dst = D_8009A478;
        for (i = 0; i < 0x39; i++) {
            dst[i] = src[i];
        }
        MODE = 6;
        break;
    case 4:
        src = D_8009A478;
        dst = D_800A3958;
        for (i = 0; i < 0x39; i++) {
            dst[i] = src[i];
        }
        MODE = 4;
        break;
    case 2:
        MODE = 4;
        break;
    }
}
#undef MODE
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80039A60);
#endif

extern u8 D_800A3960[];
extern s8 D_800A395A[], D_800A395B[];

s32 func_80039B80(void) {
    s32 v;
    s32 one; /* permuter: the constant steers the register choice */

    one = 1;
    if (D_800A3960[0] != 0) {
        v = D_800A396C[0];
        if (one) {
            return v;
        }
    }
    return 0;
}

void func_80039BA4(s8 arg0, s8 arg1) {
    D_800A395A[0] = arg0;
    D_800A395B[0] = arg1;
}

extern s32 D_800A39A0[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 D_800A3964[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 D_800A3968[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 D_800A396C[]; /* extent unknown; incomplete array preserves absolute addressing */

void func_80039BBC(s32 *arg0, s32 arg1, s32 arg2, s32 arg3) {
    memcpy(D_800A39A0, arg0, 16);
    D_800A3964[0] = arg1;
    D_800A3968[0] = arg2;
    D_800A396C[0] = arg3;
}

extern s32 D_800A39D0[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 D_800A3988[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 D_800A398C[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 D_800A3990[]; /* extent unknown; incomplete array preserves absolute addressing */

void func_80039C08(s32 *arg0, s32 arg1, s32 arg2, s32 arg3) {
    memcpy(D_800A39D0, arg0, 16);
    D_800A3988[0] = arg1;
    D_800A398C[0] = arg2;
    D_800A3990[0] = arg3;
}

extern s32 D_800A39C0[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 D_800A397C[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 D_800A3980[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 D_800A3984[]; /* extent unknown; incomplete array preserves absolute addressing */

void func_80039C54(s32 *arg0, s32 arg1, s32 arg2, s32 arg3) {
    memcpy(D_800A39C0, arg0, 16);
    D_800A397C[0] = arg1;
    D_800A3980[0] = arg2;
    D_800A3984[0] = arg3;
}

extern s32 D_800A39B0[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 D_800A3970[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 D_800A3974[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 D_800A3978[]; /* extent unknown; incomplete array preserves absolute addressing */

void func_80039CA0(s32 *arg0, s32 arg1, s32 arg2, s32 arg3) {
    memcpy(D_800A39B0, arg0, 16);
    D_800A3970[0] = arg1;
    D_800A3974[0] = arg2;
    D_800A3978[0] = arg3;
}

extern s32 D_800A39E0[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 D_800A3994[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 D_800A3998[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 D_800A399C[]; /* extent unknown; incomplete array preserves absolute addressing */

void func_80039CEC(s32 *arg0, s32 arg1, s32 arg2, s32 arg3) {
    memcpy(D_800A39E0, arg0, 16);
    D_800A3994[0] = arg1;
    D_800A3998[0] = arg2;
    D_800A399C[0] = arg3;
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80039D38);

extern s8 D_800C4C49[];
extern s32 D_80098670, D_80098674;
extern u8 D_800C4C48[];

void func_80039DE8(void) {
    D_80097D2C = 0x200;
    D_800B55FD[0] = 0;
    D_800C4C49[0] = (s8)D_80098674;
    D_800C4C48[0] = (u8)D_80098670;
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80039E18);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80039E50);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80039FAC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_80039FFC);

extern s8 D_800A3962[]; /* extent unknown; incomplete array preserves absolute addressing */

u32 func_8003A13C(void) {
    return (u32) ~D_800A3962[0] >> 31;
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; by the native test src/pc/functest/func_8003A154.c (pc_functest: every branch of the limiter, ties, the wrap cases, a negative step, unnormalised results). Reads
 * the camera yaw word D_800A3968 through the []-declared extern (a scalar word: not a MATCHING form). */
/* Limits the yaw arg0 (12-bit angle, on a circle of 0x1000) to the camera's own yaw D_800A3968: the way round that is shorter picks the side;
 * arg2 is the largest step allowed from the current yaw, arg1 the margin kept beyond it when the target is on the far side. Returns the angle to
 * use. */
s32 func_8003A154(s32 arg0, s32 arg1, s32 arg2) {
    s32 a = arg0 & 0xFFF;
    s32 c = D_800A3968[0] & 0xFFF;
    s32 down, up, v, flag;

    if (a < c) {
        down = c - a;
        up = a - (c - 0x1000);
        if (up < down) {
            v = a - arg2;
            if (arg2 >= up) {
                v = c + arg1;
                flag = (a + 0x1000) < v;
                goto done;
            }
            return v;
        }
        v = a + arg2;
        if (arg2 >= down) {
            v = c - arg1;
            flag = v < a;
            goto done;
        }
        return v;
    } else {
        s32 t1 = a - 0x1000;

        down = a - c;
        up = c - t1;
        if (up < down) {
            v = a + arg2;
            if (arg2 >= up) {
                v = c - arg1;
                flag = v < t1;
                goto done;
            }
            return v;
        }
        v = a - arg2;
        if (arg2 >= down) {
            s32 limit = c + arg1;

            v = a;
            if (v >= limit) {
                v = limit;
            }
        }
        return v;
    }
done:
    if (flag != 0) {
        return a;
    }
    return v;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003A154);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand, by make nonmatching-check and by the native test src/pc/functest/func_8003A218.c
 * (pc_functest: all 4096 x 4096 masked pairs). Reads
 * the camera yaw word D_800A3968 through the []-declared extern (a scalar word: not a MATCHING form). */
/* The shorter angular distance (on a circle of 0x1000) between the yaw arg0 and the camera's own yaw D_800A3968. */
s32 func_8003A218(s32 arg0) {
    s32 a = arg0 & 0xFFF;
    s32 c = D_800A3968[0] & 0xFFF;
    s32 near, far;

    near = c - a;
    if (a < c) {
        far = a - (c - 0x1000);
    } else {
        near = a - c;
        far = c - (a - 0x1000);
    }
    if (far >= near) {
        far = near;
    }
    return far;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003A218);
#endif

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003A264);

extern u8 D_8015C006[], D_8015C008[]; /* 0x800 records of 12 bytes: +2 a halfword (set below), +4 a stored address; outside the gp window: [] */
extern u8 D_8013A004[];               /* 0x200 entries of 8 bytes: +4 a word naming an object (0 ends the search) */
void func_8003A538(void);
void func_8003A480(void);

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending.
 * Matching stopped at 19 differing lines (196 vs 204 bytes); the objects are outside the -G32 gp window, so the [] ruling applies
 * anyway. */
/* For each of the 0x800 records that holds an object address, looks that address (low 24 bits) up in the 0x200-entry table at D_8013A004;
 * on a hit the record's halfword at +2 is set to the halfword at +2 of the structure the object's pointer at +0x18 names. Then runs
 * func_8003A480 and func_8003A538. */
void func_8003A3B4(void) {
    s32 i, o, p;

    o = 0;
    for (i = 0; i < 0x800; i++, o += 0xC) { /* PS1-layout */
        u32 obj = *(u32 *)(D_8015C008 + o);

        if (obj == 0) {
            continue;
        }
        for (p = 0; p < 0x1000; p += 8) {
            u32 key = *(u32 *)(D_8013A004 + p);

            if (key == 0) {
                break;
            }
            obj = *(u32 *)(D_8015C008 + o);
            if ((key & PSX_TAG_ADDR_MASK) == (obj & PSX_TAG_ADDR_MASK)) {
                *(u16 *)(D_8015C006 + o) = *(u16 *)(PS1_P(u8, *(u32 *)(PS1_P(u8, obj) + 0x18)) + 2);
                break;
            }
        }
    }
    func_8003A480();
    func_8003A538();
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003A3B4);
#endif

extern s8 D_80098858, D_80098859[], D_8009885A[], D_8009885C[], D_8009885D[], D_8009885E[], D_80098860[], D_80098861[], D_80098862[];
extern s16 D_80098870, D_80098872[], D_80098874[], D_80098878[], D_8009887A[], D_8009887C[], D_80098880[], D_80098882[], D_80098884[];
extern s32 D_80098900, D_80098904[], D_80098908[];

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending.
 * Objects outside the -G32 gp window are declared [] here, so FUNCTIONAL per the [] ruling (matches but for one differing line). */
/* Sets up the scene's three 3-component vectors: bound words 0x93C (and -0x93C), the 0xA0 and 0x60 byte triples, zero angles and the
 * 0xA0 word triple. The [] externs are objects outside the -G32 gp window that the original reaches through lui. */
void func_8003A480(void) {
    D_80098870 = 0x93C;
    D_80098872[0] = 0x93C;
    D_80098874[0] = 0x93C;
    D_80098878[0] = 0x93C;
    D_8009887A[0] = 0x93C;
    D_8009887C[0] = -0x93C;
    D_80098858 = 0xA0;
    D_80098859[0] = 0xA0;
    D_8009885A[0] = 0xA0;
    D_8009885C[0] = 0x60;
    D_8009885D[0] = 0x60;
    D_8009885E[0] = 0x60;
    D_80098880[0] = 0;
    D_80098882[0] = 0;
    D_80098884[0] = 0;
    D_80098860[0] = 0;
    D_80098861[0] = 0;
    D_80098862[0] = 0;
    D_80098900 = 0xA0;
    D_80098904[0] = 0xA0;
    D_80098908[0] = 0xA0;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003A480);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. */

/* Sets the GTE's back colour, light matrix (nine halfwords from D_80098870 on) and colour matrix (nine bytes from D_80098858, scaled by 16),
 * then walks the stage's list at D_8013A004: for each entry six records (the words at +0x18 of the entry's target), each a header word (size byte
 * +0, count in bits 8..13, in units of two) followed by that many eight-byte items, each handed to func_8003A918. */
void func_8003A538(void) {
    MATRIX m;
    u32 *e;
    s32 k;

    SetBackColor(D_80098900, D_80098904[0], D_80098908[0]);
    m.m[0][0] = (u16)D_80098870;
    m.m[0][1] = (u16)D_80098872[0];
    m.m[0][2] = (u16)D_80098874[0];
    m.m[1][0] = (u16)D_80098878[0];
    m.m[1][1] = (u16)D_8009887A[0];
    m.m[1][2] = (u16)D_8009887C[0];
    m.m[2][0] = (u16)D_80098880[0];
    m.m[2][1] = (u16)D_80098882[0];
    m.m[2][2] = (u16)D_80098884[0];
    SetLightMatrix(&m);
    m.m[0][0] = (u8)D_80098858 << 4;
    m.m[0][1] = (u8)D_8009885C[0] << 4;
    m.m[0][2] = (u8)D_80098860[0] << 4;
    m.m[1][0] = (u8)D_80098859[0] << 4;
    m.m[1][1] = (u8)D_8009885D[0] << 4;
    m.m[1][2] = (u8)D_80098861[0] << 4;
    m.m[2][0] = (u8)D_8009885A[0] << 4;
    m.m[2][1] = (u8)D_8009885E[0] << 4;
    m.m[2][2] = (u8)D_80098862[0] << 4;
    SetColorMatrix(&m);
    for (e = (u32 *)D_8013A004; e[0] != 0; e += 2) {
        u32 *rec = PS1_P(u32, (e[0] & PSX_TAG_ADDR_MASK) | PS1_KSEG0_BASE);

        for (k = 6; k < 12; k++) {
            u32 *hdr = PS1_P(u32, (rec[k] & PSX_TAG_ADDR_MASK) | PS1_KSEG0_BASE);
            u32 n = (hdr[0] & 0x3F00) >> 7;
            u8 *item = (u8 *)hdr + (hdr[0] & 0xFF) * 4 + 4;
            u32 j;

            for (j = 0; j < n; j += 2, item += 8) {
                func_8003A918(item);
            }
        }
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003A538);
#endif

/* Lights the models of one fixed list: the same set-up as func_8003A538 (the GTE back colour from D_80098900.., the light matrix from the halfwords at D_80098870.. and the
 * colour matrix from the bytes at D_80098858.., each colour byte times 16), then for each of the six header words at DRAW_LIST_FIRST: the header (a size byte, the item count in
 * bits 8..13) and its eight-byte items, each handed to func_8003A918 (which lights one item's primitives). No arguments, no result. Called once by the SUPPORT screen's state
 * (Support_screen_state, sub-state 3) right after the overlay's start-up; who writes the six list words is not traced.
 * Proposed name `Light_fixed_models` (behaviour: sets the light and walks the fixed list's items through the lighting function); its twin func_8003A538 would be `Light_stage_models`.
 * The rename waits for a match. */
#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by the native test src/pc/functest/func_8003A744.c (pc_functest: the calls it makes, in order, with their
 * arguments, on random data; the list's words and headers). Not matched: 34 differing lines at the best form (score 552; the permuter's best 235 in 30 minutes is not a usable
 * source): the order the colour matrix's nine stores are scheduled in, and the registers of the loop's counter and pointer (docs/hard.md). */
void func_8003A744(void) {
    MATRIX matrix;
    u32 list_no;
    u32 *list_word;

    SetBackColor(D_80098900, D_80098904[0], D_80098908[0]);
    matrix.m[0][0] = (u16)D_80098870;
    matrix.m[0][1] = (u16)D_80098872[0];
    matrix.m[0][2] = (u16)D_80098874[0];
    matrix.m[1][0] = (u16)D_80098878[0];
    matrix.m[1][1] = (u16)D_8009887A[0];
    matrix.m[1][2] = (u16)D_8009887C[0];
    matrix.m[2][0] = (u16)D_80098880[0];
    matrix.m[2][1] = (u16)D_80098882[0];
    matrix.m[2][2] = (u16)D_80098884[0];
    SetLightMatrix(&matrix);
    matrix.m[0][0] = (u8)D_80098858 << 4;
    matrix.m[0][1] = (u8)D_8009885C[0] << 4;
    matrix.m[0][2] = (u8)D_80098860[0] << 4;
    matrix.m[1][0] = (u8)D_80098859[0] << 4;
    matrix.m[1][1] = (u8)D_8009885D[0] << 4;
    matrix.m[1][2] = (u8)D_80098861[0] << 4;
    matrix.m[2][0] = (u8)D_8009885A[0] << 4;
    matrix.m[2][1] = (u8)D_8009885E[0] << 4;
    matrix.m[2][2] = (u8)D_80098862[0] << 4;
    SetColorMatrix(&matrix);
    list_word = MEMMAP_PTR(DRAW_LIST_FIRST);
    for (list_no = 6; list_no < 12; list_no++, list_word++) {
        u32 *header = PS1_KUSEG_P(u32, *list_word & PSX_TAG_ADDR_MASK);
        u32 header_word = header[0];
        u32 twice_count;
        u8 *item;
        u32 item_no;

        twice_count = (header_word & 0x3F00) >> 7;
        item = (u8 *)header + ((header_word & 0xFF) * 4 + 4); /* PS1-layout: the header's size byte counts words, the items follow it */

        for (item_no = 0; item_no < twice_count; item_no += 2, item += 8) { /* PS1-layout: eight-byte items */
            func_8003A918(item);
        }
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003A744);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. */
/* An item (+4: a primitive count in the top byte, the address of the primitive array below it): lights each 16-byte primitive: a flags
 * word (skipped when bit 26 is set and bit 24 is clear), then three packed corners (signed bytes, the y bytes negated); the face normal (the cross
 * product of two edges, scaled down to keep its largest component under 0x6883, then VectorNormal) goes through NormalColorCol with a
 * mid-grey colour and the result replaces the low 24 bits of the flags word. */
void func_8003A918(u8 *item) {
    SVECTOR v[3];
    CVECTOR in, out;
    VECTOR e1, e2, n, ns;
    u32 w = *(u32 *)(item + 4); /* PS1-layout */
    u32 cnt = w >> 24;
    u32 *prim = PS1_P(u32, (w & PSX_TAG_ADDR_MASK) | PS1_KSEG0_BASE);

    in.r = 0x80;
    in.g = 0x80;
    in.b = 0x80;
    in.cd = 0;
    for (; cnt != 0; cnt--, prim += 4) {
        u32 flags = prim[0];
        u32 a, b, c;
        s32 ax, m, s;

        if ((flags & 0x05000000) == 0x04000000) {
            continue;
        }
        a = prim[1];
        b = prim[2];
        c = prim[3];
        v[0].vx = (s8)a;
        v[0].vy = -(s32)((a >> 8) & 0xFF);
        v[0].vz = (s8)(a >> 16);
        v[1].vx = (s8)(a >> 24);
        v[1].vy = -(s32)(b & 0xFF);
        v[1].vz = (s8)(b >> 8);
        v[2].vx = (s8)(b >> 16);
        v[2].vy = -(s32)(b >> 24);
        v[2].vz = (s8)c;
        e1.vx = v[1].vx - v[0].vx;
        e1.vy = v[1].vy - v[0].vy;
        e1.vz = v[1].vz - v[0].vz;
        e2.vx = v[2].vx - v[0].vx;
        e2.vy = v[2].vy - v[0].vy;
        e2.vz = v[2].vz - v[0].vz;
        OuterProduct0(&e1, &e2, &n);
        ax = n.vx < 0 ? -n.vx : n.vx;
        m = (n.vy < 0 ? -n.vy : n.vy) < ax ? n.vx : n.vy; /* the larger of x and y by magnitude */
        if ((n.vz < 0 ? -n.vz : n.vz) >= (m < 0 ? -m : m)) {
            m = n.vz;
        }
        if (m < 0) {
            m = -m;
        }
        s = 0;
        if (m >= 0x6883) {
            do {
                m >>= 1;
                s++;
            } while (m >= 0x6883);
        }
        ns.vx = n.vx >> s;
        ns.vy = n.vy >> s;
        ns.vz = n.vz >> s;
        VectorNormal(&ns, &e1);
        v[0].vx = e1.vx;
        v[0].vy = e1.vy;
        v[0].vz = e1.vz;
        NormalColorCol(&v[0], &in, &out);
        prim[0] = (out.r | (out.g << 8) | (out.b << 16)) | ((flags >> 24) << 24);
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003A918);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by the functest (src/pc/functest/func_8003AC24.c). Matching stopped; this source differs by 15 lines
 * (C 108 bytes, original 120; an earlier variant reached 13 lines and 116 bytes, the permuter's best score 165 in 27 minutes, and was not kept): the asm
 * tests the first node, then sets up the walk, and keeps the byte offset in one register beside the record pointer in another; cc1 reduces the node loads
 * to a second pointer or hoists the walk's set-up above the first test. */
/* The node address the stage's HED table (include/stagedata.h, STAGE_HED) pairs with the key arg0: the first record whose key word equals it, going on
 * while the node word of the next record is not 0 (the {0, 0} terminator) and not past 0x800 records; 0 when there is none. */
s32 func_8003AC24(s32 arg0) {
    HedRecord *h = (HedRecord *)MEMMAP_PTR(STAGE_HED);
    u32 i;

    for (i = 0; h[i].node != 0; i++) {
        if (i >= 0x800) {
            return 0;
        }
        if ((s32)h[i].key == arg0) {
            return (s32)h[i].node;
        }
    }
    return 0;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003AC24);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by the functest (src/pc/functest/func_8003AC9C.c). Not matched: 2 differing lines, the operand order of the two
 * `addu at,s0,at` that form the address of the record's word (aspsx gives `addu at,s0,at`, gas expands `sym($reg)` as `addu at,at,s0`; the same class as st05's
 * func_801008F4 and st00's func_80115B64, docs/hard.md). Replaces the address word of record `slot` of D_8015C008 (the IDX records, 12 bytes each) with the node
 * address func_8003AC24 finds for `key` (0 when the key is not in the HED table) and returns the word it replaced. */
s32 func_8003AC9C(s32 slot, s32 key) {
    s32 o = slot * 12;
    s32 old = *(s32 *)(D_8015C008 + o);

    *(s32 *)(D_8015C008 + o) = func_8003AC24(key);
    return old;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003AC9C);
#endif

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003ACF4);

extern u8 D_800C1B75[]; /* the stage 6 timer set-up request, the byte after the word D_800C1B74 (scene.h) starts (func_8003B5B4 clears it); outside the gp window */
extern u32 D_80089F64[], D_80089F68[], D_80089F6C[], D_80089F70[], D_80089F74[], D_80089F78[]; /* outside the gp window: [] */
void func_8003B8B0(u32 *rec, u32 limit, u32 tag, s32 stage, s32 flag);
void func_8003BA58(u32 *rec, u32 limit, u32 tag, s32 stage);
s32 func_8003B360(s32 rec);
s32 func_8003B540(s32 stage, s32 rec, s32 state);
extern s8 Game_stage[], D_80089F04[];
extern u8 D_80097D74[][7]; /* seven states for each of the four levels, used by func_8003BA58; the rows are seven bytes wide (`[level][i]`) because that is the form the permuter found at score 0 for the last loop */
extern s32 D_800BD3B8[]; /* per group, 0x80 words of 2-bit choices for the 16 records of a block (0x200 bytes a group) */

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending.
 * Objects outside the -G32 gp window are declared [] here, so FUNCTIONAL per the [] ruling. */
extern u32 D_80089F24[]; /* 16 words, each turned into a table entry by func_8003AC24 */
extern s16 D_8015D554[], D_8015D7A0[]; /* two vectors of three halfwords in the stage window */
s32 func_8003AC24(s32 arg0);
s32 func_8003B2D4(s32 arg0, s32 arg1);
void func_8003B5B4(void);

/* Picks, for each of the 0x800 records of D_8015C008 (see func_8003A3B4; it stops at the first record whose address word is 0), one of four
 * table entries: a 2-bit choice from the stage's choice words (0 and 3: none; 1 and 2: sets the record's halfword to 0x64 / 0xC8 and its word
 * to an entry of the 16-entry table built from D_80089F24 by func_8003AC24, the group from bits 15..14 of the word the object's pointer +0x18
 * names, the choice by the choice and by whether the object is a 0x8100xxxx-tagged one in stage 5 or 6). Before that, in stage 6, two
 * vectors in the stage window are set from func_8003B2D4's answers for 0x1C7 and 0x1F8. The first record's word is 1 during the walk and
 * 0 after it. Nothing runs when the stage's group byte D_80089F04 is negative. */
void func_8003AD14(void) {
    s32 tbl[16];
    s32 stage, grp, i, g, s4, n, o, k, sel;
    u32 bits, obj;
    s32 tagged;
    u32 *p;

    if (*(u16 *)D_800C1B74 != 0) { /* PS1-layout: the low halfword of the word D_800C1B74, the bytes D_800C1B74 / D_800C1B75 */
        func_8003B5B4();
    }
    stage = Game_stage[0];
    grp = D_80089F04[stage];
    if (grp < 0) {
        return;
    }
    *(u32 *)D_8015C008 = 1;
    for (i = 0; i < 16; i++) {
        tbl[i] = func_8003AC24(D_80089F24[i]);
    }
    if (Game_stage[0] == 6) {
        if ((u32)(func_8003B2D4(6, 0x1C7) - 1) < 2) {
            D_8015D554[0] = -0x1200;
            D_8015D554[1] = -0x300;
            D_8015D554[2] = 0xA00;
        } else {
            D_8015D554[0] = -0x11F0;
            D_8015D554[1] = -0x300;
            D_8015D554[2] = 0xA10;
        }
        if ((u32)(func_8003B2D4(6, 0x1F8) - 1) < 2) {
            D_8015D7A0[0] = 0x2000;
            D_8015D7A0[1] = -0x300;
            D_8015D7A0[2] = 0xE00;
        } else {
            D_8015D7A0[0] = 0x2010;
            D_8015D7A0[1] = -0x300;
            D_8015D7A0[2] = 0xE10;
        }
    }
    for (g = 0; g < 0x800; g += 16) {
        bits = D_800BD3B8[grp * 0x80 + (g >> 4)];
        for (s4 = 0; s4 < 16; s4++) {
            n = g + s4;
            o = n * 12; /* PS1-layout */
            obj = *(u32 *)(D_8015C008 + o);
            if (obj == 0) {
                return;
            }
            if (n == 0) {
                continue;
            }
            sel = (bits >> (s4 * 2)) & 3;
            if (sel == 0) {
                *(u16 *)(D_8015C006 + o) = 0;
            } else if (sel == 1 || sel == 2) {
                *(u16 *)(D_8015C006 + o) = sel == 1 ? 0x64 : 0xC8;
                tagged = (u32)(stage - 5) < 2 && (*PS1_P(u32, obj) >> 16) == 0x8100; /* the object's tag halfword */
                p = PS1_P(u32, (*(u32 *)(PS1_P(u8, obj) + 0x18) & 0x7FFFFF) | PS1_KSEG0_BASE); /* a stored address, low 23 bits */
                k = (p[0] >> 14) & 3;
                if (sel == 1) {
                    *(s32 *)(D_8015C008 + o) = tagged ? tbl[k] : tbl[k + 8];
                } else {
                    *(s32 *)(D_8015C008 + o) = tagged ? tbl[k + 4] : tbl[k + 12];
                }
            }
        }
    }
    *(u32 *)D_8015C008 = 0;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003AD14);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked by the native test src/pc/functest/func_8003B140.c (pc_functest). Not matched: the asm reads the word at the 24-bit address
 * (obj+0x18 & 0xFFFFFF) with no KSEG0 bit (KUSEG, which the PC's address translation refuses), so the C ors PS1_KSEG0_BASE in, one more instruction.
 * The twin of func_8003AD14's walk over the 0x800 records of D_8015C008 (it stops at the first record whose address word is 0), for the stage's
 * group of 2-bit words D_800BD3B8: for each record but the first, the object's flag word (the word at the address stored at the object's +0x18) with a bit in its
 * top nibble leaves the record's 2-bit choice alone unless the record's halfword (+6) has no bit in 0xFFF, which clears it; a flag word with an empty top nibble sets
 * the choice to 3. The first record's word is 1 during the walk and 0 after a complete one (an early stop leaves the 1). Runs func_8003BC44 first; nothing
 * else runs when the stage's group byte D_80089F04 is negative. */
void func_8003BC44(void);
void func_8003B140(void) {
    s32 grp, g, s, n, o;
    u32 bits, w;
    u32 *base;

    func_8003BC44();
    grp = D_80089F04[Game_stage[0]];
    if (grp < 0) {
        return;
    }
    *(u32 *)D_8015C008 = 1;
    base = (u32 *)&D_800BD3B8[grp * 0x80];
    for (g = 0; g < 0x800; g += 16) {
        bits = base[g >> 4];
        for (s = 0; s < 16; s++) {
            n = g + s;
            o = n * 12; /* PS1-layout */
            if (*(u32 *)(D_8015C008 + o) == 0) {
                return;
            }
            if (n != 0) {
                w = *PS1_P(u32, (*(u32 *)(PS1_P(u8, *(u32 *)(D_8015C008 + o)) + 0x18) & PSX_TAG_ADDR_MASK) | PS1_KSEG0_BASE);
                if ((w & 0xF0000000) == 0) {
                    bits |= 3 << (s * 2);
                } else if ((*(u16 *)(D_8015C006 + o) & 0xFFF) == 0) {
                    bits &= ~(3 << (s * 2));
                }
            }
        }
        base[g >> 4] = bits;
    }
    *(u32 *)D_8015C008 = 0;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003B140);
#endif

extern s32 D_800BE1B4[], D_800B6230[], D_800BD3B8[]; /* a 0x380-word buffer ends at D_800BE1B8; extents unknown */

void func_8003B278(s32 arg0) {
    s32 *p;
    s32 n;

    if (arg0 == 0) {
        s32 fill = -1;

        n = 0x37F;
        p = D_800BE1B4;
        do {
            *p-- = fill;
        } while (--n >= 0);
    } else {
        func_800176DC(D_800B6230, D_800BD3B8, 0x70);
    }
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003B2D4);

/* The choice recorded for the stage window record `rec` (a 2-bit field in the group's bitmap D_800BD3B8, set by func_8003B540): -1 for no record or no group in this stage, 0 when the record's
 * object halfword has no id (its low 12 bits), else the choice 0..3. */
s32 func_8003B360(s32 rec) {
    s32 grp;
    u8 *row;
    u32 word;

    if (rec < 0) {
        return -1;
    }
    grp = D_80089F04[Game_stage[0]];
    if (grp < 0) {
        return -1;
    }
    if ((*(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX) + 6 + rec * 12) & 0xFFF) != 0) { /* PS1-layout: the halfword at +6 of record rec */
        row = (u8 *)D_800BD3B8 + ((u32)grp << 9);
        word = *((u32 *)row + (rec >> 4));
        switch ((word >> ((rec & 0xF) * 2)) & 3) {
        case 1:
            return 1;
        case 0:
            return 0;
        case 2:
            return 2;
        case 3:
            return 3;
        default:
            return -1;
        }
    }
    return 0;
}


extern s8 Game_stage[], D_80089F04[];
extern s32 D_800BD3B8[]; /* per group, 0x80 words of 2-bit choices for the 16 records of a block (0x200 bytes a group) */

/* The stage's 2-bit choice for record `arg0` (the word D_800BD3B8[group * 0x80 + (arg0 >> 4)], the pair arg0 & 15 of it), returned as it is (0..3);
 * -1 for a negative record number or a negative group byte. */
s32 func_8003B420(s32 arg0) {
    s32 grp;
    u32 v;
    u32 *q;
    u32 w;

    if (arg0 < 0) {
        return -1;
    }
    grp = D_80089F04[Game_stage[0]];
    if (grp < 0) {
        return -1;
    }
    q = (u32 *)((u8 *)D_800BD3B8 + (grp << 9)); /* PS1-layout: a group is 0x200 bytes */
    w = q[arg0 >> 4];
    v = (w >> ((arg0 & 0xF) * 2)) & 3;
    switch (v) {
    case 0:
        return 0;
    case 1:
        return 1;
    case 2:
        return 2;
    case 3:
        return 3;
    default:
        return -1;
    }
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003B4BC);

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked by the native test src/pc/functest/func_8003B540.c (pc_functest). Not matched: the best C found (the permuter reached 15 of 35) keeps the group row and the word
 * address in other registers than the original (docs/hard.md, m7-userpath47). */
/* Sets the 2-bit choice of the stage window record `rec` to `state` (not masked: a state above 3 reaches the neighbouring pairs) in the stage's group of D_800BD3B8; returns 1, or -1 for a
 * negative record or a stage without a group. */
s32 func_8003B540(s32 stage, s32 rec, s32 state) {
    u8 *row;
    u32 *word;
    s32 sh;

    if (rec < 0) {
        return -1;
    }
    stage = D_80089F04[stage];
    if (stage < 0) {
        return -1;
    }
    row = (u8 *)D_800BD3B8 + ((u32)stage << 9); /* PS1-layout: a group is 0x200 bytes */
    word = (u32 *)row + (rec >> 4);
    sh = (rec & 0xF) * 2;
    *word = (*word & ~(3 << sh)) | ((u32)state << sh);
    return 1;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003B540);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: this routine is compiled with absolute (non-gp, `lui` at every use) addressing, as at -G0, inside this -G32 unit: the flags D_800C1B74 / D_800C1B75 are read and stored with their own
 * `lui` each, where any declaration that keeps them out of the gp window here (an array, a record over 32 bytes under an asm label) has the address CSE'd into one register, and the answer's compares come
 * out as a range test (`sltiu`) instead of the original's `slti` pair; the registers of the loop counters differ too (docs/hard.md, m7-userpath47). A -G0 block for it needs the user's approval (D1). */
/* The stage 5 and 6 timers' set-up (func_8003AD14 calls it when either of the bytes D_800C1B74 / D_800C1B75 is set): in stage 5 (and then, with its own copy of everything, in stage 6)
 * and when its byte is set, clears the byte, sets three of the stage window's flag records with func_8003B8B0 (and func_8003BA58 for the first in stage 6), then walks the records of
 * D_8015C008 from 1 (it stops at the first record without an object address) and, for each whose object's word has the tag the stage names (D_80089F68 / D_80089F78), asks func_8003B360 for its
 * answer: 1 gives the state 2, 2 and 3 the state 3, any other the state 1 for as many records as the counter allows (D_800C1B48 / 150 in stage 5, D_800C1B4C / 180 in stage 6; each one
 * takes one off the byte D_800C1B76 / D_800C1B77 and 0x96 / 0xB4 off the word D_800C1B48 / D_800C1B4C) and 0 for the rest; func_8003B540 gets the stage, the record and the state. */
void func_8003B5B4(void) {
    s32 i, record_offset, sel, remaining_units, ans;
    u32 tag;
    s8 *stage_byte;

    if ((u32)((u8)Game_stage[0] - 5) < 2) {
        if (Game_stage[0] == 5 && ((u8 *)D_800C1B74)[0] != 0) { /* PS1-layout: the low byte of the word */
            ((u8 *)D_800C1B74)[0] = 0; /* PS1-layout */
            func_8003B8B0((u32 *)(Game_stage - 0x1C), 0xC8, D_80089F64[0], 5, 0x240); /* PS1-layout: the records ahead of Game_stage */
            stage_byte = Game_stage + 0x16;
            tag = D_80089F68[0];
            remaining_units = ((u32 *)D_800C1B48)[0] / 150; /* unsigned */
            record_offset = 0xC;
            for (i = 1; i < 0x800; i++, record_offset += 0xC) {
                u32 obj = *(u32 *)(D_8015C008 + record_offset);

                if (obj == 0) {
                    break;
                }
                if ((*PS1_P(u32, obj) & 0xFFFF0000) == tag) {
                    sel = 0;
                    ans = func_8003B360(i);
                    if (ans == 1) {
                        sel = 2;
                    } else if (ans < 2 || ans >= 4) {
                        if (remaining_units != 0) {
                            remaining_units--;
                            sel = 1;
                            stage_byte[0]--; /* PS1-layout */
                            *(s32 *)(stage_byte - 0x2E) -= 0x96;
                        }
                    } else {
                        sel = 3;
                    }
                    func_8003B540(5, i, sel);
                }
            }
        }
        if (Game_stage[0] == 6 && D_800C1B75[0] != 0) {
            D_800C1B75[0] = 0;
            func_8003BA58((u32 *)(Game_stage - 0x28), 0x1F4, D_80089F6C[0], 6);
            func_8003B8B0((u32 *)(Game_stage - 0x24), 0xC8, D_80089F70[0], 6, 0x23E);
            func_8003B8B0((u32 *)(Game_stage - 0x20), 0xFA, D_80089F74[0], 6, 0x23F);
            stage_byte = Game_stage + 0x17;
            tag = D_80089F78[0];
            remaining_units = ((u32 *)D_800C1B4C)[0] / 180; /* unsigned */
            record_offset = 0xC;
            for (i = 1; i < 0x800; i++, record_offset += 0xC) {
                u32 obj = *(u32 *)(D_8015C008 + record_offset);

                if (obj == 0) {
                    break;
                }
                if ((*PS1_P(u32, obj) & 0xFFFF0000) == tag) {
                    sel = 0;
                    ans = func_8003B360(i);
                    if (ans == 1) {
                        sel = 2;
                    } else if (ans < 2 || ans >= 4) {
                        if (remaining_units != 0) {
                            remaining_units--;
                            sel = 1;
                            stage_byte[0]--; /* PS1-layout */
                            *(s32 *)(stage_byte - 0x2B) -= 0xB4;
                        }
                    } else {
                        sel = 3;
                    }
                    func_8003B540(6, i, sel);
                }
            }
        }
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80037534", func_8003B5B4);
#endif

/* Arms the stage-window record `rec` (a word counter) for the scene flags `flag`..`flag + 6`: the counter's size against the limit gives a level (0 empty, 1 up to half the limit, 2 below the limit,
 * 3 the limit or more), and the walk over the records of D_8015C008 from 1 (it stops at the first record without an object address) hands func_8003B540 the level for each record whose object's word
 * has the tag. The first such record asks func_8003B360 and the answer moves the level: 1 caps it at 2, 2 caps it at 3 (when it was 3 takes the limit off the counter and sets the scene flag
 * flag + 6), 3 ends everything, any other lowers a non-zero level to 1. After the walk sets the scene flag `flag` for the levels below 3, else clears it. */
void func_8003B8B0(u32 *rec, u32 limit, u32 tag, s32 stage, s32 flag) {
    s32 record_offset, ans, first;
    u32 i, level, count, obj;

    count = rec[0];
    if (count == 0) {
        level = 0;
    } else if (count <= (limit >> 1)) {
        level = 1;
    } else {
        level = 3;
        if (count < limit) {
            level = 2;
        }
    }
    i = 1;
    first = 1;
    record_offset = 0xC;
    for (; i < 0x800; i++, record_offset += 0xC) {
        obj = *(u32 *)((u8 *)MEMMAP_PTR(STAGE_IDX) + 8 + record_offset); /* PS1-layout: the node word of record i, record_offset = 12 * i */
        if (obj == 0) {
            return;
        }
        if ((*PS1_P(u32, obj) & 0xFFFF0000) == tag) {
            if (first) {
                first = 0;
                /* The answer dispatch is written as gotos: the asm tests 1, then < 2, then 2, then 3, and lays the arms out as default, 1, 2; this is the form that reproduces both orders. */
                ans = func_8003B360(i);
                if (ans == 1) {
                    goto one;
                }
                if (ans < 2) {
                    goto dflt;
                }
                if (ans == 2) {
                    goto two;
                }
                if (ans == 3) {
                    return;
                }
            dflt:
                if (level != 0) {
                    level = 1;
                }
                goto done;
            one:
                if (level >= 2) {
                    level = 2;
                }
                goto done;
            two:
                if (level >= 3) {
                    level = 3;
                    rec[0] = rec[0] - limit;
                    func_8001DA8C(flag + 6);
                }
            done:;
            }
            func_8003B540(stage, i, level);
        }
    }
    if (level < 3) {
        func_8001DA8C(flag);
    } else {
        func_8001DCD0(flag);
    }
}

/* The stage 6 twin of func_8003B8B0 for the record `rec` and the scene flags 0x243 (counter taken off) / 0x23D (set below level 3, else cleared): the same level from the counter against `limit`, the
 * same walk with the first tagged record asking func_8003B360, but the walk ends at the first record without an object address and then goes on, and a tagged record's object also names a slot (bits
 * 15..8 of its word) in a seven-entry list of records; the first record whose object's first word is 0x40400 asks. After the walk func_8003B540 gets each listed record with the level's seven states of
 * D_80097D74. */
void func_8003BA58(u32 *rec, u32 limit, u32 tag, s32 stage) {
    u32 tbl[7];
    u32 *node_word;
    u32 i, level, count, object_word;
    s32 first, ans;

    count = rec[0];
    if (count == 0) {
        level = 0;
    } else if (count <= (limit >> 1)) {
        level = 1;
    } else {
        level = 3;
        if (count < limit) {
            level = 2;
        }
    }
    i = 1;
    first = 1;
    node_word = &((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[1].node;
    for (; i < 0x800; i++, node_word += 3) {
        if (*node_word == 0) {
            break;
        }
        object_word = *PS1_P(u32, *node_word);
        if ((object_word & 0xFFFF0000) == tag) {
            tbl[(object_word >> 8) & 0xFF] = i;
            if (*PS1_P(u32, *node_word) == 0x40400 && first) {
                first = 0;
                /* The same goto dispatch as func_8003B8B0 (the asm's order of tests and arms). */
                ans = func_8003B360(i);
                if (ans == 1) {
                    goto one;
                }
                if (ans < 2) {
                    goto dflt;
                }
                if (ans == 2) {
                    goto two;
                }
                if (ans == 3) {
                    return;
                }
            dflt:
                if (level != 0) {
                    level = 1;
                }
                goto done;
            one:
                if (level >= 2) {
                    level = 2;
                }
                goto done;
            two:
                if (level >= 3) {
                    level = 3;
                    rec[0] = rec[0] - limit;
                    func_8001DA8C(0x243);
                }
            done:;
            }
        }
    }
    for (i = 0; i < 7; i++) {
        func_8003B540(6, tbl[i], D_80097D74[level][i]);
    }
    if (level < 3) {
        func_8001DA8C(0x23D);
    } else {
        func_8001DCD0(0x23D);
    }
}

extern s8 Game_stage[];
extern s32 D_80089F7C[], D_80089F80[], D_80089F84[], D_80089F88[], D_80089F8C[], D_80089F90[]; /* six words in the stage-5 and stage-6 set-up; extents unknown */
void func_8003BD0C(u8 *arg0, s32 arg1);
void func_8003BDC0(u8 *arg0, s32 arg1, u32 arg2);

/* Stage 5 and 6 set-up: in stage 5 passes D_80089F7C to func_8003BD0C at Game_stage - 0x1C and D_80089F80 to func_8003BDC0 at Game_stage + 0x16 (mask 0x8FFF0000);
 * in stage 6 three words to func_8003BD0C at Game_stage - 0x28, - 0x24, - 0x20 and one to func_8003BDC0 at Game_stage + 0x17. Other stages: nothing. */
void func_8003BC44(void) {
    if ((u32)((u8)Game_stage[0] - 5) < 2) {
        if (Game_stage[0] == 5) {
            func_8003BD0C((u8 *)Game_stage - 0x1C, D_80089F7C[0]);
            func_8003BDC0((u8 *)Game_stage + 0x16, D_80089F80[0], 0x8FFF0000);
        }
        if (Game_stage[0] == 6) {
            func_8003BD0C((u8 *)Game_stage - 0x28, D_80089F84[0]);
            func_8003BD0C((u8 *)Game_stage - 0x24, D_80089F88[0]);
            func_8003BD0C((u8 *)Game_stage - 0x20, D_80089F8C[0]);
            func_8003BDC0((u8 *)Game_stage + 0x17, D_80089F90[0], 0x8FFF0000);
        }
    }
}

/* Walks the records from 1 (the walk of func_8003B140; it stops at the first record whose address word is 0): the first record whose object's flag word
 * (the word at the stored address) has the high half `arg1` and whose halfword (+6) is 0 and for which func_8003B420 answers positive stores 0 at `arg0` and ends. */
void func_8003BD0C(u8 *arg0, s32 arg1) {
    u32 n;
    s16 *p; /* PS1-layout: the cursor sits on the record's halfword d (+6); its node word (+8) follows it */
    u32 mask;

    n = 1;
    mask = 0xFFFF0000;
    for (p = (s16 *)&((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[1].d; n < 0x800; n++, p += 6) {
        u32 node = ((IdxRecord *)(p - 3))->node;

        if (node == 0) {
            break;
        }
        if ((*PS1_P(u32, node) & mask) == arg1 && *p == 0) {
            if (func_8003B420(n) > 0) {
                *(s32 *)arg0 = 0;
                break;
            }
        }
    }
}

/* Counts, at `arg0` (a byte, cleared first), the records from 1 on (up to the first whose address word is 0) whose object's flag word (the word at the stored
 * address) has the high half `arg1` or `arg2` and whose halfword (+6) is 0. */
void func_8003BDC0(u8 *arg0, s32 arg1, u32 arg2) {
    u32 n;
    s16 *p; /* PS1-layout: as in func_8003BD0C */
    u32 mask;

    *arg0 = 0;
    n = 1;
    mask = 0xFFFF0000;
    for (p = (s16 *)&((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[1].d; n < 0x800; n++, p += 6) {
        u32 node = ((IdxRecord *)(p - 3))->node;
        u32 hi;

        if (node == 0) {
            break;
        }
        hi = *PS1_P(u32, node) & mask;
        if ((hi == arg1 || hi == arg2) && *p == 0) {
            (*arg0)++;
        }
    }
}

void func_8003BE38(void) {
}
