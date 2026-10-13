#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "gte.h"
#include "psyq/libgte.h"
#include "psyq/libetc.h"
#include "psyq/libc.h"
#include "actoranim.h"
#include "playerpos.h"
#include "movecheck.h"
#include "actorhelpers.h"
#include "plwork.h"
#include "nearobj.h"

extern s32 D_800988E0[], D_80098798[]; /* [] for the NON_MATCHING link (outside the gp window) */

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. */
extern s32 D_80097D08;
extern u8 D_800A2F4E[], D_80097D00[]; /* D_800A2F4E: the 12-byte records of the pairing below (PS1-layout) */
extern s32 D_800D9BE4[], D_800D9BF4[], D_800D9BF8[];
void func_80034EB8(void);
u32 func_800358F0(u8 *arg0); /* the PS1 address of an object, 0 for none */
void func_800346AC(u32 *pi, u32 *pj, s16 *keep); /* keep: the 4 halfwords of func_800346AC's stack slots +8..+0xE, see there */

/* Runs func_80034EB8 and func_800358F0 (its result goes to D_80097D08), then, when D_800988E0 (the record count, cleared here) is 2 or more,
 * pairs every record i with every later j: when the table D_80097D00 lets the class (halfword +0 >> 13) of i, shifted by the class of j,
 * set bit 7 and the high bytes of the words at +2 differ, calls func_800346AC with the two indices (it may move them). The frame counts
 * of the two passes (VSync(1) differences) go to D_800D9BF4 and D_800D9BF8. The loop calls func_800346AC at one stack depth with no other call in between, so
 * the asm's call leaves its A1 slots (+8..+0xE of its frame, written only when the first record is merged) for the next call: keep carries them through the
 * loop; at the start of a pass they hold whatever the earlier callees at that depth (VSync, func_80034EB8, func_800358F0) left, taken as 0 here. */
void func_8003450C(void) {
    u32 i, j;
    u32 n;
    s16 keep[4];

    D_800D9BE4[0] = VSync(1);
    func_80034EB8();
    D_80097D08 = func_800358F0(D_800B51B0);
    n = D_800988E0[0];
    D_800988E0[0] = 0;
    if (n < 2) {
        return;
    }
    D_800D9BF4[0] = (VSync(1) - D_800D9BE4[0]) & 0xFFFF;
    keep[0] = keep[1] = keep[2] = keep[3] = 0;
    for (i = 0; i < n - 1; i++) {
        for (j = i + 1; j < n; j++) {
            u32 ci = *(u16 *)(D_800A2F4E + i * 12) >> 13; /* PS1-layout */
            u32 cj = *(u16 *)(D_800A2F4E + j * 12) >> 13;

            if (((D_80097D00[ci] << cj) & 0x80) != 0
                && (*(u32 *)(D_800A2F4E + 2 + i * 12) >> 24) != (*(u32 *)(D_800A2F4E + 2 + j * 12) >> 24)) {
                func_800346AC(&i, &j, keep);
            }
        }
    }
    D_800D9BF8[0] = (VSync(1) - D_800D9BE4[0]) & 0xFFFF;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8003450C", func_8003450C);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by the pc_functest test of this function (model and literal rows over one memory image); no match was
 * found (docs/hard.md). The two records i = *pi and j = *pj of D_800A2F48 (the second record of a pair is the next one when the flag halfword's bits 10..9
 * are set) are two spheres whose radius is the flag halfword's low 9 bits times 4. When the boxes of the first points do not overlap by the three unsigned
 * compares, each merged record's index is advanced and the function returns. Otherwise the segments (the record and, when merged, the next one) are walked in
 * eighths: t1 (steps of 8 >> bitsA, or 9 for no merge) along the first, t3 (steps of 8 >> bitsB) along the second, the interpolated centres' distance
 * (each component / 8, truncating) against the interpolated radius (/ 8); the first sample with radius^2 >= distance^2 (32-bit wrapping sums, signed compare)
 * ORs the other record's top byte into the word at the object address of the record (low 23 bits of its link word), adds the other's low halfword unless
 * bit (7 - class of the other) of the third byte of the own object's G word is set, and, when the link has bit 0x800000, stores at +8, +0xA, +0xC the second
 * record's centre difference (merged) or the interpolated centre (halfwords) and at +0xE 0 / 1; then the same for the first record. The interpolated centre of
 * the second half uses the weights (t4, t3) of the SECOND record's walk for the first record's two points too, as the asm does. The first record's second point
 * (A1) lives in stack slots +8..+0xE that the asm writes only when that record is merged and never clears: when it is not merged the slots keep what the
 * previous call at the same stack depth left (func_8003450C's loop makes no other call between two calls), and that is read in the centre when the second
 * record is merged and t3 is not 0. `keep` stands for those slots (x, y, z, w; owned by the caller for the length of one pass of its loop): loaded into A1 at
 * entry, written where the asm writes the slots (the merged branch, not on the separated return and not by a miss), so a call without a merge sees the last
 * merged one's endpoint. Its value at the first call of a pass is stack residue of the earlier callees (not reproducible: it depends on the stack use of
 * VSync, func_80034EB8, func_800358F0): the caller passes 0. The second record's slots (+0x18..) are never read with a nonzero weight when it is not merged. */
typedef struct {
    s16 x, y, z, w;
} NearPt;

void func_800346AC(u32 *pi, u32 *pj, s16 *keep) {
    NearPt a0, a1, b0, b1;
    u32 fa, fb, ma, mb, lim, link, gi, gj, word, cls;
    s32 sa, sb, reach, stepA, stepB, t1, t3, t4, t5, dx, dy, dz, r;
    u8 *obj;

    a1.x = keep[0];
    a1.y = keep[1];
    a1.z = keep[2];
    a1.w = keep[3];
    b1.x = b1.y = b1.z = b1.w = 0;
    a0 = *(NearPt *)&D_800A2F48[*pi];
    b0 = *(NearPt *)&D_800A2F48[*pj];
    fa = (u16)a0.w;
    fb = (u16)b0.w;
    sa = fa & 0x1FF;
    sb = fb & 0x1FF;
    reach = (sa + sb) * 4;
    lim = (u32)reach * 2;
    ma = (fa & 0x600) >> 9;
    mb = (fb & 0x600) >> 9;
    a0.w = sa * 4;
    b0.w = sb * 4;
    if (lim < (u32)(a0.x - b0.x + reach) || lim < (u32)(a0.y - b0.y + reach) || lim < (u32)(a0.z - b0.z + reach)) {
        if (ma != 0) {
            *pi += 1;
        }
        if (mb != 0) {
            *pj += 1;
        }
        return;
    }
    stepA = 9;
    if (ma != 0) {
        a1.x = D_800A2F48[*pi + 1].x;
        a1.y = D_800A2F48[*pi + 1].y;
        a1.z = D_800A2F48[*pi + 1].z;
        a1.w = (D_800A2F48[*pi + 1].flags & 0x1FF) * 4;
        keep[0] = a1.x;
        keep[1] = a1.y;
        keep[2] = a1.z;
        keep[3] = a1.w;
        stepA = 8 >> ma;
        *pi += 1;
    }
    stepB = 9;
    if (mb != 0) {
        b1.x = D_800A2F48[*pj + 1].x;
        b1.y = D_800A2F48[*pj + 1].y;
        b1.z = D_800A2F48[*pj + 1].z;
        b1.w = (D_800A2F48[*pj + 1].flags & 0x1FF) * 4;
        stepB = 8 >> mb;
        *pj += 1;
    }
    for (t1 = 0; t1 < 9; t1 += stepA) {
        t5 = 8 - t1;
        t4 = 8;
        for (t3 = 0; t3 < 9; t3 += stepB, t4 -= stepB) {
            dx = (a0.x * t5 + a1.x * t1 - (b0.x * t4 + b1.x * t3)) / 8;
            dy = (a0.y * t5 + a1.y * t1 - (b0.y * t4 + b1.y * t3)) / 8;
            dz = (a0.z * t5 + a1.z * t1 - (b0.z * t4 + b1.z * t3)) / 8;
            r = (a0.w * t5 + a1.w * t1 + b0.w * t4 + b1.w * t3) / 8;
            if ((s32)((u32)r * (u32)r) < (s32)((u32)dx * (u32)dx + (u32)dy * (u32)dy + (u32)dz * (u32)dz)) {
                continue;
            }
            link = D_800A2F48[*pi].link;
            gj = D_800A32E0[*pj];
            gi = D_800A32E0[*pi];
            obj = PS1_P(u8, (link & 0x7FFFFF) + PS1_KSEG0_BASE);
            memcpy(&word, obj, 4);
            word |= (gj >> 24) << 24;
            cls = D_800A2F48[*pj].flags >> 13;
            if ((s32)((gi & 0xFF0000) << (cls + 8)) >= 0) {
                word += gj & 0xFFFF;
            }
            PS1_ORDER();
            memcpy(obj, &word, 4);
            PS1_ORDER();
            if ((link & 0x800000) != 0) {
                s16 h[4];

                if (mb != 0) {
                    h[0] = b0.x - b1.x;
                    h[1] = b0.y - b1.y;
                    h[2] = b0.z - b1.z;
                    h[3] = 0;
                } else {
                    h[0] = (b0.x * t4 + b1.x * t3) / 8;
                    h[1] = (b0.y * t4 + b1.y * t3) / 8;
                    h[2] = (b0.z * t4 + b1.z * t3) / 8;
                    h[3] = 1;
                }
                memcpy(obj + 8, h, 8);
            }
            PS1_ORDER();
            link = D_800A2F48[*pj].link;
            gi = D_800A32E0[*pi];
            gj = D_800A32E0[*pj];
            obj = PS1_P(u8, (link & 0x7FFFFF) + PS1_KSEG0_BASE);
            memcpy(&word, obj, 4);
            word |= (gi >> 24) << 24;
            cls = D_800A2F48[*pi].flags >> 13;
            if ((s32)((gj & 0xFF0000) << (cls + 8)) >= 0) {
                word += gi & 0xFFFF;
            }
            PS1_ORDER();
            memcpy(obj, &word, 4);
            PS1_ORDER();
            if ((link & 0x800000) != 0) {
                s16 h[4];

                if (ma != 0) {
                    h[0] = a0.x - a1.x;
                    h[1] = a0.y - a1.y;
                    h[2] = a0.z - a1.z;
                    h[3] = 0;
                } else {
                    h[0] = (a0.x * t4 + a1.x * t3) / 8;
                    h[1] = (a0.y * t4 + a1.y * t3) / 8;
                    h[2] = (a0.z * t4 + a1.z * t3) / 8;
                    h[3] = 1;
                }
                memcpy(obj + 8, h, 8);
            }
            return;
        }
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8003450C", func_800346AC);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. A
 * handwritten asm function (GTE), no C form was tried to match. */
extern s16 D_8008994C[];     /* per mode (6 halfwords): depth limit, then x min / max and y min / max of the window */
extern s8 D_800B5320[], D_800B56E8[]; /* [] for the NON_MATCHING link (outside the gp window) */
extern u8 D_80097D02, D_80097D03;
void func_80035508(void);

#define SPAD(o) MEMMAP_PTR(SCRATCHPAD(o))
#define ABS(x) ((x) < 0 ? -(x) : (x))

/* For the player record (D_800B51B0; the loop's own test stops it after one record, as the original's does) it projects the record's position
 * (+0x14) and, over the D_800988E0 near records (joined pairs, bits 10..9 of the flag halfword, are replaced by their midpoint), keeps the two
 * records whose projection lies closest to the screen's centre column (0xA0): the first with the depth under 0x500 inside the small window
 * (x 0x83..0xBD, y 1..0xEF), the second inside the window D_8008994C for the mode (D_800B56E8 while D_800B5320 is 8) -- both deeper than the
 * player plus 0x32 and not skipped by their link record's bit 7, and the class bit from D_80097D02 / D_80097D03. Then func_80035724 is told
 * about each choice (or none) under the record's flag bits 5 and 4. The call gets the last tested point, not the kept one (as in the original). */
void func_80034EB8(void) {
    u8 *rec = D_800B51B0;
    u8 *fl = D_800B51B0 + 0x174;
    u32 n;
    s32 mode = 0;
    s32 zbase, zcur, bestA, bestB, a3, s2;
    u32 j, cls;
    u32 sxy;
    SVECTOR cur, keepA, keepB;

    func_80035508();
    n = D_800988E0[0]; /* after the call, as the asm: it zeroes the two words at +0xBC / +0xC0 of the marked objects (the counter can be one) */
    if (D_800B5320[0] == 8) {
        mode = D_800B56E8[0];
    }
    do {
        if (rec[0] & 1) {
            u32 *m = SPAD(0x08);

            bestA = 0x7FFFFFFF;
            bestB = 0x7FFFFFFF;
            s2 = -1;
            a3 = -1;
            gte_ctc2(0, m[0]);
            gte_ctc2(1, m[1]);
            gte_ctc2(2, m[2]);
            gte_ctc2(3, m[3]);
            gte_ctc2(4, m[4]);
            gte_ctc2(5, m[5]);
            gte_ctc2(6, m[6]);
            gte_ctc2(7, m[7]);
            if (fl != D_800B51B0 + 0x174) {
                cls = D_80097D03;
            } else {
                cls = D_80097D02;
            }
            gte_lwc2(0, rec, 0x14);
            gte_lwc2(1, rec, 0x18);
            gte_ld_wait();
            gte_rtps();
            zbase = ((s32)gte_mfc2(19) >> 2) + 0x32;
            j = 0;
            if (n != 0) {
                do {
                    if (((cls << (D_800A2F48[j].flags >> 13)) & 0x80) != 0) { /* the flag halfword is unsigned */
                        if ((D_800A2F48[j].flags & 0x600) != 0) {
                            cur.vx = (D_800A2F48[j].x + D_800A2F48[j + 1].x) >> 1;
                            cur.vy = (D_800A2F48[j].y + D_800A2F48[j + 1].y) >> 1;
                            cur.vz = (D_800A2F48[j].z + D_800A2F48[j + 1].z) >> 1;
                            j++;
                        } else {
                            cur = *(SVECTOR *)&D_800A2F48[j];
                        }
                        if ((*(u32 *)(PS1_P(u8, (D_800A2F48[j].link & 0x7FFFFF) + PS1_KSEG0_BASE) + 4) & 0x80) == 0) {
                            gte_lwc2(0, &cur, 0);
                            gte_lwc2(1, &cur, 4);
                            gte_ld_wait();
                            gte_rtps();
                            zcur = (s32)gte_mfc2(19) >> 2;
                            gte_swc2(14, &sxy, 0);
                            if (zbase < zcur) {
                                s32 sx = (s16)sxy, sy = (s16)(sxy >> 16);

                                if (zcur < 0x500) {
                                    if ((u16)(sx - 0x83) < 0x3B && (u16)(sy - 1) < 0xEF) {
                                        if (ABS(0xA0 - sx) < ABS(0xA0 - bestA)) {
                                            a3 = j;
                                            bestA = sx;
                                            keepA = cur;
                                        }
                                    }
                                }
                                if (zcur < D_8008994C[mode * 6] && D_8008994C[mode * 6 + 1] < sx && sx < D_8008994C[mode * 6 + 2]
                                    && D_8008994C[mode * 6 + 3] < sy && sy < D_8008994C[mode * 6 + 4]) {
                                    if (ABS(0xA0 - sx) < ABS(0xA0 - bestB)) {
                                        s2 = j;
                                        bestB = sx;
                                        keepB = cur;
                                    }
                                }
                            }
                        }
                    }
                    j++;
                } while (j < n);
            }
            if (a3 >= 0) {
                if (fl[0] & 0x20) {
                    func_80035724(&cur, 1, rec, a3, 0);
                }
            } else if (fl[0] & 0x20) {
                func_80035724(&cur, 0, rec, -1, 0);
            }
            if (s2 >= 0) {
                if (fl[0] & 0x10) {
                    func_80035724(&cur, 1, rec, s2, 1);
                }
            } else if (fl[0] & 0x10) {
                func_80035724(&cur, 0, rec, -1, 1);
            }
        }
        rec += 0x5F4;
        fl += 0x5F4;
    } while (fl == D_800B51B0 + 0x174);
}

#undef SPAD
#undef ABS
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8003450C", func_80034EB8);
#endif

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003450C", func_8003545C);

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by src/pc/functest/func_800354E0.c. Matches byte for byte at -G0 with a scalar `extern s32 D_80098798` (lui/lw and
 * lui/sw per access, 40 bytes); this file is -G32, where the scalar is $gp-relative (32 bytes) and the []-declared extern gets one shared address register (36 bytes):
 * a D1 gate (a new -G0 file for the function), not decided here. Takes one slot out of the near-object mask: clears bit (31 - n) of D_80098798 (the 24 top bits select
 * near objects, func_800341BC reads the mask), n the signed byte the caller passes (the object's id, the byte +0xD of a stage record); the shift uses the low 5 bits. */
void func_800354E0(s8 n) {
    D_80098798[0] &= ~((1u << 31) >> (n & 31));
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8003450C", func_800354E0);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. A
 * handwritten asm function (GTE), no C form was tried to match. */
/* Loads the GTE rotation matrix and control registers 0-7 from the eight scratchpad words at 0x08..0x24, then for each of the
 * 24 objects whose bit (31 - n of D_80098798, low byte ignored) is set transforms the vertex at object+0xBC with RTPS and clears the
 * two words at +0xBC and +0xC0. The original also leaves SZ3 / 4 and SXY2 in two dead stack slots; not kept. */
void func_80035508(void) {
    u32 *sp = MEMMAP_PTR(SCRATCHPAD(8));
    u32 bits;
    s32 i;

    gte_ctc2(0, sp[0]);
    gte_ctc2(1, sp[1]);
    gte_ctc2(2, sp[2]);
    gte_ctc2(3, sp[3]);
    gte_ctc2(4, sp[4]);
    gte_ctc2(5, sp[5]);
    gte_ctc2(6, sp[6]);
    gte_ctc2(7, sp[7]);
    bits = D_80098798[0] & ~0xFFu;
    if (bits == 0) {
        return;
    }
    for (i = 0; i < 0x18; i++, bits <<= 1) {
        if (bits > 0x7FFFFFFF) {
            u8 *obj = PS1_P(u8, D_800BE478[i]);

            gte_lwc2(0, obj, 0xBC);
            gte_lwc2(1, obj, 0xC0);
            gte_ld_wait();
            gte_rtps();
            *(s32 *)(obj + 0xBC) = 0; /* PS1-layout */
            *(s32 *)(obj + 0xC0) = 0;
        }
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8003450C", func_80035508);
#endif

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003450C", func_800355F0);

#ifdef NON_MATCHING
/* FUNCTIONAL: the best straight form compiles to 432 bytes against the original's 452 with 15 differing lines (`diff.py --nonmatching`): gcc cross-jumps the common tail of the two
 * `side` arms (the lhu/sh copies of the position and the hit-slot address), the original keeps both arms whole and shares only the hit-slot test; a 32 minute permuter run found
 * nothing nearer. Test `src/pc/functest/func_80035724.c`.
 *
 * Starts the effect record of one hit of the actor `rec` (the caller func_80035508 passes the two sides, 0 and 1, of the hit found for `index`, -1 for none): the record comes from
 * func_80031598 (0 when the pool is full: nothing is done). Its byte +3 is cleared; for `index` >= 0 the animation lookup func_8003545C(fx, row address) gives the signed byte +0xD,
 * and +3 becomes 0x80 when that is not negative. Byte +0 is 1. By the side (the signed index idx is the byte +0x170 of the actor for side 1, +0x171 for side 0): byte +2 is the byte
 * D_80089A8B[idx * 12], the three halfwords +0x14/+0x16/+0x18 the actor's position halfwords (+0x3C8.. for side 1, +0x3E0.. for side 0) and the hit counter, the halfword at
 * actor + idx * 8 + 0x4FA, goes down by one unless it is 0x7FFF or idx is 4, 7, 0xC or 0xD. Last the side into the halfword +0x1A, the actor's byte +1 into +0xC, the three position
 * halfwords as the high halves of the words +0x1C/+0x20/+0x24 and the actor's halfword +0x56 into +0x64. The records are reached by byte offsets (PS1-layout). */
extern u32 D_800A2F50[]; /* 12-byte rows: the first word's low 23 bits are an address argument of func_8003545C */
extern u8 D_80089A8B[]; /* the 12-byte rows of D_80089A84, byte +7 */

void func_80035724(SVECTOR *vec, s32 found, u8 *rec, s32 index, s32 side) {
    u8 *fx = func_80031598();
    s32 idx;
    s32 hp;
    s8 r;
    u8 *slot;
    s32 sp10[4]; /* unused: the original's frame has these 16 bytes */

    if (fx != NULL) {
        fx[3] = 0;
        if (index >= 0) {
            r = func_8003545C(fx, D_800A2F50[index * 3] & 0x7FFFFF);
            fx[0xD] = r;
            if (r >= 0) {
                fx[3] = 0x80;
            }
        }
        fx[0] = 1;
        if (side != 0) {
            idx = *(s8 *)(rec + 0x170);
            fx[2] = D_80089A8B[idx * 12];
            *(u16 *)(fx + 0x14) = *(u16 *)(rec + 0x3C8);
            *(u16 *)(fx + 0x16) = *(u16 *)(rec + 0x3CA);
            *(u16 *)(fx + 0x18) = *(u16 *)(rec + 0x3CC);
            slot = rec + idx * 8;
        } else {
            idx = *(s8 *)(rec + 0x171);
            fx[2] = D_80089A8B[idx * 12];
            *(u16 *)(fx + 0x14) = *(u16 *)(rec + 0x3E0);
            *(u16 *)(fx + 0x16) = *(u16 *)(rec + 0x3E2);
            *(u16 *)(fx + 0x18) = *(u16 *)(rec + 0x3E4);
            slot = rec + idx * 8;
        }
        hp = *(s16 *)(slot + 0x4FA);
        if (hp != 0x7FFF && idx != 4 && idx != 7 && (u32)(idx - 0xC) >= 2) {
            *(s16 *)(slot + 0x4FA) = hp - 1;
        }
        *(s16 *)(fx + 0x1A) = side;
        fx[0xC] = rec[1];
        *(s32 *)(fx + 0x1C) = (s32)((u32)*(s16 *)(fx + 0x14) << 16);
        *(s32 *)(fx + 0x20) = (s32)((u32)*(s16 *)(fx + 0x16) << 16);
        *(s32 *)(fx + 0x24) = (s32)((u32)*(s16 *)(fx + 0x18) << 16);
        *(u16 *)(fx + 0x64) = *(u16 *)(rec + 0x56);
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8003450C", func_80035724);
#endif

void func_800358E8(void) {
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. */
extern u8 D_80097D00[], D_8009A300[];
s32 func_80036D40(u8 *blk);
void func_80036C50(u32 id, u32 addr);

/* Picks the record of the near-object table closest to the actor's position (the SVECTOR at pl +0x14): first runs func_80036D40 on the four
 * 0x14-byte blocks at D_8009A300, then walks the D_800988E0 records whose class passes the mask (bit 7 of D_80097D00[2 + (pl[1] != 0)] shifted by
 * the class) and whose object (the word at +4 of its address, bit 7 clear) and id (< 0x80) are usable. A record whose flags have bits 9 or 10
 * takes its position as the mean of itself and the next record and consumes the next one. Only records within 2000 on every axis and 4,000,000
 * in squared distance count; one whose object word has none of the bits of (pl[1] + 1) set goes to func_80036C50 at once, the others compete
 * for the nearest. Counts down D_80098568; the nearest record (id < 0x80) is then handed to func_80036294 when the countdown is zero (restarting
 * it at 0x18 when the id differs from D_80098564) or when it is the same id as D_80098564. Returns the address of func_80036294's object for that id (the original passes it on in v0), else 0. */
u32 func_800358F0(u8 *pl) {
    u32 i, n;
    s32 best;
    u32 bestd;
    u32 mask;
    u32 s5;
    SVECTOR pos, loc;
    u8 *p;
    s32 k, id;
    u32 link, a3, d2;
    s32 dx, dy, dz;

    p = D_8009A300;
    for (k = 0; k < 4; k++, p += 0x14) {
        func_80036D40(p);
    }
    bestd = 0x3D0900;
    s5 = pl[1];
    n = D_800988E0[0];
    best = -1;
    mask = s5 != 0 ? D_80097D00[3] : D_80097D00[2];
    pos = *(SVECTOR *)(pl + 0x14); /* PS1-layout */
    for (i = 0; i < n; i++) {
        if (((mask << (D_800A2F48[i].flags >> 13)) & 0x80) == 0) {
            continue;
        }
        link = D_800A2F48[i].link;
        a3 = *(u32 *)(PS1_P(u8, (link & 0x7FFFFF) + PS1_KSEG0_BASE) + 4);
        id = link >> 24;
        if ((a3 & 0x80) != 0 || id >= 0x80) {
            continue;
        }
        if ((D_800A2F48[i].flags & 0x600) != 0) {
            loc.vx = (D_800A2F48[i].x + D_800A2F48[i + 1].x) >> 1;
            loc.vy = (D_800A2F48[i].y + D_800A2F48[i + 1].y) >> 1;
            loc.vz = (D_800A2F48[i].z + D_800A2F48[i + 1].z) >> 1;
            i++;
        } else {
            loc = *(SVECTOR *)&D_800A2F48[i];
        }
        dx = pos.vx - loc.vx;
        dy = pos.vy - loc.vy;
        dz = pos.vz - loc.vz;
        if ((u32)(dx + 0x7D0) > 0xFA0 || (u32)(dy + 0x7D0) > 0xFA0 || (u32)(dz + 0x7D0) > 0xFA0) {
            continue;
        }
        d2 = dx * dx + dy * dy + dz * dz;
        if (d2 > 0x3D0900) {
            continue;
        }
        if ((a3 & (s5 + 1)) == 0) {
            func_80036C50(D_800A2F48[i].link >> 24, D_800A2F48[i].link & 0x7FFFFF);
            continue;
        }
        if (d2 < bestd) {
            best = i;
            bestd = d2;
        }
    }
    if (D_80098568 != 0) {
        D_80098568--;
    }
    if (best < 0) {
        return 0;
    }
    id = D_800A2F48[best].link >> 24;
    if (id >= 0x80) {
        return 0;
    }
    if (D_80098568 == 0) {
        if (id != D_80098564) {
            D_80098568 = 0x18;
            D_80098564 = id;
        }
    } else if (id != D_80098564) {
        return 0;
    }
    p = func_80036294(id);
    return p != 0 ? PS1_A(p) : 0; /* the original's a0 is the id here, so it is passed on */
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8003450C", func_800358F0);
#endif

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003450C", func_80035C90);

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. */
extern u8 D_8009F108[], D_800C3580[], D_8009CF88[]; /* pools of 16 records of 0x3C0, 4 of 0x5A4 and 32 of 0x10C; Player_work (PS1-layout) */

/* The squared distance (in half units) from the point (px, pz) to each live record of one pool, stored at +0x80 + 4 * player: -1 past
 * 0x10000000, else shifted left by 2. */
static void Near_pool(u8 *rec, s32 count, s32 stride, s32 px, s32 pz, s32 slot) {
    s32 i;

    for (i = 0; i < count; i++, rec += stride) {
        u32 d;
        s32 dx, dz;

        if ((rec[0] | 1) == 0) { /* always false: the original ors the flag byte with 1 */
            continue;
        }
        dx = (*(s16 *)(rec + 0x14) - px) >> 1; /* PS1-layout */
        dz = (*(s16 *)(rec + 0x18) - pz) >> 1;
        d = dx * dx + dz * dz;
        if (d > 0x10000000) {
            *(s32 *)(rec + 0x80 + slot) = -1;
        } else {
            *(s32 *)(rec + 0x80 + slot) = d << 2;
        }
    }
}

/* For both players, the distance of every record of the three pools to the player's position (the halfwords at +0x14 and +0x18 of its
 * record in Player_work, 0x5F4 apart): see Near_pool. */
void func_8003606C(void) {
    s32 p;

    for (p = 0; p < 2; p++) {
        u8 *pl = D_800B51B0 + p * 0x5F4;
        s32 px = *(s16 *)(pl + 0x14);
        s32 pz = *(s16 *)(pl + 0x18);

        Near_pool(D_8009F108, 16, 0x3C0, px, pz, p * 4);
        Near_pool(D_800C3580, 4, 0x5A4, px, pz, p * 4);
        Near_pool(D_8009CF88, 32, 0x10C, px, pz, p * 4);
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8003450C", func_8003606C);
#endif

extern u8 D_8009F108[], D_800C3580[], D_8009CF88[], D_800A3B40[], D_800A2D08[], D_800BF118[], D_800BFB20[];

/* The object of a near-object id: the class func_8002FE74 gives the id selects the pool and the id's low bits the slot (the stride is the pool's
 * record size); 0 for an id of no pool. Classes: 0x00 Player_work (0x5F4), 0x10 D_800BFB20 (0x10C), 0x20 D_8009F108 (0x3C0), 0x40 D_800C3580 (0x5A4),
 * 0x60 D_8009CF88 (0x10C), 0x80 D_800A3B40 (0x48), 0xC0 D_800A2D08 (0x24), 0xE0 D_800BF118 (0x50). */
u8 *func_80036294(s32 arg) {
    u8 id = arg;

    switch (func_8002FE74(id)) {
    case 0:
        return D_800B51B0 + (id & 0xF) * 0x5F4;
    case 0x10:
        return D_800BFB20 + (id & 0xF) * 0x10C;
    case 0x20:
        return D_8009F108 + (id & 0x1F) * 0x3C0;
    case 0x40:
        return D_800C3580 + (id & 0x1F) * 0x5A4;
    case 0x60:
        return D_8009CF88 + (id & 0x1F) * 0x10C;
    case 0x80:
        return D_800A3B40 + (id & 0x3F) * 0x48;
    case 0xC0:
        return D_800A2D08 + (id & 0x1F) * 0x24;
    case 0xE0:
        return D_800BF118 + (id & 0x1F) * 0x50;
    }
    return 0;
}

void func_80036470(u8 *arg0) {
    arg0[7] = 0;
}

/* PS1-layout: byte fields at 6, 7 and 0xF of an unidentified record */
void func_80036478(u8 *arg0, u8 arg1, u32 arg2) {
    arg0[6] = arg1;
    arg0[0xF] = arg2 >> 4;
    arg0[7] = 0;
}

s32 func_800364B0(u8 *, u8 *, s32);

/* PS1-layout: func_800364B0 on the same two arguments and the halfword +0x56 of the second (an actor record) */
s32 func_8003648C(void *arg0, u8 *arg1) {
    return func_800364B0(arg0, arg1, *(s16 *)(arg1 + 0x56));
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked by the native test src/pc/functest/func_800364B0.c (pc_functest). The C is the asm's code in its order; 1,228 bytes of asm, a match attempt
 * (157 differing lines) was not pursued: the size rule of the task puts it FUNCTIONAL-first. */
extern u8 D_800899AC[]; /* 4-byte rows per record kind: +0 the first timer, +1 the reload, +2 the activity limit >> 20 (the asm addresses the three bytes as symbols of their own) */
extern u8 D_80097D0C[]; /* the three vector words func_80049C54 takes */

#define BX(i) (*(s16 *)(blk + (i)))
#define OBJ_POS(i) (*(s16 *)(obj + 0x14 + (i)))
#define KIND_ROW(i) (D_800899AC[blk[6] * 4 + (i)])

/* One 0x10-byte chase record of the family of func_80036D40 (PS1-layout: +0..+4 position, +6 kind, +7 state, +8..+0xC velocity, +0xE timer, +0xF a signed
 * height step in 16ths) following the actor record obj (word +0x80 below the kind's limit, else the state is cleared and 0 returned). State 0: func_80030628
 * (obj, the player work D_800B51B0, a zero vector, the sign-extended arg2) with bit 4 of its result set returns 0; otherwise the record starts at obj's position
 * (y plus 16 times the signed +0xF) in state 1 with the velocity player position - record position and the first timer of the kind's row. State 1: the vector
 * to the player position (an axis delta beyond +-0x6782 clears the state) is normalised, func_80033F04 steers the velocity (0x165, 0xFF069DA), the position moves by
 * 25/1024 of it, func_80049C54 checks the move (twice, the second time at the half step; a failure clears the state), the timer counts down (zero clears the state);
 * with the position within 100 of the player's on every axis the record goes to state 2 (the kind's reload as timer; sound 0x9C when scratchpad 0x75 is 2) and the
 * result is func_8005EBD4() < 1, else 0 with the state kept. State 2: func_8005EBD4() above 0 clears timer and state; otherwise func_8005D4C0() and func_80030628
 * with a vector of nines: bit 4 set counts the timer down (zero clears the state, else 1 is returned), bit 4 clear reloads the timer and returns 1. */
s32 func_800364B0(u8 *blk, u8 *obj, s32 arg2) {
    SVECTOR sp18, sp20, sp28;
    VECTOR sp30;
    s32 st;

    if (!(*(u32 *)(obj + 0x80) < ((u32)KIND_ROW(2) << 20))) {
        blk[7] = 0;
        return 0;
    }
    st = blk[7];
    if (st == 1) {
        sp28 = *(SVECTOR *)D_800B51C4; /* PS1-layout: the player's x, y, z and the pad halfword, copied as two words */
        sp30.vx = sp28.vx - BX(0);
        if ((u32)(sp30.vx + 0x687E) > 0xD0FC) {
            goto clear;
        }
        sp30.vy = sp28.vy - BX(2);
        if ((u32)(sp30.vy + 0x687E) > 0xD0FC) {
            goto clear;
        }
        sp30.vz = sp28.vz - BX(4);
        if ((u32)(sp30.vz + 0x687E) > 0xD0FC) {
            goto clear;
        }
        VectorNormalS(&sp30, &sp20);
        func_80033F04(&sp18, &sp20, (SVECTOR *)(blk + 8), 0x165, 0xFF069DA);
        BX(8) = sp18.vx;
        BX(0xA) = sp18.vy;
        BX(0xC) = sp18.vz;
        sp20.vx = BX(0);
        sp20.vy = BX(2);
        sp20.vz = BX(4);
        sp18.vx = sp18.vx * 25 >> 10;
        sp18.vy = sp18.vy * 25 >> 10;
        sp18.vz = sp18.vz * 25 >> 10;
        BX(0) = (u16)sp20.vx + sp18.vx;
        BX(2) = (u16)sp20.vy + sp18.vy;
        BX(4) = (u16)sp20.vz + sp18.vz;
        if (func_80049C54((u8 *)blk, (u8 *)blk, (s32 *)D_80097D0C, 0xFFFF) != 0) {
            goto clear;
        }
        sp20.vx = (u16)sp20.vx + (sp18.vx >> 1);
        sp20.vy = (u16)sp20.vy + (sp18.vy >> 1);
        sp20.vz = (u16)sp20.vz + (sp18.vz >> 1);
        if (func_80049C54((u8 *)&sp20, (u8 *)&sp20, (s32 *)D_80097D0C, 0xFFFF) != 0) {
            goto clear;
        }
        blk[0xE]--;
        if (blk[0xE] == 0) {
            goto clear;
        }
        if ((u16)(BX(0) - sp28.vx + 0x64) >= 0xC8) {
            return 0;
        }
        if ((u16)(BX(2) - sp28.vy + 0x64) >= 0xC8) {
            return 0;
        }
        if ((u16)(BX(4) - sp28.vz + 0x64) >= 0xC8) {
            return 0;
        }
        if (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0x75)) == 2) {
            func_8001A008(0x9C, 0, 0);
        }
        blk[7] = 2;
        blk[0xE] = KIND_ROW(1);
        return func_8005EBD4() < 1;
    }
    if (st == 2) {
        if (func_8005EBD4() > 0) {
            blk[0xE] = 0;
            blk[7] = 0;
            return 0;
        }
        func_8005D4C0();
        sp18.vz = 9;
        sp18.vy = 9;
        sp18.vx = 9;
        if (func_80030628(obj, D_800B51B0, &sp18, &sp30, (s16)arg2) & 0x10) {
            blk[0xE]--;
            if (blk[0xE] == 0) {
                goto clear;
            }
            return 1;
        }
        blk[0xE] = KIND_ROW(1);
        return 1;
    }
    sp18.vz = 0;
    sp18.vy = 0;
    sp18.vx = 0;
    if (func_80030628(obj, D_800B51B0, &sp18, &sp30, (s16)arg2) & 0x10) {
        return 0;
    }
    blk[7] = 1;
    BX(0) = *(u16 *)(obj + 0x14);
    BX(2) = *(u16 *)(obj + 0x16) + ((s8)blk[0xF] << 4);
    BX(4) = *(u16 *)(obj + 0x18);
    BX(8) = D_800B51C4[0] - BX(0);
    BX(0xA) = D_800B51C6[0] - BX(2);
    BX(0xC) = D_800B51C8[0] - BX(4);
    blk[0xE] = KIND_ROW(0);
    return 0;
clear:
    blk[7] = 0;
    return 0;
}

#undef BX
#undef OBJ_POS
#undef KIND_ROW
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8003450C", func_800364B0);
#endif

extern u16 D_800BC81C[]; /* the fog start distance; [] for the NON_MATCHING link (outside the gp window) */

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending.
 * Matches byte for byte with the []-declared externs; kept FUNCTIONAL (unsized externs for scalars). */
void func_8003697C(void) {
    *(s8 *)MEMMAP_PTR(SCRATCHPAD(0x74)) = 0;
    *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x06)) = 0xE00;
    *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x76)) = 0xE00;
    SetFogNear(D_800BC81C[0], 0x180);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8003450C", func_8003697C);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. Same
 * shape as func_8003697C (unsized extern for a scalar: not a MATCHING form). */
/* The second fog set-up (like func_8003697C, with the view's fog flag set and the limits 0x680): the fog starts at twice the stored distance, or at
 * the distance itself when the doubled value (a 32-bit result of the zero-extended halfword, not wrapped) reaches 0x3333. */
void func_800369C0(void) {
    u32 dist = D_800BC81C[0];
    u32 start;

    *(s8 *)MEMMAP_PTR(SCRATCHPAD(0x74)) = 1;
    *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x06)) = 0x680;
    *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x76)) = 0x680;
    start = dist * 2;
    if (start >= 0x3333) {
        start = dist;
    }
    SetFogNear(start, 0x180);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8003450C", func_800369C0);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. Same
 * shape as func_800369C0 (unsized extern for a scalar: not a MATCHING form). */
/* The third fog set-up (like func_800369C0, with the scratchpad byte 0x74 set to 2 and the limits 0x300): the fog starts at four times
 * the stored distance, or at the distance itself when the quadrupled value (a 32-bit result of the zero-extended halfword, not wrapped)
 * reaches 0x3333. */
void func_80036A1C(void) {
    u32 dist = D_800BC81C[0];
    u32 start;

    *(s8 *)MEMMAP_PTR(SCRATCHPAD(0x74)) = 2;
    *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x06)) = 0x300;
    *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x76)) = 0x300;
    start = dist * 4;
    if (start >= 0x3333) {
        start = dist;
    }
    SetFogNear(start, 0x180);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8003450C", func_80036A1C);
#endif

void func_80036A78(s16 arg0) {
    *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x76)) = arg0;
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003450C", func_80036A88);

extern u8 D_8009A370[], D_8009A371[], D_8009A372[]; /* not $gp in the asm: [] */
extern u16 D_8009A374[];

/* Four halfwords copied from the bytes D_8009A370..72 and the halfword D_8009A374 (PS1-layout prefix of the record). */
typedef struct {
    s16 w0;
    s16 w2;
    s16 w4;
    u16 w6;
} CopyRec;
PS1_LAYOUT(CopyRec, 8);

void func_80036B00(CopyRec *arg0) {
    arg0->w0 = D_8009A370[0];
    arg0->w2 = D_8009A371[0];
    arg0->w4 = D_8009A372[0];
    arg0->w6 = D_8009A374[0];
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003450C", func_80036B40);

extern u8 D_8009A310[]; /* the word +0x10 of the first 0x14-byte entry */

/* Adds an entry to the near-object list D_8009A300 (four 0x14-byte entries; the byte +6 is the id, 0 = free): nothing happens if the id is in one of
 * the four already or the count D_80098560 is 4 or more. The first free entry gets the id (byte +6) and the address word (+0x10), has its flag byte
 * (+0xF) toggled and raises the count. */
void func_80036C50(u32 id, u32 addr) {
    u8 *b = D_8009A306;
    u8 *p;
    s8 *f;
    s32 off;
    u32 i;
    s8 one; /* a local: with a literal 1 cc1 loads the constant after the loop pointers instead of before them */

    if (b[0] == (id & 0xFF) || D_8009A31A[0] == (id & 0xFF) || D_8009A32E[0] == (id & 0xFF) || D_8009A342[0] == (id & 0xFF)) {
        return;
    }
    if ((u32)D_80098560 >= 4) {
        return;
    }
    i = 0;
    one = 1;
    f = (s8 *)b + 9;
    p = b;
    off = 0;
    for (; i < 4; i++) {
        if (p[0] == 0) {
            p[0] = id;
            *(u32 *)(D_8009A310 + off) = addr;
            if (f[0] != 0) {
                f[0] = 0;
            } else {
                f[0] = one;
            }
            D_80098560++;
            return;
        }
        f += 0x14;
        p += 0x14;
        off += 0x14;
    }
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. */
extern s32 D_800A39F0[], D_800A39F4[], D_800A39F8[], D_800B5206[]; /* D_800B5206: a halfword (the [] link) */
extern u8 D_80097D18[];

#define BX(i) (*(s16 *)(blk + (i)))
#define OBJ_POS(i) (*(s16 *)(obj + 0x14 + (i)))

/* One 0x14-byte chase record (PS1-layout: +0..+4 position, +6 object id, +7 state, +8..+0xC velocity, +0xE timer, +0xF flag, +0x10 the address
 * of a flagged word) of the near-object list at D_8009A300. Id 0 is an empty slot. An object func_80036294 names that is inactive (byte +0) frees
 * the slot; one whose word +0x80 is above 0x2EFFFFF frees it too, resetting the state. State 0: when func_8003081C reports bit 1 for the
 * object's position seen from the scratch camera vectors and the object is flagged (+6 bit 7) or has a +1 byte of 0x60 or more, the record starts
 * at the player's position (x, y - 0x64, z; the player record D_800B51B0 +0x14) in state 1 with a velocity toward the object (timer 0x32) or,
 * with the flag byte +0xF clear, straight up (timer 0xF). State 1: the vector to the object (an axis delta beyond +-0x6782 frees the slot) is
 * normalised, func_80033F04 steers the velocity (0x424, 0xF746EA4), the position moves by 25/1024 of it, func_80049C54 checks the move (twice,
 * the second time at the half step); a failure or an exhausted timer frees the slot; when the position is within 100 of the object on all axes
 * the slot is freed and bit 0 of the word at +4 of the stored address is set. Returns 1 only in that last case. */
s32 func_80036D40(u8 *blk) {
    u8 *obj, *pl;
    s32 id;
    SVECTOR sp18, sp20, sp28;
    VECTOR sp30;

    id = blk[6];
    if (id == 0) {
        return 0;
    }
    obj = func_80036294(id);
    if (*(s8 *)obj == 0) {
        goto free_id;
    }
    pl = D_800B51B0;
    if (*(u32 *)(obj + 0x80) > 0x2EFFFFF) {
        goto free_all;
    }
    if (blk[7] != 1) {
        sp18.vz = 9;
        sp18.vy = 9;
        sp18.vx = 9;
        sp20.vx = D_800A39F0[0];
        sp20.vy = D_800A39F4[0];
        sp20.vz = D_800A39F8[0];
        if ((func_8003081C(&sp20, (SVECTOR *)(obj + 0x14), &sp18, *(s16 *)D_800B5206) & 2) == 0) {
            return 0;
        }
        if ((obj[6] & 0x80) == 0 && obj[1] < 0x60) {
            return 0;
        }
        blk[7] = 1;
        BX(0) = *(u16 *)(pl + 0x14);
        BX(2) = *(u16 *)(pl + 0x16) - 0x64;
        BX(4) = *(u16 *)(pl + 0x18);
        if (*(s8 *)(blk + 0xF) != 0) {
            BX(8) = OBJ_POS(0) - BX(0);
            BX(0xA) = OBJ_POS(2) - BX(2);
            blk[0xE] = 0x32;
            BX(0xC) = OBJ_POS(4) - BX(4);
        } else {
            BX(0xA) = -0x1000;
            BX(8) = 0;
            BX(0xC) = 0;
            blk[0xE] = 0xF;
        }
        return 0;
    }
    sp28 = *(SVECTOR *)(obj + 0x14); /* PS1-layout */
    sp30.vx = sp28.vx - BX(0);
    if ((u32)(sp30.vx + 0x687E) > 0xD0FC) {
        goto free_all;
    }
    sp30.vy = sp28.vy - BX(2);
    if ((u32)(sp30.vy + 0x687E) > 0xD0FC) {
        goto free_all;
    }
    sp30.vz = sp28.vz - BX(4);
    if ((u32)(sp30.vz + 0x687E) > 0xD0FC) {
        goto free_all;
    }
    VectorNormalS(&sp30, &sp20);
    func_80033F04(&sp18, &sp20, (SVECTOR *)(blk + 8), 0x424, 0xF746EA4);
    BX(8) = sp18.vx;
    BX(0xA) = sp18.vy;
    BX(0xC) = sp18.vz;
    sp20.vx = BX(0);
    sp20.vy = BX(2);
    sp20.vz = BX(4);
    sp18.vx = sp18.vx * 25 >> 10;
    sp18.vy = sp18.vy * 25 >> 10;
    sp18.vz = sp18.vz * 25 >> 10;
    BX(0) = (u16)sp20.vx + sp18.vx;
    BX(2) = (u16)sp20.vy + sp18.vy;
    BX(4) = (u16)sp20.vz + sp18.vz;
    if (func_80049C54((u8 *)blk, (u8 *)blk, (s32 *)D_80097D18, 0xFFFF) != 0) {
        goto free_all;
    }
    sp20.vx = (u16)sp20.vx + (sp18.vx >> 1);
    sp20.vy = (u16)sp20.vy + (sp18.vy >> 1);
    sp20.vz = (u16)sp20.vz + (sp18.vz >> 1);
    if (func_80049C54((u8 *)&sp20, (u8 *)&sp20, (s32 *)D_80097D18, 0xFFFF) != 0) {
        goto free_all;
    }
    blk[0xE]--;
    if (blk[0xE] == 0) {
        goto free_all;
    }
    if ((u16)(BX(0) - sp28.vx + 0x64) < 0xC8 && (u16)(BX(2) - sp28.vy + 0x64) < 0xC8) {
        if ((u16)(BX(4) - sp28.vz + 0x64) < 0xC8) {
            u32 *w = PS1_P(u32, PS1_KSEG0_BASE + *(u32 *)(blk + 0x10)); /* func_80036C50 stored the address masked with 0x7FFFFF */
            s32 cnt;
            u32 flags;

            blk[7] = 0;
            blk[6] = 0;
            cnt = D_80098560;
            flags = w[1]; /* both loads come before the counter's store (w + 4 can be the counter) */
            PS1_ORDER();  /* the host compiler would move the load of w[1] below the store: it takes w for no alias of the named counter */
            D_80098560 = cnt - 1;
            PS1_ORDER();
            w[1] = flags | 1;
            return 1;
        }
    }
    return 0;
free_all:
    blk[7] = 0;
free_id:
    blk[6] = 0;
    D_80098560--;
    return 0;
}

#undef BX
#undef OBJ_POS
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8003450C", func_80036D40);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. */
extern u8 D_800BADB0[], D_800BC7F8[], D_8009A350[], D_800C0DC0[]; /* destinations (PS1-layout) */

typedef struct {
    u32 w[10];
} Blk28; /* 0x28 bytes, copied whole */
PS1_LAYOUT(Blk28, 0x28);

/* Installs a scene's environment: copies 8 blocks of 32 bytes from src to D_800BADB0, the 0x28-byte record p to D_800BC7F8 (and from there
 * to D_8009A350) and to D_800C0DC0, sets the far colour from p's bytes +0x20..+0x22 and the fog start from its halfword +0x24 (projection
 * distance 0x180), and puts byte +0x23 at scratchpad 0x78. */
void func_800371A0(u8 *src, u8 *p) {
    func_800176DC(src, D_800BADB0, 8);
    *(Blk28 *)D_800BC7F8 = *(Blk28 *)p;
    *(Blk28 *)D_8009A350 = *(Blk28 *)D_800BC7F8;
    SetFarColor(p[0x20], p[0x21], p[0x22]);
    SetFogNear(*(u16 *)(p + 0x24), 0x180); /* PS1-layout */
    *(Blk28 *)D_800C0DC0 = *(Blk28 *)p;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x78)) = p[0x23];
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8003450C", func_800371A0);
#endif

#ifdef NON_MATCHING
extern u8 D_800BFB20[], D_8009856C[], D_800899E0[]; /* [] for the NON_MATCHING link (outside the gp window) */
extern s8 D_800B56D8[], D_800B56A7[]; /* D_800B5320 is declared above */

/* FUNCTIONAL: equivalence checked by the native test src/pc/functest/func_80037440.c (pc_functest). Not matched: the nearest build (14 differing lines of 61, 240 against 244
 * bytes) needs the bytes D_8009856C.. declared both as four gp-relative words (the zeroing) and as a byte array (the counting), which one declaration cannot say; the permuter
 * did not close the rest (the `a` in a0 and the table base kept in a register).
 * Is there room for another actor of the current mode D_800B5320: counts the live slots (flag byte +0, bit 0) of the 16 slots of 0x10C bytes at D_800BFB20 per class (byte
 * +2 minus 0x80; a class below 0x10, a negative one included, increments that byte of D_8009856C, which is zeroed first), picks a = the signed byte D_800B56D8 for mode 6 else the
 * signed byte D_800B56A7[mode * 8], at most 3, and answers whether the count of the mode is below the byte D_800899E0[a * 16 + mode]. */
s32 func_80037440(void) {
    s32 i;
    s32 id;
    s32 a;
    s32 mode;
    u8 *p = D_800BFB20;

    for (i = 0; i < 16; i++) {
        D_8009856C[i] = 0;
    }
    mode = D_800B5320[0];
    for (i = 0; i < 16; i++, p += 0x10C) {
        if (p[0] & 1) {
            id = p[2] - 0x80;
            if (id < 0x10) {
                D_8009856C[id]++;
            }
        }
    }
    if (mode == 6) {
        a = D_800B56D8[0];
    } else {
        a = D_800B56A7[mode * 8];
    }
    if (a >= 4) {
        a = 3;
    }
    return D_8009856C[mode] < D_800899E0[a * 16 + mode];
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8003450C", func_80037440);
#endif
