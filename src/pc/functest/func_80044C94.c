/* Equivalence test of the FUNCTIONAL `func_80044C94` (src/main/game_80043F34.c): sets up an effect record of 0x40 bytes (StgFx) from its kind byte
 * f3 and three data bytes. The expectation comes from the original asm, read instruction by instruction (func_80044C94.s of the matching build's split):
 *
 *   - word 0x18 = 0x2E404040, byte 0x22 = 0x20, word 0x14 = 0x3D48002E, byte 0x23 = 0, byte 6 |= 0x20, byte 0 |= 2 (lbu, ori, sb: the other bits keep);
 *   - the byte at 3 (lbu, compared as an int, so 0..255) picks: 1 -> halfword 0x24 = 0x20, byte 3 = 1, byte 0xB = D_80097DE8;
 *     0 (the slti against 2) -> 0x24 = 0xD, byte 3 = 0, byte 0xB = D_80097DE4; 2 -> 0x24 = 0x40, byte 3 = 2, byte 0xB = D_80097DEC;
 *     3 -> 0x24 = 0x80, byte 3 = 0, byte 0xB = D_80097DE4; every other value (4..255) -> 0x24 = 0xD, byte 3 = 0, byte 0xB = D_80097DE4;
 *     the halfword store is 16 bits: byte 0x25 becomes 0;
 *   - then byte 8 is read, byte 0xA = 0 and byte 8 is stored back plus one (a byte: 0xFF wraps to 0);
 *   - nothing else is written: the other bytes of the record and the three data bytes keep their value.
 *
 * Two independent expectations per call: (1) by construction: a table row per kind value (the row's three values) applied to a snapshot field by
 * field; (2) `asm_model()`, the asm's branches in its own order on a shadow image. Neither calls the C. The data is synthetic, in `ps1ram` (the
 * record at an arbitrary offset with guard bytes around it, the three data bytes at their symbols' offsets, distinct and different per case). */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

void func_80044C94(u8 *rec);

#define REC_OFF 0x000C0000u /* an arbitrary 0x40-byte record */
#define SZ 0x40u
#define GUARD 0x20u
#define DATA_E4 0x00097DE4u /* the data symbols D_80097DE4, D_80097DE8, D_80097DEC (bytes) */
#define DATA_E8 0x00097DE8u
#define DATA_EC 0x00097DECu

static u32 rng_state = 0x44C94u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static void put32(u8 *p, u32 v) {
    memcpy(p, &v, 4);
}
static void put16(u8 *p, u32 v) {
    u16 h = (u16)v;
    memcpy(p, &h, 2);
}

/* the asm, on an image `img` whose record starts at GUARD */
static void asm_model(u8 *img, u8 e4, u8 e8, u8 ec) {
    u8 *r = img + GUARD;
    u32 t;
    u32 v1 = 0;
    put32(r + 0x18, 0x2E404040u);
    r[0x22] = 0x20;
    put32(r + 0x14, 0x3D48002Eu);
    r[0x23] = 0;
    r[6] |= 0x20;
    r[0] |= 2;
    t = r[3];
    if (t == 1) {
        put16(r + 0x24, 0x20);
        v1 = e8;
        r[3] = 1;
        r[0xB] = (u8)v1;
    } else if ((int)t < 2) {
        put16(r + 0x24, 0xD);
        r[3] = 0;
        r[0xB] = e4;
    } else if (t == 2) {
        put16(r + 0x24, 0x40);
        v1 = ec;
        r[3] = 2;
        r[0xB] = (u8)v1;
    } else if (t == 3) {
        put16(r + 0x24, 0x80);
        r[3] = 0;
        r[0xB] = e4;
    } else {
        put16(r + 0x24, 0xD);
        r[3] = 0;
        r[0xB] = e4;
    }
    r[0xA] = 0;
    r[8] = (u8)(r[8] + 1);
}

/* by construction: the table row of a kind value */
static void by_construction(u8 *img, u8 e4, u8 e8, u8 ec) {
    static const struct {
        u8 kind, f24, f3;
        int src; /* 0 = E4, 1 = E8, 2 = EC */
    } row[] = {{0, 0xD, 0, 0}, {1, 0x20, 1, 1}, {2, 0x40, 2, 2}, {3, 0x80, 0, 0}};
    u8 *r = img + GUARD;
    u8 kind = r[3];
    u8 f24 = 0xD, f3 = 0;
    int src = 0, i;
    u8 val;
    for (i = 0; i < 4; i++)
        if (row[i].kind == kind) {
            f24 = row[i].f24;
            f3 = row[i].f3;
            src = row[i].src;
        }
    val = src == 1 ? e8 : src == 2 ? ec : e4;
    r[0x18] = 0x40;
    r[0x19] = 0x40;
    r[0x1A] = 0x40;
    r[0x1B] = 0x2E;
    r[0x14] = 0x2E;
    r[0x15] = 0x00;
    r[0x16] = 0x48;
    r[0x17] = 0x3D;
    r[0x22] = 0x20;
    r[0x23] = 0;
    r[6] = (u8)(r[6] | 0x20);
    r[0] = (u8)(r[0] | 2);
    r[0x24] = f24;
    r[0x25] = 0;
    r[3] = f3;
    r[0xB] = val;
    r[0xA] = 0;
    r[8] = (u8)((r[8] + 1) & 0xFF);
}

static void run_case(u8 kind, int fill) {
    u8 img[GUARD + SZ + GUARD], snap[GUARD + SZ + GUARD], model[GUARD + SZ + GUARD], built[GUARD + SZ + GUARD];
    u8 e4 = (u8)(1 + rng() % 250), e8, ec;
    u32 k;
    int ok;
    u8 *a = ps1ram + REC_OFF - GUARD;

    do e8 = (u8)(1 + rng() % 250); while (e8 == e4);
    do ec = (u8)(1 + rng() % 250); while (ec == e4 || ec == e8);
    for (k = 0; k < sizeof(img); k++)
        img[k] = fill == 0 ? 0x00 : fill == 1 ? 0xFF : (u8)rng();
    img[GUARD + 3] = kind;
    memcpy(snap, img, sizeof(img));
    memcpy(model, img, sizeof(img));
    memcpy(built, img, sizeof(img));
    asm_model(model, e4, e8, ec);
    by_construction(built, e4, e8, ec);

    memcpy(a, img, sizeof(img));
    ps1ram[DATA_E4] = e4;
    ps1ram[DATA_E8] = e8;
    ps1ram[DATA_EC] = ec;

    func_80044C94(ps1ram + REC_OFF);

    ok = memcmp(a, model, sizeof(img)) == 0;
    if (!ok)
        for (k = 0; k < sizeof(img); k++)
            if (a[k] != model[k]) {
                fprintf(stderr, "func_80044C94(kind %u, fill %d): the asm: byte %u of the image: got 0x%02X, want 0x%02X\n", kind, fill, k, a[k], model[k]);
                break;
            }
    FT_CHECK(ok);
    ok = memcmp(a, built, sizeof(img)) == 0;
    if (!ok)
        for (k = 0; k < sizeof(img); k++)
            if (a[k] != built[k]) {
                fprintf(stderr, "func_80044C94(kind %u, fill %d): by construction: byte %u of the image: got 0x%02X, want 0x%02X\n", kind, fill, k, a[k], built[k]);
                break;
            }
    FT_CHECK(ok);
    FT_CHECK(ps1ram[DATA_E4] == e4 && ps1ram[DATA_E8] == e8 && ps1ram[DATA_EC] == ec);
    /* the model and the construction agree with each other too (a check of the test) */
    FT_CHECK(memcmp(model, built, sizeof(img)) == 0);
}

/* the record lies on the data bytes: rec = D_80097DE4 - 3, so f3 (rec+3) IS D_80097DE4; the asm reads D_80097DE4 before it stores f3 = 0 (kinds 0, 3 and 4..255),
 * so f0B (rec+0xB, which is D_80097DEC) gets the kind byte; the pre-fix C stored f3 first and copied 0. D_80097DE8 (rec+7) is untouched by the function. Expected by
 * construction with the by_construction() table fed the bytes as they are before the call (e4 = the kind, e8 = rec+7, ec = rec+0xB). */
static void alias_case(u8 kind, int fill) {
    u8 img[GUARD + SZ + GUARD], built[GUARD + SZ + GUARD];
    u32 off = DATA_E4 - 3;
    u8 *a = ps1ram + off - GUARD;
    u32 k;
    int ok;

    for (k = 0; k < sizeof(img); k++)
        img[k] = fill ? (u8)(rng() | 1u) : 0x00;
    img[GUARD + 3] = kind;
    memcpy(built, img, sizeof(img));
    by_construction(built, kind, img[GUARD + 7], img[GUARD + 0xB]);
    memcpy(a, img, sizeof(img));
    func_80044C94(ps1ram + off);
    ok = memcmp(a, built, sizeof(img)) == 0;
    if (!ok)
        for (k = 0; k < sizeof(img); k++)
            if (a[k] != built[k]) {
                fprintf(stderr, "func_80044C94(on D_80097DE4, kind %u, fill %d): byte %u of the image: got 0x%02X, want 0x%02X\n", kind, fill, k, a[k], built[k]);
                break;
            }
    FT_CHECK(ok);
    memset(a, 0, sizeof(img));
}

void functest_func_80044C94(void) {
    unsigned kind, rep;

    memset(ps1ram + REC_OFF - GUARD, 0, GUARD + SZ + GUARD);
    for (kind = 0; kind < 256; kind++) {
        run_case((u8)kind, 0);
        run_case((u8)kind, 1);
        for (rep = 0; rep < 6; rep++)
            run_case((u8)kind, 2);
    }
    memset(ps1ram + REC_OFF - GUARD, 0, GUARD + SZ + GUARD);
    for (kind = 0; kind < 256; kind++) {
        alias_case((u8)kind, 0);
        alias_case((u8)kind, 1);
    }
    ps1ram[DATA_E4] = ps1ram[DATA_E8] = ps1ram[DATA_EC] = 0;
}
