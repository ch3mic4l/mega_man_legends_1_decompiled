#include "common.h"
#include "psyq/libc.h"
#include "ps1ptr.h"
#include "nearobj.h"

extern s32 D_800988E0[], D_80098798[]; /* [] for the NON_MATCHING link (outside the gp window) */

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by the pc_functest test of this function (model and literal rows over one memory image); the
 * title-rung RAM compare (M7) is pending. Match attempt (30 minutes of permuter included): see docs/hard.md. */
/* Appends a record to the near-object table D_800A2F48 (the count D_800988E0, at most 0x40; returns 0 and changes nothing at 0x40): the 8 bytes at
 * `a` (loaded as two words before any store), the flags halfword (b >> 2) | c | d, the link word (e << 24) | (the PS1 address f & 0x7FFFFF) | h and
 * the word g in D_800A32E0[n]. The word at f + 4, read after those stores, is ANDed with the mask D_80098798, loses its low byte when bit 7 is set,
 * and is stored with i ORed in (after the count's increment); then for each of the 24 top bits that are set (bit 31 - k) the 8 bytes at `a`, read again,
 * are stored at the object D_800BE478[k] + 0xBC. Returns 1. The loads and stores keep the asm's order (the record's +4 word, the source and the object
 * pointers may lie on the stores before them). */
s32 func_800341BC(u8 *a, s32 b, s32 c, s32 d, s32 e, u8 *f, s32 g, s32 h, s32 i) {
    u32 n = D_800988E0[0];
    NearRec *r;
    u32 w[2];
    u32 bits;
    u32 k;

    if (n >= 0x40) {
        return 0;
    }
    r = &D_800A2F48[n];
    memcpy(&w[0], a, 4);
    memcpy(&w[1], a + 4, 4);
    PS1_ORDER();
    memcpy(r, &w[0], 4);
    memcpy((u8 *)r + 4, &w[1], 4);
    r->flags = ((u32)b >> 2) | c | d;
    r->link = ((u32)e << 24) | (PS1_A(f) & 0x7FFFFF) | h;
    D_800A32E0[n] = g;
    PS1_ORDER();
    bits = *(u32 *)(f + 4) & D_80098798[0];
    D_800988E0[0] = D_800988E0[0] + 1;
    PS1_ORDER();
    if (bits & 0x80) {
        bits &= ~0xFFu;
    }
    *(u32 *)(f + 4) = bits | i;
    PS1_ORDER();
    if (bits == 0) {
        return 1;
    }
    for (k = 0; k < 0x18; k++, bits <<= 1) {
        if (bits > 0x7FFFFFFF) {
            u8 *obj = PS1_P(u8, D_800BE478[k]);

            memcpy(&w[0], a, 4);
            memcpy(&w[1], a + 4, 4);
            PS1_ORDER();
            memcpy(obj + 0xBC, &w[0], 4);
            memcpy(obj + 0xC0, &w[1], 4);
            PS1_ORDER();
        }
    }
    return 1;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800341BC", func_800341BC);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by the pc_functest test of this function (model and literal rows over one memory image); no match at -G32
 * (docs/hard.md: at -G0 the same C is 14 differing lines, register allocation only). */
/* The two-record variant of func_800341BC: appends two records to the near-object table D_800A2F48 (the count D_800988E0; returns 0 and changes nothing
 * from 0x3F on): the 8 bytes at `a` and then at `a2` (each loaded as two words after the stores before it), the flags halfwords (b >> 2) | c | d and
 * (b2 >> 2) | c | d, the one link word (e << 24) | (the PS1 address f & 0x7FFFFF) | h, and g in D_800A32E0[n] and [n + 1]. The word at f + 4, read after
 * those stores, is ANDed with the mask D_80098798 and stored with i ORed in (after the count's increment by 2); then for each of the 24 top bits that
 * are set (bit 31 - k) the midpoint of the three halfwords at a and a2 (each sum >> 1, arithmetic; read again every time) is stored as the first 6 of
 * 8 bytes at the object D_800BE478[k] + 0xBC. The asm copies the 8 bytes of a stack slot whose fourth halfword it never writes (what the callee before
 * left there): here 0. Returns 1. The loads and stores keep the asm's order (the record's +4 word, the sources and the object pointers may lie on
 * the stores before them). */
s32 func_8003430C(u8 *a, s32 b, u8 *a2, s32 b2, s32 c, s32 d, s32 e, u8 *f, s32 g, s32 h, s32 i) {
    u32 n = D_800988E0[0];
    NearRec *r;
    u32 link;
    u32 bits;
    u32 k;
    u32 w[2];
    s16 m[4];

    if (n >= 0x3F) {
        return 0;
    }
    r = &D_800A2F48[n];
    memcpy(&w[0], a, 4);
    memcpy(&w[1], a + 4, 4);
    PS1_ORDER();
    memcpy(r, &w[0], 4);
    memcpy((u8 *)r + 4, &w[1], 4);
    link = ((u32)e << 24) | (PS1_A(f) & 0x7FFFFF) | h;
    r->flags = ((u32)b >> 2) | c | d;
    r->link = link;
    D_800A32E0[n] = g;
    PS1_ORDER();
    n++;
    r = &D_800A2F48[n];
    memcpy(&w[0], a2, 4);
    memcpy(&w[1], a2 + 4, 4);
    PS1_ORDER();
    memcpy(r, &w[0], 4);
    memcpy((u8 *)r + 4, &w[1], 4);
    r->flags = ((u32)b2 >> 2) | c | d;
    r->link = link;
    D_800A32E0[n] = g;
    PS1_ORDER();
    bits = *(u32 *)(f + 4) & D_80098798[0];
    D_800988E0[0] = D_800988E0[0] + 2;
    PS1_ORDER();
    *(u32 *)(f + 4) = bits | i;
    PS1_ORDER();
    if (bits == 0) {
        return 1;
    }
    m[3] = 0;
    for (k = 0; k < 0x18; k++, bits <<= 1) {
        if (bits > 0x7FFFFFFF) {
            u8 *obj = PS1_P(u8, D_800BE478[k]);

            m[0] = (*(s16 *)a + *(s16 *)a2) >> 1;
            m[1] = (*(s16 *)(a + 2) + *(s16 *)(a2 + 2)) >> 1;
            m[2] = (*(s16 *)(a + 4) + *(s16 *)(a2 + 4)) >> 1;
            memcpy(obj + 0xBC, m, 8);
            PS1_ORDER();
        }
    }
    return 1;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800341BC", func_8003430C);
#endif
