/* DATA-OK: test fixture, not game data (offsets and synthetic values only). */
/* Shared by the tests of func_8005BCE4 and func_8005ACA8 (src/main/game_800485E4.c, the message-window background; m7-card-t8g): the model of
 * func_8005BCE4 written from its asm (asm/us/main/nonmatchings/game_800485E4/func_8005BCE4.s of the matching build's split), in the asm's load/store order, on an
 * `SfImg` of ps1ram windows plus the primitive write pointer (the word at scratchpad 0x70, kept in a variable and compared through the scratchpad's shadow).
 * What the asm does, instruction by instruction:
 *   - v = the write pointer; the pointer := v + 0x18, then slot[0x98] := v, the pointer := v + 0x30, slot[0x9C] := v + 0x18;
 *   - the flat quad at slot[0x98]: byte +3 := 5, byte +7 := 0x28, byte +7 := byte +7 | 2, then bytes +4/+5/+6 := the colour entry arg1 of the table at D_80097F6C
 *     (6 bytes per entry: the first three bytes for this quad, the next three for the second one);
 *   - the same for slot[0x9C] with the entry's bytes 3, 4, 5;
 *   - four times (i = 0..3): v = the write pointer, the pointer := v + 0x24, slot[0xA0 + 4i] := v, byte +3 := 8, byte +7 := 0x38, then the intensities of the table
 *     at 0x80097F78 (four bytes per quad, the byte j of quad i at 0x80097F78 + 4i + j): j = 0 into bytes +4/+5/+6, j = 1 into +0xC/+0xD/+0xE, j = 2 into
 *     +0x14/+0x15/+0x16, j = 3 into +0x1C/+0x1D/+0x1E (the same byte three times, one per colour channel).
 * The model follows the asm's loads and stores in order, each image access its own statement with its own temporary: slot +0x98 is loaded before slot +0x9C is
 * stored (the pointer kept for the first length store); every later store through slot +0x98/+0x9C/+0xA0.. reloads the pointer from the slot first; the
 * allocated gradient pointer (v1) is kept for that quad's length store and reloaded afterwards; for each colour byte the destination pointer is loaded before the
 * source byte, except the last gradient channel (j = 3, third channel), where the source byte is loaded first. The addresses are any of KSEG0/KSEG1 (the low 29
 * bits index the image). The model takes a flaw number `fl` (0 = none) that changes one thing each. */
#ifndef MOJIPRIM_H
#define MOJIPRIM_H

#include "functest.h"
#include "screenfix.h"
#include "mojislot.h"
#include "psyq/libgpu.h"

#define TOPB (~(u32)PSX_TAG_ADDR_MASK) /* the tag word's length byte */

#define MP_TBL 0x00097F6Cu    /* D_80097F6C: the colour entries (6 bytes each) */
#define MP_GRAD 0x00097F78u   /* the gradient intensities (4 bytes per quad) */
#define MP_TBLLEN 0x600u      /* the window of both tables: entry numbers up to 255 */
#define MP_ENDTBL 0x0008AF18u /* D_8008AF18: the colour entry number by the end index */
#define MP_SP70 0x70u
/* the image offset of a PS1 address; an address that is not KSEG0/KSEG1 aborts in the PC build (ps1_to_host), so it counts as an access outside the windows */
static __attribute__((unused)) u32 mp_off(u32 a) {
    if ((a >> 29) != 4u && (a >> 29) != 5u) {
        sf_oob++;
    }
    return a & 0x1FFFFFFFu;
}
#define MP_OFF(a) mp_off(a)
/* the image offset of a pointer the C dereferences as a primitive struct (POLY_F4, POLY_G4): under the sanitizer build (make pc-san-test) a misaligned one is not a valid run, because UBSan's
 * alignment check flags the member access although the R3000 executes the byte stores (the normal build keeps those runs) */
static __attribute__((unused)) int mp_c_follows = 1; /* 0 around a model-only audit (no C runs, so no alignment filter) */
static __attribute__((unused)) u32 mp_prim(u32 a) {
#ifdef __SANITIZE_ADDRESS__
    if (mp_c_follows && (a & 3u) != 0) {
        sf_oob++;
    }
#endif
    return mp_off(a);
}
#define MP_PRIM(a) mp_prim(a)
#define MP_FLAW_BCE4 12
#define MP_FLAW_ORDER_COLOUR 13 /* flawed orders only an alias with the tables shows (func_8005BCE4.c) */
#define MP_FLAW_ORDER_GRAD 14
/* flawed models of the slot-pointer lifetimes (m7-card-t8g r3): 15 keeps the gradient quad's pointer for its twelve channel stores (the asm loads it again for each),
 * 16 and 17 keep the pointer of the first and the second flat quad across the three colour stores, 18 loads slot +0x98 after the store to +0x9C, 19 reloads the gradient
 * pointer for the length store instead of keeping the allocated one, 20 loads the last channel's destination pointer before its source byte. Only 15 can differ on a
 * valid run (func_8005BCE4.c, "the overlay sweep"); 16..20 are pinned equal there. */
#define MP_FLAW_KEEP_GRAD 15
#define MP_FLAW_KEEP_FLAT0 16
#define MP_FLAW_KEEP_FLAT1 17
#define MP_FLAW_LOAD98 18
#define MP_FLAW_RELOAD_V0 19
#define MP_FLAW_LAST_ORDER 20

static __attribute__((unused)) void mp_bce4(SfImg *m, u32 r, u32 arg1, u32 *sp, int fl) {
    u32 v0, a2, p, idx, i, b, src;
    static const u32 GOFF[4] = {4, 0xC, 0x14, 0x1C};

    v0 = *sp;
    a2 = v0 + 0x18u;
    *sp = a2;
    sf_st32(m, r + 0x98u, v0);
    *sp = v0 + (fl == 8 ? 0x2Cu : 0x30u);
    if (fl != MP_FLAW_LOAD98) {
        p = sf_ld32(m, r + 0x98u); /* the asm loads +0x98 BEFORE it stores +0x9C */
    }
    sf_st32(m, r + 0x9Cu, fl == 9 ? v0 + 0x14u : a2);
    if (fl == MP_FLAW_LOAD98) {
        p = sf_ld32(m, r + 0x98u);
    }
    sf_st8(m, MP_PRIM(p) + 3u, fl == 1 ? 4u : 5u);
    p = sf_ld32(m, r + 0x98u);
    sf_st8(m, MP_PRIM(p) + 7u, 0x28u);
    p = sf_ld32(m, r + 0x98u);
    b = sf_ld8(m, MP_PRIM(p) + 7u);
    sf_st8(m, MP_PRIM(p) + 7u, b | (fl == 2 ? 0u : 2u));
    idx = arg1 * (fl == 3 ? 3u : 6u);
    if (fl == MP_FLAW_ORDER_COLOUR) {
        /* flawed order: the three source bytes are loaded before the first store (only an overlap of the quad with its own table shows it) */
        u32 s3[3];

        for (i = 0; i < 3; i++) {
            s3[i] = sf_ld8(m, MP_TBL + idx + i);
        }
        for (i = 0; i < 3; i++) {
            p = sf_ld32(m, r + 0x98u);
            sf_st8(m, MP_PRIM(p) + 4u + i, (u8)s3[i]);
        }
    } else {
        for (i = 0; i < 3; i++) {
            if (fl != MP_FLAW_KEEP_FLAT0 || i == 0) {
                p = sf_ld32(m, r + 0x98u); /* the destination pointer, then the table byte, then the store */
            }
            src = sf_ld8(m, MP_TBL + idx + i);
            sf_st8(m, MP_PRIM(p) + 4u + i, (u8)src);
        }
    }
    p = sf_ld32(m, r + 0x9Cu);
    sf_st8(m, MP_PRIM(p) + 3u, 5u);
    p = sf_ld32(m, r + 0x9Cu);
    sf_st8(m, MP_PRIM(p) + 7u, 0x28u);
    p = sf_ld32(m, r + 0x9Cu);
    b = sf_ld8(m, MP_PRIM(p) + 7u);
    sf_st8(m, MP_PRIM(p) + 7u, b | (fl == 4 ? 0u : 2u));
    for (i = 0; i < 3; i++) {
        if (fl != MP_FLAW_KEEP_FLAT1 || i == 0) {
            p = sf_ld32(m, r + 0x9Cu);
        }
        src = sf_ld8(m, MP_TBL + idx + (fl == 5 ? 0u : 3u) + i);
        sf_st8(m, MP_PRIM(p) + 4u + i, (u8)src);
    }
    for (i = 0; i < 4; i++) {
        u32 j, c, q;

        v0 = *sp;
        *sp = v0 + (fl == 6 ? 0x20u : 0x24u);
        sf_st32(m, r + 0xA0u + 4u * i, v0);
        if (fl == MP_FLAW_RELOAD_V0) {
            v0 = sf_ld32(m, r + 0xA0u + 4u * i);
        }
        sf_st8(m, MP_PRIM(v0) + 3u, fl == 7 ? 9u : 8u); /* the allocated pointer v0 is kept for this store (no reload) */
        q = sf_ld32(m, r + 0xA0u + 4u * i);
        sf_st8(m, MP_PRIM(q) + 7u, fl == 10 ? 0x3Au : 0x38u);
        if (fl == MP_FLAW_ORDER_GRAD) {
            /* flawed order: the four intensities are loaded before the first channel store */
            u32 g4[4];

            for (j = 0; j < 4; j++) {
                g4[j] = sf_ld8(m, MP_GRAD + 4u * i + j);
            }
            for (j = 0; j < 4; j++) {
                for (c = 0; c < 3; c++) {
                    q = sf_ld32(m, r + 0xA0u + 4u * i);
                    sf_st8(m, MP_PRIM(q) + GOFF[j] + c, (u8)g4[j]);
                }
            }
            continue;
        }
        for (j = 0; j < 4; j++) {
            for (c = 0; c < 3; c++) {
                u32 sa = MP_GRAD + 4u * i + (fl == 11 ? 3u - j : j);

                if (fl == MP_FLAW_KEEP_GRAD) {
                    src = sf_ld8(m, sa); /* q is the pointer loaded for the code byte, kept */
                } else if (j == 3 && c == 2 && fl != MP_FLAW_LAST_ORDER) {
                    /* the last channel: the asm loads the source byte BEFORE the destination pointer */
                    src = sf_ld8(m, sa);
                    q = sf_ld32(m, r + 0xA0u + 4u * i);
                } else {
                    q = sf_ld32(m, r + 0xA0u + 4u * i);
                    src = sf_ld8(m, sa);
                }
                if (fl == MP_FLAW_BCE4 && j == 3 && c == 2) {
                    continue; /* a missing store */
                }
                sf_st8(m, MP_PRIM(q) + GOFF[j] + c, (u8)src);
            }
        }
    }
}

#endif
