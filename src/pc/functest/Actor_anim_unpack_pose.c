/* Equivalence test of `Actor_anim_unpack_pose` (MATCHING since m7-lane6gap1) (src/main/actor_anim.c): the animation-frame unpacker. Title rung of
 * `build/pc/fncov/default.json`. Its one callee, Memory_copy_words (a word copy), is C and runs for real. The expectation comes from the original asm,
 * read instruction by instruction (Actor_anim_unpack_pose.s of the matching build's split):
 *
 *   - the record's byte +0xAC indexes the table of words whose address is the record's word +0xA0; that word is the address of a table of
 *     frame addresses; the record's word +0x98 is the address of a byte that indexes it; the frame's 0x20 words are copied to the scratchpad at
 *     0x180 (Memory_copy_words, a do-while, 0x20 passed);
 *   - the unpack reads the copy as a stream of 75 little-endian 12-bit fields (field k = bits 12k..12k+11) and writes them as halfwords to the
 *     scratchpad from 0x120, three to a vector with the fourth halfword of every 8-byte vector skipped (never written); vector 0's three halfwords
 *     are then sign-extended from 12 bits;
 *   - the output range starts 0x60 bytes below the input and runs faster than the input is read, but stays behind it (the last write is 9 bytes
 *     below the last read), so the unpack, which reads and writes the same bytes in place, still reads every input byte unmodified; bits 900
 *     and up of the copy (the high nibble of byte 112 and the bytes after) are never used, which the asm's masks guarantee;
 *   - nothing else is written (checked on the scratchpad's first 0x400 bytes, the tables and the frame data).
 *
 * Two independent expectations per call: (1) by construction: 75 random 12-bit fields are packed LSB-first into a data block by an encoder
 * (junk in the unused tail bits), and the expected scratchpad is the old one with the 0x20 data words laid at 0x180, then the 75 fields (the first
 * three sign-extended) at their halfword slots; (2) `asm_model()`, the asm's 24-field loop body three times and the 3-field tail in its own order
 * on a shadow scratchpad (the loop body was transcribed from the asm listing by a script: one C line per instruction). Neither calls the C.
 * Synthetic data in `ps1ram`: a record with the three fields, the table of tables (256 words, each one of 16 frame tables), the frame tables
 * (256 words each, each one of 64 data blocks of 0x20 words with random guard bytes after them), the index byte. All of the record's other bytes,
 * the index byte's neighbours and the scratchpad are random. Not covered: frame, table and index addresses outside `ps1ram` (the test only builds addresses in the RAM windows above; whether any record can hold others was not audited). */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

void Actor_anim_unpack_pose(u8 *actor);

#define REC_OFF 0x000C0000u /* the record, 0xC0 bytes */
#define REC_LEN 0xC0u
#define IDX_OFF 0x000C0200u /* the byte +0x98 points at, random neighbours */
#define TT_OFF 0x000C1000u  /* table of tables: 256 words */
#define FT_OFF 0x000C2000u  /* 16 frame tables of 256 words */
#define NFT 16u
#define DB_OFF 0x000C8000u /* 64 data blocks at a 0x100 stride, 0x80 bytes used */
#define NDB 64u
#define DB_STRIDE 0x100u

static u32 rng_state = 0x33A28u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static u32 get32(const u8 *p) {
    u32 v;
    memcpy(&v, p, 4);
    return v;
}
static void put32(u8 *p, u32 v) {
    memcpy(p, &v, 4);
}

/* the shadow scratchpad of the asm model */
static u8 sp[0x400];
static u32 rd32(u32 off) {
    return get32(sp + off);
}
static u32 rd8(u32 off) {
    return sp[off];
}
static void wr16(u32 off, u32 v) {
    u16 h = (u16)v;

    memcpy(sp + off, &h, 2);
}
static u32 rd16(u32 off) {
    u16 h;

    memcpy(&h, sp + off, 2);
    return h;
}

/* (2) the asm, on the shadow scratchpad `sp` (the data already copied to 0x180) */
static void asm_model(void) {
    u32 a1 = 0x120u, a2 = 0x180u, t0 = 3u;
    u32 v0, v1;
    const u32 a3 = 0xFFF000u, t4 = 0xFFu << 24, t3 = 0x0FFF0000u, t2 = 0xF0000000u, a0 = 0xFFF00u, t1 = 0xFFF00000u;

    do {
        v0 = rd32(a2);
        t0 += -1;
        v0 = v0 & 0xFFF;
        wr16(a1, v0);
        v0 = rd32(a2);
        a1 += 2;
        v0 = v0 & a3;
        v0 = v0 >> 12;
        wr16(a1, v0);
        a1 += 2;
        v0 = rd32(a2);
        v1 = rd32(a2 + 4);
        a2 += 4;
        v0 = v0 & t4;
        v0 = v0 >> 24;
        v1 = v1 & 0xF;
        v1 = v1 << 8;
        v0 = v0 | v1;
        wr16(a1, v0);
        v0 = rd32(a2);
        a1 += 4;
        v0 = v0 & 0xFFF0;
        v0 = v0 >> 4;
        wr16(a1, v0);
        v0 = rd32(a2);
        a1 += 2;
        v0 = v0 & t3;
        v0 = v0 >> 16;
        wr16(a1, v0);
        a1 += 2;
        v0 = rd32(a2);
        v1 = rd8(a2 + 4);
        a2 += 4;
        v0 = v0 & t2;
        v0 = v0 >> 28;
        v1 = v1 << 4;
        v0 = v0 | v1;
        wr16(a1, v0);
        v0 = rd32(a2);
        a1 += 4;
        v0 = v0 & a0;
        v0 = v0 >> 8;
        wr16(a1, v0);
        a1 += 2;
        v0 = rd32(a2);
        a2 += 4;
        v0 = v0 & t1;
        v0 = v0 >> 20;
        wr16(a1, v0);
        v0 = rd32(a2);
        a1 += 2;
        v0 = v0 & 0xFFF;
        wr16(a1, v0);
        v0 = rd32(a2);
        a1 += 4;
        v0 = v0 & a3;
        v0 = v0 >> 12;
        wr16(a1, v0);
        a1 += 2;
        v0 = rd32(a2);
        v1 = rd32(a2 + 4);
        a2 += 4;
        v0 = v0 & t4;
        v0 = v0 >> 24;
        v1 = v1 & 0xF;
        v1 = v1 << 8;
        v0 = v0 | v1;
        wr16(a1, v0);
        v0 = rd32(a2);
        a1 += 2;
        v0 = v0 & 0xFFF0;
        v0 = v0 >> 4;
        wr16(a1, v0);
        v0 = rd32(a2);
        a1 += 4;
        v0 = v0 & t3;
        v0 = v0 >> 16;
        wr16(a1, v0);
        a1 += 2;
        v0 = rd32(a2);
        v1 = rd8(a2 + 4);
        a2 += 4;
        v0 = v0 & t2;
        v0 = v0 >> 28;
        v1 = v1 << 4;
        v0 = v0 | v1;
        wr16(a1, v0);
        v0 = rd32(a2);
        a1 += 2;
        v0 = v0 & a0;
        v0 = v0 >> 8;
        wr16(a1, v0);
        a1 += 4;
        v0 = rd32(a2);
        a2 += 4;
        v0 = v0 & t1;
        v0 = v0 >> 20;
        wr16(a1, v0);
        v0 = rd32(a2);
        a1 += 2;
        v0 = v0 & 0xFFF;
        wr16(a1, v0);
        v0 = rd32(a2);
        a1 += 2;
        v0 = v0 & a3;
        v0 = v0 >> 12;
        wr16(a1, v0);
        a1 += 4;
        v0 = rd32(a2);
        v1 = rd32(a2 + 4);
        a2 += 4;
        v0 = v0 & t4;
        v0 = v0 >> 24;
        v1 = v1 & 0xF;
        v1 = v1 << 8;
        v0 = v0 | v1;
        wr16(a1, v0);
        v0 = rd32(a2);
        a1 += 2;
        v0 = v0 & 0xFFF0;
        v0 = v0 >> 4;
        wr16(a1, v0);
        v0 = rd32(a2);
        a1 += 2;
        v0 = v0 & t3;
        v0 = v0 >> 16;
        wr16(a1, v0);
        a1 += 4;
        v0 = rd32(a2);
        v1 = rd8(a2 + 4);
        a2 += 4;
        v0 = v0 & t2;
        v0 = v0 >> 28;
        v1 = v1 << 4;
        v0 = v0 | v1;
        wr16(a1, v0);
        v0 = rd32(a2);
        a1 += 2;
        v0 = v0 & a0;
        v0 = v0 >> 8;
        wr16(a1, v0);
        a1 += 2;
        v0 = rd32(a2);
        a2 += 4;
        v0 = v0 & t1;
        v0 = v0 >> 20;
        wr16(a1, v0);
        a1 += 4;
    } while (t0 != 0);
    /* the tail: three fields of vector 24 (the asm's loads: the word, the word shifted, a byte and the next word) */
    v0 = rd32(a2) & 0xFFF;
    wr16(a1, v0);
    v0 = rd32(a2);
    a1 += 2;
    v0 = (v0 << 8) >> 20;
    wr16(a1, v0);
    v1 = rd32(a2 + 4);
    v0 = rd8(a2 + 3);
    v1 = (v1 & 0xF) << 8;
    v0 |= v1;
    wr16(a1 + 2, v0);
    /* sign extension of the first vector: shift left 20 as a halfword widened, arithmetic right 20 */
    v0 = rd16(0x120u);
    v1 = rd16(0x122u);
    v0 = (u32)((s32)(v0 << 20) >> 20);
    v1 = (u32)((s32)(v1 << 20) >> 20);
    wr16(0x120u, v0);
    wr16(0x122u, v1);
    v0 = rd16(0x124u);
    v0 = (u32)((s32)(v0 << 20) >> 20);
    wr16(0x124u, v0);
}

/* (1) by construction */
static u8 want_sp[0x400];

static void pack_fields(u8 *data /* 0x80 bytes */, const u32 *f /* 75 */) {
    u32 k, b;

    for (k = 0; k < 75; k++)
        for (b = 0; b < 12; b++) {
            u32 bit = k * 12u + b;

            if ((f[k] >> b) & 1u)
                data[bit >> 3] |= (u8)(1u << (bit & 7u));
            else
                data[bit >> 3] &= (u8)~(1u << (bit & 7u));
        }
}

static void put16le(u8 *p, u32 v) {
    /* PS1-layout: bytes 0 and 1 of the buffer, one little-endian halfword */
    p[0] = (u8)v;
    p[1] = (u8)(v >> 8);
}

static u32 sx12(u32 v) {
    return v & 0x800u ? (v | 0xF000u) : v;
}

static int nneg0[3], ncase, nnearz;

static void run_case(const u32 *fields, u32 idxa, u32 idxb, int hand_junk) {
    u8 *rec = ps1ram + REC_OFF;
    u32 i, k;
    u8 data[0x80];
    u32 ft_of_tt[256];
    u32 db_of[NFT][256];
    int ok;

    /* random world */
    for (i = 0; i < REC_LEN; i++)
        rec[i] = (u8)rng();
    for (i = 0; i < 0x20; i++)
        ps1ram[IDX_OFF - 0x10 + i] = (u8)rng();
    for (i = 0; i < 0x400; i++)
        g_scratch[i] = (u8)rng();
    for (i = 0; i < 256; i++) {
        ft_of_tt[i] = rng() % NFT;
        put32(ps1ram + TT_OFF + 4 * i, PS1_KSEG0_BASE + FT_OFF + 0x400u * ft_of_tt[i]);
    }
    for (k = 0; k < NFT; k++)
        for (i = 0; i < 256; i++) {
            db_of[k][i] = rng() % NDB;
            put32(ps1ram + FT_OFF + 0x400u * k + 4 * i, PS1_KSEG0_BASE + DB_OFF + DB_STRIDE * db_of[k][i]);
        }
    for (i = 0; i < NDB * DB_STRIDE; i++)
        ps1ram[DB_OFF + i] = (u8)rng();
    /* the selected block: the encoded fields, junk in the unused tail bits (random from the fill above) */
    ps1ram[IDX_OFF] = (u8)idxb;
    /* PS1-layout: the record's +0xAC index byte, the +0xA0 and +0x98 table words */
    rec[0xAC] = (u8)idxa;
    put32(rec + 0xA0, PS1_KSEG0_BASE + TT_OFF);
    put32(rec + 0x98, PS1_KSEG0_BASE + IDX_OFF);
    {
        u32 blk = DB_OFF + DB_STRIDE * db_of[ft_of_tt[idxa]][idxb];

        memcpy(data, ps1ram + blk, 0x80);
        pack_fields(data, fields);
        if (hand_junk == 1) {
            data[112] |= 0xF0; /* the unused tail all ones: bits 900.. set (the low nibble of byte 112 is field 74's top) */
            memset(data + 113, 0xFF, 0xF);
        }
        else if (hand_junk == 2) {
            data[112] &= 0x0F;
            memset(data + 113, 0, 0xF);
        }
        memcpy(ps1ram + blk, data, 0x80);
    }
    /* snapshots */
    {
        static u8 world[REC_LEN + 0x20 + 0x400 + 0x400 + NFT * 0x400 + NDB * DB_STRIDE];
        u8 *w = world;

        memcpy(w, ps1ram + REC_OFF, REC_LEN);
        w += REC_LEN;
        memcpy(w, ps1ram + IDX_OFF - 0x10, 0x20);
        w += 0x20;
        memcpy(w, ps1ram + TT_OFF, 0x400);
        w += 0x400;
        memcpy(w, g_scratch, 0x400);
        w += 0x400;
        memcpy(w, ps1ram + FT_OFF, NFT * 0x400);
        w += NFT * 0x400;
        memcpy(w, ps1ram + DB_OFF, NDB * DB_STRIDE);

        /* the expectation: scratchpad = old, the data words at 0x180, then the fields at their halfword slots, vector 0 sign-extended */
        memcpy(want_sp, g_scratch, 0x400);
        {
            u32 blk = DB_OFF + DB_STRIDE * db_of[ft_of_tt[idxa]][idxb];

            memcpy(want_sp + 0x180, ps1ram + blk, 0x80);
        }
        for (k = 0; k < 75; k++) {
            u32 v = fields[k] & 0xFFFu;

            if (k < 3)
                v = sx12(v);
            put16le(want_sp + 0x120u + (k / 3u) * 8u + (k % 3u) * 2u, v);
        }
        /* (2): the asm model on a shadow of the scratchpad with the same copy */
        memcpy(sp, g_scratch, 0x400);
        {
            u32 blk = DB_OFF + DB_STRIDE * db_of[ft_of_tt[idxa]][idxb];

            memcpy(sp + 0x180, ps1ram + blk, 0x80);
        }
        asm_model();
        FT_CHECK(memcmp(sp, want_sp, 0x400) == 0);

        Actor_anim_unpack_pose(rec);
        ok = memcmp(g_scratch, want_sp, 0x400) == 0;
        w = world;
        ok = ok && memcmp(w, ps1ram + REC_OFF, REC_LEN) == 0;
        w += REC_LEN;
        ok = ok && memcmp(w, ps1ram + IDX_OFF - 0x10, 0x20) == 0;
        w += 0x20;
        ok = ok && memcmp(w, ps1ram + TT_OFF, 0x400) == 0;
        w += 0x400 + 0x400; /* the scratchpad's snapshot is the one compared above */
        ok = ok && memcmp(w, ps1ram + FT_OFF, NFT * 0x400) == 0;
        w += NFT * 0x400;
        ok = ok && memcmp(w, ps1ram + DB_OFF, NDB * DB_STRIDE) == 0;
    }
    ncase++;
    for (k = 0; k < 3; k++)
        if (fields[k] & 0x800u)
            nneg0[k]++;
    if ((fields[0] & 0xFFFu) == 0x7FFu || (fields[0] & 0xFFFu) == 0x800u)
        nnearz++;
    if (!ok) {
        u32 d = 0;

        while (d < 0x400 && g_scratch[d] == want_sp[d])
            d++;
        fprintf(stderr, "Actor_anim_unpack_pose(index %u/%u, junk %d): memory differs from the expected image (first scratchpad difference at 0x%X)\n", idxa, idxb,
                hand_junk, d);
    }
    FT_CHECK(ok);
}

void functest_Actor_anim_unpack_pose(void) {
    u32 fields[75];
    u32 i, k, n;

    ncase = nnearz = 0;
    nneg0[0] = nneg0[1] = nneg0[2] = 0;
    /* hand-derived pin: the stream 00 01 02 .. holds the fields 0x100, 0x020, 0x403, 0x050, 0x706, 0x080 (field k = bits 12k..12k+11, little
     * endian); the first three sign-extend to themselves (bit 11 clear); the unpacker puts them at halfwords 0, 1, 2 and 4, 5, 6 */
    {
        u8 *rec = ps1ram + REC_OFF;
        u32 blk = DB_OFF;

        for (i = 0; i < REC_LEN; i++)
            rec[i] = 0;
        for (i = 0; i < 0x400; i++)
            g_scratch[i] = (u8)(0xA0u + (i & 7u));
        for (i = 0; i < 0x80; i++)
            ps1ram[blk + i] = (u8)i;
        for (i = 0; i < 256; i++) { /* every table entry leads to the one block */
            put32(ps1ram + TT_OFF + 4 * i, PS1_KSEG0_BASE + FT_OFF);
            put32(ps1ram + FT_OFF + 4 * i, PS1_KSEG0_BASE + blk);
        }
        /* PS1-layout: the record's +0xAC index byte, the +0xA0 and +0x98 table words */
        rec[0xAC] = 0;
        put32(rec + 0xA0, PS1_KSEG0_BASE + TT_OFF);
        put32(rec + 0x98, PS1_KSEG0_BASE + IDX_OFF);
        ps1ram[IDX_OFF] = 0;
        Actor_anim_unpack_pose(rec);
        FT_CHECK(*(u16 *)(g_scratch + 0x120) == 0x100);
        FT_CHECK(*(u16 *)(g_scratch + 0x122) == 0x020);
        FT_CHECK(*(u16 *)(g_scratch + 0x124) == 0x403);
        /* the pad halfword of vector 0 is never written */
        FT_CHECK(g_scratch[0x126] == (u8)(0xA0u + (0x126u & 7u)) && g_scratch[0x127] == (u8)(0xA0u + (0x127u & 7u)));
        FT_CHECK(*(u16 *)(g_scratch + 0x128) == 0x050);
        FT_CHECK(*(u16 *)(g_scratch + 0x12A) == 0x706);
        FT_CHECK(*(u16 *)(g_scratch + 0x12C) == 0x080);
    }
    /* edges of the signed first vector: each of the three, each of 0x000, 0x7FF, 0x800, 0xFFF, other fields random */
    for (k = 0; k < 3; k++) {
        static const u32 ed[] = {0x000u, 0x001u, 0x7FFu, 0x800u, 0x801u, 0xFFEu, 0xFFFu};

        for (n = 0; n < sizeof(ed) / sizeof(ed[0]); n++)
            for (i = 0; i < 3; i++) {
                u32 j;

                for (j = 0; j < 75; j++)
                    fields[j] = rng() & 0xFFFu;
                fields[k] = ed[n];
                run_case(fields, (u8)rng(), (u8)rng(), (int)i);
            }
    }
    /* every field all-ones / all-zeros / alternating, the index bytes at their ends */
    for (n = 0; n < 6; n++) {
        static const u32 ends[] = {0u, 255u, 0u, 255u, 0u, 255u};

        for (i = 0; i < 75; i++)
            fields[i] = n < 2 ? 0xFFFu : n < 4 ? 0x000u : ((i & 1u) ? 0xAAAu : 0x555u);
        run_case(fields, ends[n], ends[(n + 1u) % 6u], (int)(n % 3u));
        run_case(fields, 255u - ends[n], ends[n], (int)((n + 1u) % 3u));
    }
    /* one field at a time set to its top bit and to all ones: a mutation that moves one field by a bit, or reads a wrong byte */
    for (k = 0; k < 75; k++) {
        u32 j;

        for (j = 0; j < 75; j++)
            fields[j] = 0;
        fields[k] = 0xFFFu;
        run_case(fields, (u8)rng(), (u8)rng(), 1);
        fields[k] = 0x800u;
        run_case(fields, (u8)rng(), (u8)rng(), 0);
        for (j = 0; j < 75; j++)
            fields[j] = 0xFFFu;
        fields[k] = 0u;
        run_case(fields, (u8)rng(), (u8)rng(), 2);
    }
    /* every index pair of the two tables: all 65,536 (the two bytes are the halves of a 16-bit counter), random fields */
    for (n = 0; n < 65536u; n++) {
        for (i = 0; i < 75; i++)
            fields[i] = rng() & 0xFFFu;
        run_case(fields, n & 255u, (n >> 8) & 255u, (int)(n % 3u));
    }
    for (n = 0; n < 3000; n++) {
        for (i = 0; i < 75; i++)
            fields[i] = rng() & 0xFFFu;
        run_case(fields, rng() & 255u, rng() & 255u, (int)(rng() % 3u));
    }
    FT_CHECK(ncase > 7000);
    FT_CHECK(nneg0[0] > 1000 && nneg0[1] > 1000 && nneg0[2] > 1000);
    FT_CHECK(nnearz > 10);
}
