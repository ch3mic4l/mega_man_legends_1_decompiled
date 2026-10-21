#include "common.h"
#include "psyq/libc.h"
#include "ps1ptr.h"
#include "nearobj.h"

extern s32 D_800988E0, D_80098798; /* -G0 file: reached by lui/lw per access, not $gp-relative */

/* Appends a record to the near-object table D_800A2F48 (the count D_800988E0, at most 0x40; returns 0 and changes nothing at 0x40): the 8 bytes at
 * `a` (loaded as two words before any store), the flags halfword (b >> 2) | c | d, the link word (e << 24) | (the PS1 address f & 0x7FFFFF) | h and
 * the word g in D_800A32E0[n]. The word at f + 4, read after those stores, is ANDed with the mask D_80098798, loses its low byte when bit 7 is set,
 * and is stored with i ORed in (after the count's increment); then for each of the 24 top bits that are set (bit 31 - k) the 8 bytes at `a`, read again,
 * are stored at the object D_800BE478[k] + 0xBC. Returns 1. MATCHING at -G0 (docs/hard-ptrorder.md); its pc_functest test stays as the equivalence test. */
s32 func_800341BC(u8 *a, s32 b, s32 c, s32 d, s32 e, u8 *f, s32 g, s32 h, s32 i) {
    u32 n = D_800988E0;
    NearRec *r;
    u32 bits;
    u32 k;
    u32 w4;

    if (n >= 0x40) {
        return 0;
    }
    r = &D_800A2F48[n];
    *(NearSrc8 *)r = *(NearSrc8 *)a;
    PS1_ORDER();
    r->flags = ((u32)b >> 2) | c | d;
    r->link = ((u32)e << 24) | (PS1_A(f) & 0x7FFFFF) | h;
    D_800A32E0[n] = g;
    PS1_ORDER();
    k = *(u32 *)(f + 4);
    w4 = k;
    bits = w4 & D_80098798;
    PS1_ORDER();
    D_800988E0 = D_800988E0 + 1;
    PS1_ORDER();
    if (bits & 0x80) {
        bits &= ~0xFFu;
    }
    *(u32 *)(f + 4) = bits | i;
    PS1_ORDER();
    if (bits == 0) {
        return 1;
    }
    for (k = 0; k < 0x18; bits <<= 1, k++) {
        if (bits > 0x7FFFFFFF) {
            *(NearSrc8 *)(PS1_P(u8, D_800BE478[k]) + 0xBC) = *(NearSrc8 *)a;
            PS1_ORDER();
        }
    }
    return 1;
}

/* The two-record variant of func_800341BC: appends two records to the near-object table D_800A2F48 (the count D_800988E0; returns 0 and changes nothing
 * from 0x3F on): the 8 bytes at `a` and then at `a2`, the flags halfwords (b >> 2) | c | d and (b2 >> 2) | c | d, the one link word
 * (e << 24) | (the PS1 address f & 0x7FFFFF) | h, and g in D_800A32E0[n] and [n + 1]. The word at f + 4, read after those stores, is ANDed with the mask
 * D_80098798 and stored with i ORed in (after the count's increment by 2); then for each of the 24 top bits that are set (bit 31 - k) the midpoint of the
 * three halfwords at a and a2 (each sum >> 1, arithmetic; read again every time) is stored as the 8 bytes m[0..3] at the object D_800BE478[k] + 0xBC. The
 * fourth halfword m[3] is never written (the original copies the stack slot as it is: stack residue, PS1_RESIDUE zeroes it on the host only).
 * MATCHING at -G0 (docs/hard-ptrorder.md); its pc_functest test stays as the equivalence test. */
s32 func_8003430C(u8 *a, s32 b, u8 *a2, s32 b2, s32 c, s32 d, s32 e, u8 *f, s32 g, s32 h, s32 i) {
    u32 n = D_800988E0;
    NearRec *r;
    u32 bits;
    u32 k;
    u32 link;
    u32 w4;
    s16 m[4];

    if (n >= 0x3F) {
        return 0;
    }
    r = &D_800A2F48[n];
    *(NearSrc8 *)r = *(NearSrc8 *)a;
    PS1_ORDER();
    link = ((u32)e << 24) | (PS1_A(f) & 0x7FFFFF) | h;
    r->flags = ((u32)b >> 2) | c | d;
    r->link = link;
    D_800A32E0[n] = g;
    PS1_ORDER();
    n++;
    r = &D_800A2F48[n];
    *(NearSrc8 *)r = *(NearSrc8 *)a2;
    PS1_ORDER();
    r->flags = ((u32)b2 >> 2) | c | d;
    r->link = link;
    D_800A32E0[n] = g;
    PS1_ORDER();
    k = *(u32 *)(f + 4);
    w4 = k;
    bits = w4 & D_80098798;
    PS1_ORDER();
    D_800988E0 = D_800988E0 + 2;
    PS1_ORDER();
    *(u32 *)(f + 4) = bits | i;
    PS1_ORDER();
    if (bits == 0) {
        return 1;
    }
    PS1_RESIDUE(m[3]);
    for (k = 0; k < 0x18; bits <<= 1, k++) {
        if (bits > 0x7FFFFFFF) {
            m[0] = (((s16 *)a)[0] + ((s16 *)a2)[0]) >> 1;
            m[1] = (((s16 *)a)[1] + ((s16 *)a2)[1]) >> 1;
            m[2] = (((s16 *)a)[2] + ((s16 *)a2)[2]) >> 1;
            *(NearSrc8 *)(PS1_P(u8, D_800BE478[k]) + 0xBC) = *(NearSrc8 *)m;
            PS1_ORDER();
        }
    }
    return 1;
}
