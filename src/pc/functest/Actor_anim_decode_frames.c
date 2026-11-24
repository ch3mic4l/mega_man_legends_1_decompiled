/* Equivalence test of the FUNCTIONAL `Actor_anim_decode_frames` (src/main/actor_anim.c): unpacks the two packed animation frames an actor record selects into
 * the scratchpad. The expectation comes from the original asm, read instruction by instruction (Actor_anim_decode_frames.s of the matching build's split):
 *
 *   - the frame address: the animation number (byte +0xAC for the first frame, +0x104 for the second) picks a table by its high nibble taken as a signed
 *     value (`sll 24, sra 28`, then `sltiu 9`): 0..3 the table at 0x800DD604, 4..5 the one at 0x800ED600 (0x800EF600 when the record byte +0x170 is not
 *     0), 6..7 the one at 0x800F1600 (0x800F3600 when +0x171 is not 0), everything else (0x80..0xFF) the one at 0x800E9600; the word index is the number
 *     minus 0, 0x40, 0x60, 0x80; the table's word is a list of frame addresses, and the list is indexed by the byte the record's word +0x98 (first) or
 *     +0xFC (second) points to;
 *   - Memory_copy_words copies 0x12 words of the first frame to scratchpad 0x164 and 0xC words of the second to 0x1D0 (both copies before any unpacking);
 *   - the packed words are a stream of little-endian 12-bit fields (fields 0..7 of a group of three words: w0 & 0xFFF, (w0 >> 12) & 0xFFF, w0 >> 24 |
 *     (w1 & 0xF) << 8, (w1 >> 4) & 0xFFF, (w1 >> 16) & 0xFFF, w1 >> 28 | (w2 & 0xFF) << 4, (w2 >> 8) & 0xFFF, w2 >> 20), stored as halfwords: the first
 *     frame's 37 fields at the 37 offsets below, ten halfwords between them cleared, then the halfword at 0x19C = the byte at 0x19C << 4 (the original has
 *     overwritten the word at 0x198's high half, which holds the nibble it adds, with the 12-bit field it stored at 0x19A: the nibble is 0); the second
 *     frame's 21 fields at 0x1A0.. and six cleared halfwords; then the halfwords at 0x120, 0x122 and 0x124 are sign-extended from 12 bits;
 *   - every other byte of the scratchpad keeps its value (the pad halfwords between the vectors, the copies' tails).
 *
 * The in-place unpacking of the original was checked offline against this model on 300 random records and frames with an R3000 interpreter of the
 * split's text, which found the 0x19C quirk. Two expectations per call here, neither calls the C: (1) by construction from the layout (a 64-bit window on
 * the bit stream; the table by number ranges); (2) the asm's word arithmetic per group of three words. Synthetic data in `ps1ram` (the record, the pointer
 * bytes, two frame lists, eight frames with guard bytes after the packed words, the six tables' words) and in the scratchpad. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

void Actor_anim_decode_frames(void *rec);

#define REC_OFF 0x00140000u /* an arbitrary record, 0x180 bytes used */
#define REC_SZ 0x180u
#define IDX1_OFF 0x00141000u /* the frame index bytes (the record's +0x98 and +0xFC words point here) */
#define IDX2_OFF 0x00141010u
#define FL1_OFF 0x00141100u /* the two frame lists (four words each) */
#define FL2_OFF 0x00141200u
#define FR_OFF 0x00142000u /* eight frames of 0x100 bytes: the packed words, then random guard bytes */
#define FR_SZ 0x100u
#define NFR 8u
#define SC_LO 0x0F0u /* the scratchpad range compared (the function writes 0x120..0x1E5 and copies up to 0x1FF) */
#define SC_HI 0x240u

static u32 rng_state = 0x329D4u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static void put32(u8 *p, u32 v) {
    memcpy(p, &v, 4);
}
static u32 get32(const u8 *p) {
    u32 v;
    memcpy(&v, p, 4);
    return v;
}
static void put16(u8 *p, u32 v) {
    u16 h = (u16)v;
    memcpy(p, &h, 2);
}

/* the halfword offsets of the fields (in stream order) and of the cleared halfwords: first frame, then second */
static const u16 B1[37] = {0x120, 0x122, 0x124, 0x128, 0x12A, 0x12C, 0x130, 0x132, 0x134, 0x138, 0x13A, 0x13C, 0x140, 0x14A, 0x14C, 0x150, 0x152, 0x154, 0x158,
                           0x162, 0x164, 0x168, 0x16A, 0x16C, 0x170, 0x172, 0x174, 0x178, 0x180, 0x182, 0x184, 0x188, 0x18A, 0x18C, 0x190, 0x198, 0x19A};
static const u16 Z1[10] = {0x142, 0x144, 0x148, 0x15A, 0x15C, 0x160, 0x17A, 0x17C, 0x192, 0x194};
static const u16 B2[21] = {0x1A0, 0x1A2, 0x1A4, 0x1A8, 0x1AA, 0x1AC, 0x1B0, 0x1B2, 0x1B4, 0x1B8, 0x1BA, 0x1BC, 0x1C0, 0x1CA, 0x1CC, 0x1D0, 0x1D2, 0x1D4, 0x1D8, 0x1E2, 0x1E4};
static const u16 Z2[6] = {0x1C2, 0x1C4, 0x1C8, 0x1DA, 0x1DC, 0x1E0};

/* the tables by number range */
static u32 table_slot(u8 sel, u8 f170, u8 f171) {
    if (sel < 0x40)
        return PS1_KSEG0_BASE + 0xDD604u + sel * 4u;
    if (sel < 0x60)
        return (f170 ? PS1_KSEG0_BASE + 0xEF600u : PS1_KSEG0_BASE + 0xED600u) + (sel - 0x40u) * 4u;
    if (sel < 0x80)
        return (f171 ? PS1_KSEG0_BASE + 0xF3600u : PS1_KSEG0_BASE + 0xF1600u) + (sel - 0x60u) * 4u;
    return PS1_KSEG0_BASE + 0xE9600u + (sel - 0x80u) * 4u;
}

/* (1) field k of a byte stream by a 64-bit window */
static u32 field_a(const u8 *s, u32 k) {
    unsigned long long w = 0;
    u32 i, bit = k * 12;
    for (i = 0; i < 3; i++)
        w |= (unsigned long long)s[bit / 8 + i] << (8 * i);
    return (u32)(w >> (bit % 8)) & 0xFFF;
}

/* (2) field j (0..7) of group g (three words) as the asm's masks and shifts */
static u32 field_b(const u8 *s, u32 k) {
    const u8 *p = s + (k / 8) * 12;
    u32 w0 = get32(p), w1 = get32(p + 4), w2 = get32(p + 8);
    switch (k % 8) {
    case 0: return w0 & 0xFFF;
    case 1: return (w0 & 0xFFF000) >> 12;
    case 2: return (w0 >> 24) | ((w1 & 0xF) << 8);
    case 3: return (w1 & 0xFFF0) >> 4;
    case 4: return (w1 & 0x0FFF0000) >> 16;
    case 5: return (w1 >> 28) | ((w2 & 0xFF) << 4);
    case 6: return (w2 & 0xFFF00) >> 8;
    default: return w2 >> 20;
    }
}

typedef u32 (*FieldFn)(const u8 *, u32);

/* the expected scratchpad range after the call, from the scratchpad before it and the two frames' bytes */
static void expect(u8 *sc, const u8 *fr1, const u8 *fr2, FieldFn field) {
    unsigned i;
    u32 v;
    memcpy(sc + 0x164, fr1, 0x48);
    memcpy(sc + 0x1D0, fr2, 0x30);
    for (i = 0; i < 37; i++)
        put16(sc + B1[i], field(fr1, i));
    for (i = 0; i < 10; i++)
        put16(sc + Z1[i], 0);
    put16(sc + 0x19C, (u32)fr1[0x38] << 4);
    for (i = 0; i < 21; i++)
        put16(sc + B2[i], field(fr2, i));
    for (i = 0; i < 6; i++)
        put16(sc + Z2[i], 0);
    for (i = 0x120; i <= 0x124; i += 2) {
        v = sc[i] | (sc[i + 1] << 8);
        v &= 0xFFF;
        if (v & 0x800)
            v |= 0xF000;
        put16(sc + i, v);
    }
}

static void run_case(u8 sel, u8 f, u8 f170, u8 f171, int fill, unsigned low) {
    u8 sc[SC_HI - SC_LO], ea[SC_HI - SC_LO], eb[SC_HI - SC_LO];
    u8 frsnap[NFR * FR_SZ], *fr = ps1ram + FR_OFF;
    u8 *rec = ps1ram + REC_OFF;
    u32 slot1 = table_slot(sel, f170, f171), slot2 = table_slot(f, f170, f171);
    u32 i1 = rng() % 4, i2 = rng() % 4, n1 = rng() % NFR, n2 = rng() % NFR, k, p1, p2;
    u32 old1, old2;
    u8 *t1 = ps1ram + (slot1 & PS1_RAM_MASK), *t2 = ps1ram + (slot2 & PS1_RAM_MASK);
    int ok;
    u8 old_low[0x100], low_snapshot[0x100];
    memcpy(old_low, ps1ram, sizeof(old_low));
    ps1ram[0] = (u8)(rng() % 4);
    if (low & 1) i1 = ps1ram[0];
    if (low & 2) i2 = ps1ram[0];

    memset(rec, fill == 0 ? 0 : fill == 1 ? 0xFF : 0x5A, REC_SZ);
    rec[0xAC] = sel;
    rec[0x104] = f;
    rec[0x170] = f170;
    rec[0x171] = f171;
    put32(rec + 0x98, (low & 1) ? 0 : PS1_KSEG0_BASE + IDX1_OFF); /* PS1-layout */
    put32(rec + 0xFC, (low & 2) ? 0 : PS1_KSEG0_BASE + IDX2_OFF); /* PS1-layout */
    ps1ram[IDX1_OFF] = (u8)i1;
    ps1ram[IDX2_OFF] = (u8)i2;
    for (k = 0; k < 4; k++) {
        put32(ps1ram + FL1_OFF + k * 4, PS1_KSEG0_BASE + FR_OFF + ((k == i1 ? n1 : (n1 + k) % NFR) * FR_SZ));
        put32(ps1ram + FL2_OFF + k * 4, PS1_KSEG0_BASE + FR_OFF + ((k == i2 ? n2 : (n2 + 1 + k) % NFR) * FR_SZ));
    }
    for (k = 0; k < NFR * FR_SZ; k++)
        fr[k] = (u8)rng();
    memcpy(frsnap, fr, sizeof(frsnap));
    old1 = get32(t1);
    old2 = get32(t2);
    put32(t1, PS1_KSEG0_BASE + FL1_OFF);
    put32(t2, PS1_KSEG0_BASE + FL2_OFF); /* the same slot: both frames use the second list */
    /* Low lists and packed frames are independent of the entry-byte cases.
     * Construct each chain in RAM, then let both instruction models read it. */
    if (low & 0x30)
        for (k = 0; k < sizeof(low_snapshot); ++k) ps1ram[k] = (u8)rng();
    if (low & 0x0C)
        for (k = 0; k < 4; ++k)
            put32(ps1ram + k * 4, PS1_KSEG0_BASE + FR_OFF + k * FR_SZ);
    if (low & 4) put32(t1, 0);
    if (low & 8) put32(t2, 0);
    if (low & 16) put32(ps1ram + (get32(t1) & PS1_RAM_MASK) + i1 * 4, 0);
    if (low & 32) put32(ps1ram + (get32(t2) & PS1_RAM_MASK) + i2 * 4, 0);
    memcpy(low_snapshot, ps1ram, sizeof(low_snapshot));
    p1 = get32(ps1ram + (get32(t1) & PS1_RAM_MASK) + i1 * 4); /* the frame the first selection reaches */
    p2 = get32(ps1ram + (get32(t2) & PS1_RAM_MASK) + i2 * 4);
    for (k = 0; k < sizeof(sc); k++)
        sc[k] = fill == 0 ? 0 : fill == 1 ? 0xFF : (u8)rng();
    memcpy(g_scratch + SC_LO, sc, sizeof(sc));
    memcpy(ea, sc, sizeof(sc));
    memcpy(eb, sc, sizeof(sc));
    /* the models work on a scratchpad image based at 0: sc is indexed from SC_LO */
    {
        u8 img_a[0x240], img_b[0x240];
        memcpy(img_a + SC_LO, sc, sizeof(sc));
        memcpy(img_b + SC_LO, sc, sizeof(sc));
        expect(img_a, ps1ram + (p1 & PS1_RAM_MASK), ps1ram + (p2 & PS1_RAM_MASK), field_a);
        expect(img_b, ps1ram + (p1 & PS1_RAM_MASK), ps1ram + (p2 & PS1_RAM_MASK), field_b);
        memcpy(ea, img_a + SC_LO, sizeof(sc));
        memcpy(eb, img_b + SC_LO, sizeof(sc));
    }

    Actor_anim_decode_frames(rec);

    ok = memcmp(g_scratch + SC_LO, ea, sizeof(sc)) == 0;
    if (!ok)
        for (k = 0; k < sizeof(sc); k++)
            if (g_scratch[SC_LO + k] != ea[k]) {
                fprintf(stderr, "Actor_anim_decode_frames(sel 0x%02X, f 0x%02X, flags %u%u, fill %d): by construction: scratchpad 0x%X: got 0x%02X, want 0x%02X\n", sel, f, f170, f171, fill, SC_LO + k,
                        g_scratch[SC_LO + k], ea[k]);
                break;
            }
    FT_CHECK(ok);
    ok = memcmp(g_scratch + SC_LO, eb, sizeof(sc)) == 0;
    if (!ok)
        for (k = 0; k < sizeof(sc); k++)
            if (g_scratch[SC_LO + k] != eb[k]) {
                fprintf(stderr, "Actor_anim_decode_frames(sel 0x%02X, f 0x%02X, flags %u%u, fill %d): word model: scratchpad 0x%X: got 0x%02X, want 0x%02X\n", sel, f, f170, f171, fill, SC_LO + k,
                        g_scratch[SC_LO + k], eb[k]);
                break;
            }
    FT_CHECK(ok);
    FT_CHECK(memcmp(ea, eb, sizeof(sc)) == 0); /* the two models agree (a check of the test) */
    FT_CHECK(memcmp(fr, frsnap, sizeof(frsnap)) == 0); /* the frames are only read */
    /* put the table words back (the two slots may be one) */
    put32(t2, old2);
    put32(t1, old1);
    FT_CHECK(memcmp(ps1ram, low_snapshot, sizeof(low_snapshot)) == 0);
    memcpy(ps1ram, old_low, sizeof(old_low));
}

void functest_Actor_anim_decode_frames(void) {
    unsigned sel, flags;

    /* every animation number for the first frame, the second frame's number another one (so the two tables differ mostly), the four flag
     * combinations and three scratchpad fills: every table, flag, range edge and the wrap of the signed nibble is reached */
    for (sel = 0; sel < 256; sel++)
        for (flags = 0; flags < 4; flags++) {
            run_case((u8)sel, (u8)(sel * 13 + 5), flags & 1, flags >> 1, 2, 0);
            run_case((u8)sel, (u8)(sel * 13 + 5), flags & 1, flags >> 1, 0, 0);
            run_case((u8)sel, (u8)(255 - sel), flags & 1, flags >> 1, 1, 0);
        }
    /* both frames reaching the same slot (same number) */
    for (sel = 0; sel < 256; sel++)
        run_case((u8)sel, (u8)sel, (u8)(sel & 1), (u8)((sel >> 1) & 1), 2, 0);
    /* Either animation entry, or both, can be zero during Cardon scene 18.
     * The original LBU reads the index from low RAM, with the same models. */
    for (sel = 1; sel <= 3; ++sel)
        for (flags = 0; flags < 4; ++flags) {
            run_case(0x80, 0x80, flags & 1, flags >> 1, 2, sel);
            run_case(0x80, 0, flags & 1, flags >> 1, 0, sel);
            run_case(0, 0x80, flags & 1, flags >> 1, 1, sel);
        }
    /* A zero list, zero packed frame, or both: each unconditional pointer
     * follow is tested without relying on the entry-zero setup above. */
    {
        static const unsigned chains[] = {4, 8, 12, 16, 32, 48, 60};
        unsigned c;
        for (c = 0; c < sizeof(chains) / sizeof(chains[0]); ++c)
            for (flags = 0; flags < 4; ++flags) {
                run_case(0x80, 0x81, flags & 1, flags >> 1, 2, chains[c]);
                run_case(0x80, 0x80, flags & 1, flags >> 1, 0, chains[c]);
            }
    }
    memset(g_scratch + SC_LO, 0, SC_HI - SC_LO);
    memset(ps1ram + REC_OFF, 0, REC_SZ);
}
