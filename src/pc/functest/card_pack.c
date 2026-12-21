/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets, record offsets and values derived by hand from the asm. */
/* The save-data packer in the end-to-end card check (docs/pc-card.md, "T7: card layer in C", Group B): `Save_image_build` builds the save image in
 * Cd_sector_ring (RING below) from Game_work and Player_work, the title, the display glyphs and six blocks, and the card layer saves it. All five Group B
 * functions are MATCHING (make check proves their code); this test proves what the PC does with them: the real compiled `Save_image_build`, `Save_encode_title_glyphs`,
 * `Stage_choice_get_packed`, `Stage_reset_tagged_counter` and `Stage_count_tagged_records` on `ps1ram`, with the real `Stage_idx_save_choices` (FUNCTIONAL, its own test) and the real card layer on the card
 * HLE. Parts:
 *
 *   1. `Stage_choice_get_packed`, `Stage_reset_tagged_counter`, `Stage_count_tagged_records` against models written from the asm (the walk of the records at RECS in the asm's load order, the
 *      byte, halfword and word loads and the compares), on hand-derived rows and a seeded sweep (random record lists, flag words, halfwords, groups,
 *      stages, lists that fill the table); path counters; whole-RAM comparison (a collateral store shows); flawed-model controls.
 *   2. `Save_encode_title_glyphs` against its model (seven table lookups into seven halfwords) and by construction (the title's other bytes untouched).
 *   3. The packer: a model of the asm (`model_pack`: 67D10, the header frame, the stage byte, the eight glyphs, B140, three batches of Game_work loads and
 *      stores, the two Player_work batches with the unaligned eight bytes, the seven block copies) against the C on a seeded sweep with the whole `ps1ram`
 *      compared, and an expectation by construction (`build_want`: the image sorted by destination offset from a field table that is not the model's batches,
 *      the title patched by the seven halfwords) on a ring prefilled with a sentinel, so a store the asm does not make shows. The sweep applies the model
 *      walks to the sources first (stage 5/6 walks), so the three Group B walks act inside the packer with effects the models give. Hand rows: a negative
 *      group, an empty list, stage 5 and 6 with records chosen so that the walks act, a full 16-record group (B140 stores the group word).
 *   4. The card: the packer's 0x1F00 bytes saved through the card layer (`Card_file_write`, HLE image) under BASLUS-00603-DASH00-04 on both cards and loaded back,
 *      once with the production C (the packer and the card functions) and once with the model (model packer, model card functions); the two whole
 *      observations (returns, event records, clock, model state, both images, all of `ps1ram`) must be equal, and the file in the image must be the 0x1F00 bytes
 *      of the expectation (size 0x2000, one block, free blocks 15 -> 14, the directory frame valid, the byte sum and XOR of the file by formula).
 * No card or game bytes appear in a message; the data is formula bytes. */
#include "functest.h"

#include <stdio.h>
#include <string.h>

#include "cardfix.h"
#include "clock.h"
#include "common.h"
#include "memmap.h"
#include "pc_card.h"
#include "psyq/libcard.h"
#include "runtime.h"

void Save_image_build(void);
void Save_encode_title_glyphs(void);
void Stage_idx_save_choices(void);
s32 Stage_choice_get_packed(s32 record_index);
void Stage_reset_tagged_counter(u8 *out, s32 tag);
void Stage_count_tagged_records(u8 *count, s32 tagA, u32 tagB);

#define SGN ((u32)PS1_KSEG0_BASE)
#define K(x) (SGN + (x))

/* RAM offsets (KSEG0 address minus 0x80000000) */
#define GW 0x000C1B10u     /* Game_work, 0x210 bytes */
#define PW 0x000B51B0u     /* Player_work, the first record, 0x5F4 bytes */
#define RING 0x000B5DB0u   /* Cd_sector_ring */
#define STAGE 0x000C1B60u  /* Game_stage: GW + 0x50 */
#define GRPTAB 0x00089F04u /* Stage_choice_group_by_stage: the group byte per stage */
#define GROUPS 0x000BD3B8u /* Stage_choice_words: 0x200 bytes a group */
#define SCEFLAG 0x000BE378u
#define BLK3 0x000BC9B8u
#define RECS 0x0015C000u   /* the 12-byte records of the stage's list; word +8 the node, halfword +6 */
#define NREC 0x800u
#define OBJS 0x00170000u   /* test objects, 0x40 bytes each: the first word the flag word the walks compare, +0x18 B140's pointer */
#define OBJSZ 0x40u
#define FLAGS 0x00180000u  /* test flag words for B140's pointers */
#define OUT 0x00190000u    /* where the direct walk tests store */
#define TITLE 0x0008FA64u
#define PALETTE 0x0008FA3Cu
#define ICON 0x0008F9BCu
#define GLYPHS 0x00097FD4u
#define DIGITS 0x00098800u /* Play_time_digit_hours_tens..Play_time_digit_seconds_ones */
#define IDXB 0x00098A04u
#define HTAB 0x00098124u   /* the halfword table (Save_title_slot_glyphs is its entry 1) */
#define W5 0x00089F7Cu     /* Downtown and City Hall reset and count tags, six consecutive words */
#define IMG 0x1F00u

static u8 *at(u32 off) {
    return ps1ram + off;
}
static u32 rd8(u32 off) {
    return ps1ram[off];
}
static u32 rd16(u32 off) {
    u16 v;

    memcpy(&v, ps1ram + off, 2);
    return v;
}
static u32 rd32(u32 off) {
    u32 v;

    memcpy(&v, ps1ram + off, 4);
    return v;
}
static void wr8(u32 off, u32 v) {
    ps1ram[off] = (u8)v;
}
static void wr16(u32 off, u32 v) {
    u16 h = (u16)v;

    memcpy(ps1ram + off, &h, 2);
}
static void wr32(u32 off, u32 v) {
    memcpy(ps1ram + off, &v, 4);
}

static u32 rng_state = 1;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}
static void seed(u32 s) {
    rng_state = s * 2654435761u + 0x9E3779B9u;
    if (rng_state == 0) {
        rng_state = 1;
    }
    rng();
}

/* a defect of the models for the flawed-model controls: 0 = the faithful model */
static int flaw;
enum { FLAW_MAX = 11 };

static u8 ram1[PS1_RAM_SIZE], ram2[PS1_RAM_SIZE];

/* ---- part 1: the three walks ------------------------------------------------------------------------------------------------------ */

/* The asm of Stage_choice_get_packed: a0 < 0 -> -1; the signed byte at GRPTAB + (signed Game_stage) < 0 -> -1; the word at GROUPS + (grp << 9) + ((a0 >> 4) << 2)
 * shifted right by (a0 & 15) * 2, & 3; the chain of compares with 1, 0, 2, 3 returns the value itself (the -1 at the end is not reachable). */
static s32 m_B420(s32 a0) {
    s32 grp;
    u32 w, v;

    if (a0 < 0) {
        return -1;
    }
    grp = (s8)rd8(GRPTAB + (u32)(s32)(s8)rd8(STAGE));
    if (grp < 0) {
        return -1;
    }
    w = rd32(GROUPS + ((u32)grp << 9) + (((u32)a0 >> 4) << 2));
    v = (w >> ((flaw == 1 ? (a0 & 7) : (a0 & 0xF)) * 2)) & 3;
    if (v == 1) {
        return 1;
    }
    if (v == 0) {
        return 0;
    }
    if (v == 2) {
        return 2;
    }
    if (v == 3) {
        return flaw == 2 ? 2 : 3;
    }
    return -1;
}

static unsigned c0[6], c1[5], c2[5];
enum { C0_END, C0_NULL, C0_HI, C0_D, C0_CHOICE0, C0_HIT };
enum { C1_END, C1_NULL, C1_A1, C1_A2, C1_SKIP };

/* Stage_reset_tagged_counter(out, a1): n = 1, p = the record 1's halfword; loop: node = the word at p + 2; 0 -> return; flag = the word at node; (flag & 0xFFFF0000) != a1 or the
 * halfword at p != 0 -> next; B420(n) > 0 -> store 0 at out, return; else next; n < 0x800. */
static void m_BD0C(u32 out, s32 a1) {
    u32 n, p = RECS + 12 + 6;

    for (n = 1; n < 0x800; n++, p += 12) {
        u32 node = rd32(p + 2);

        if (node == 0) {
            c0[C0_NULL]++;
            return;
        }
        if ((rd32(node - SGN) & 0xFFFF0000u) != (u32)a1) {
            c0[C0_HI]++;
            continue;
        }
        if (flaw != 3 && (s16)rd16(p) != 0) {
            c0[C0_D]++;
            continue;
        }
        if (flaw == 4 ? m_B420((s32)n) >= 0 : m_B420((s32)n) > 0) {
            c0[C0_HIT]++;
            wr32(out, 0);
            return;
        }
        c0[C0_CHOICE0]++;
    }
    c0[C0_END]++;
}

/* Stage_count_tagged_records(out, a1, a2): *out = 0 first; the same walk; (flag & 0xFFFF0000) equal to a1 or a2 and the halfword 0: *out += 1 (a byte). */
static void m_BDC0(u32 out, s32 a1, u32 a2) {
    u32 n, p = RECS + 12 + 6;

    if (flaw != 6) {
        wr8(out, 0);
    }
    for (n = 1; n < 0x800; n++, p += 12) {
        u32 node = rd32(p + 2), hi;

        if (node == 0) {
            c1[C1_NULL]++;
            return;
        }
        hi = rd32(node - SGN) & 0xFFFF0000u;
        if ((hi == (u32)a1 || (flaw != 7 && hi == a2)) && (flaw == 5 || (s16)rd16(p) == 0)) {
            wr8(out, rd8(out) + 1);
            c1[hi == (u32)a1 ? C1_A1 : C1_A2]++;
            continue;
        }
        c1[C1_SKIP]++;
    }
    c1[C1_END]++;
}

/* Stage_prepare_downtown_city_hall (stage 5 and 6 set-up) from its asm: the stage byte minus 5 below 2; stage 5: BD0C at Game_stage - 0x1C with the word at W5, BDC0 at +0x16 with
 * W5 + 4 and 0x8FFF0000; stage 6: BD0C at -0x28, -0x24, -0x20 with W5 + 8, 12, 16, BDC0 at +0x17 with W5 + 20. */
static void m_BC44(void) {
    u32 st = rd8(STAGE);

    if (st - 5 < 2) {
        if (st == 5) {
            m_BD0C(STAGE - 0x1C, (s32)rd32(W5));
            m_BDC0(STAGE + 0x16, (s32)rd32(W5 + 4), 0x8FFF0000u);
        }
        if (st == 6) {
            m_BD0C(STAGE - 0x28, (s32)rd32(W5 + 8));
            m_BD0C(STAGE - 0x24, (s32)rd32(W5 + 12));
            m_BD0C(STAGE - 0x20, (s32)rd32(W5 + 16));
            m_BDC0(STAGE + 0x17, (s32)rd32(W5 + 20), 0x8FFF0000u);
        }
    }
}

static const u32 HIS[4] = {0x12340000u, 0x56780000u, 0x8FFF0000u, 0x00010000u};

/* a scene for the walks: records 1..nrec (record 0 untouched), then a null node (unless the list fills the table), 16 objects whose flag word's high half is
 * from HIS, the halfword d zero in 2 of 3, a stage in 0..7 with a group (or a negative byte) in the table, random group words */
static void scene_walks(unsigned nrec) {
    unsigned n, k;

    memset(at(RECS), 0, NREC * 12);
    for (n = 1; n <= nrec && n < NREC; n++) {
        wr32(RECS + 12 * n + 8, K(OBJS + OBJSZ * (rng() % 16u)));
        wr16(RECS + 12 * n + 6, (rng() % 3u) ? 0u : (rng() % 9u) << (rng() % 12u));
    }
    for (k = 0; k < 16; k++) {
        wr32(OBJS + OBJSZ * k, HIS[rng() % 4u] | (rng() & 0xFFFFu));
    }
    wr8(STAGE, rng() % 8u);
    for (k = 0; k < 8; k++) {
        wr8(GRPTAB + k, (rng() % 5u) == 0 ? 0xFFu : (rng() % 4u));
    }
    for (k = 0; k < 7 * 0x80u; k++) {
        wr32(GROUPS + 4 * k, (rng() % 3u) ? rng() : 0u);
    }
}

/* the sweep: the model (flaw as set) against the real functions on the same pre-image, the whole RAM compared. Returns the number of iterations that differed. */
static unsigned walks_sweep(unsigned iters, u32 seed0) {
    static const unsigned lens[8] = {0, 1, 2, 5, 17, 100, 2046, 0x7FF};
    unsigned it, i, bad = 0;

    memset(ps1ram, 0, PS1_RAM_SIZE);
    for (it = 0; it < iters; it++) {
        s32 a1, n, want_v;
        u32 a2, out;
        int mism = 0;

        seed(seed0 + it);
        scene_walks(lens[rng() % 8u]);
        out = OUT + (rng() % 64u) * 4u;
        a1 = (rng() % 4u == 0) ? (s32)0x13370000 : (s32)HIS[rng() % 4u];
        a2 = (rng() % 3u) ? 0x8FFF0000u : HIS[rng() % 4u];
        wr32(out, 0xDEADBEEFu);
        for (i = 0; i < 6; i++) {
            wr32(W5 + 4 * i, HIS[rng() % 4u]);
        }

        memcpy(ram1, ps1ram, PS1_RAM_SIZE);
        m_BD0C(out, a1);
        memcpy(ram2, ps1ram, PS1_RAM_SIZE);
        memcpy(ps1ram, ram1, PS1_RAM_SIZE);
        Stage_reset_tagged_counter(at(out), a1);
        mism |= memcmp(ps1ram, ram2, PS1_RAM_SIZE) != 0;

        memcpy(ps1ram, ram1, PS1_RAM_SIZE);
        wr8(out, 0xAA);
        memcpy(ram1, ps1ram, PS1_RAM_SIZE);
        m_BDC0(out, a1, a2);
        memcpy(ram2, ps1ram, PS1_RAM_SIZE);
        memcpy(ps1ram, ram1, PS1_RAM_SIZE);
        Stage_count_tagged_records(at(out), a1, a2);
        mism |= memcmp(ps1ram, ram2, PS1_RAM_SIZE) != 0;

        for (i = 0; i < 16; i++) {
            n = (s32)(rng() % 0x800u) - (s32)(rng() % 3u);
            want_v = m_B420(n);
            if (flaw == 0) {
                c2[want_v < 0 ? 0 : (unsigned)want_v + 1]++;
            }
            mism |= Stage_choice_get_packed(n) != want_v;
        }
        bad += (unsigned)mism;
    }
    return bad;
}

static void put_rec(u32 n, u32 obj_idx, u32 hi, u32 d) {
    wr32(OBJS + OBJSZ * obj_idx, hi | 0x0000ABCDu);
    wr32(RECS + 12 * n + 8, K(OBJS + OBJSZ * obj_idx));
    wr16(RECS + 12 * n + 6, d);
    wr32(OBJS + OBJSZ * obj_idx + 0x18, K(FLAGS + 4 * obj_idx)); /* B140's pointer: a flag word with a non-zero top nibble (B140 keeps the choice) */
    wr32(FLAGS + 4 * obj_idx, 0x10000000u);
}

static void walks_rows(void) {
    u32 k;

    /* B420: stage 3 with group 1; the choices of records 0..6 in group 1's first word: 0, 0, 2, 1, 3, 0, 2 (record 15: 1) */
    memset(at(RECS), 0, NREC * 12);
    memset(at(GRPTAB), 0xFF, 8);
    wr8(STAGE, 3);
    wr8(GRPTAB + 3, 1);
    wr32(GROUPS + 0x200, (2u << 4) | (1u << 6) | (3u << 8) | (2u << 12) | (1u << 30));
    FT_CHECK(Stage_choice_get_packed(0) == 0 && Stage_choice_get_packed(1) == 0 && Stage_choice_get_packed(2) == 2 && Stage_choice_get_packed(3) == 1);
    FT_CHECK(Stage_choice_get_packed(4) == 3 && Stage_choice_get_packed(5) == 0 && Stage_choice_get_packed(6) == 2 && Stage_choice_get_packed(15) == 1);
    FT_CHECK(Stage_choice_get_packed(-1) == -1 && Stage_choice_get_packed(-0x7FFFFFFF - 1) == -1);
    wr32(GROUPS + 0x200 + 4, 0xFFFFFFFFu); /* records 16..31: all 3 */
    FT_CHECK(Stage_choice_get_packed(16) == 3 && Stage_choice_get_packed(31) == 3);
    wr32(GROUPS + 0x200 + 0x7C, (2u << 30)); /* word 31 of the group: records 0x1F0..0x1FF; record 0x1FF = 2 */
    FT_CHECK(Stage_choice_get_packed(0x1FF) == 2 && Stage_choice_get_packed(0x1F0) == 0);
    wr32(GROUPS + 0x200 + 0x1FC, 0x00000003u); /* the last word of the group: record 0x7F0 = 3 */
    FT_CHECK(Stage_choice_get_packed(0x7F0) == 3 && Stage_choice_get_packed(0x7F1) == 0);
    wr8(GRPTAB + 3, 0xFF); /* a negative group byte */
    FT_CHECK(Stage_choice_get_packed(2) == -1 && Stage_choice_get_packed(0) == -1);
    wr8(GRPTAB + 3, 0); /* group 0 is the first 0x200 bytes: another word */
    wr32(GROUPS, 0x000000C0u); /* record 3 = 3 */
    FT_CHECK(Stage_choice_get_packed(3) == 3 && Stage_choice_get_packed(2) == 0);
    wr8(STAGE, 0x83); /* a negative stage byte indexes before the table: the byte at GRPTAB - 125 */
    wr8(GRPTAB - 125, 0);
    FT_CHECK(Stage_choice_get_packed(3) == 3);
    wr8(GRPTAB - 125, 0xFF);
    FT_CHECK(Stage_choice_get_packed(3) == -1);

    /* BD0C and BDC0: stage 3, group 1; choices of records 1..: 2, 0, 0, 1, 3, then 3s; the records (flag high half, d):
     * 1 (8FFF, 0), 2 (1234, 0), 3 (1234, 7), 4 (1234, 0), 5 (5678, 0), 6 (5678, 0x10), 7 (8FFF, 3), 8 (5678, 0), 9 null */
    memset(at(RECS), 0, NREC * 12);
    wr8(STAGE, 3);
    wr8(GRPTAB + 3, 1);
    wr32(GROUPS + 0x200, (2u << 2) | (1u << 8) | (3u << 10) | (3u << 12) | (3u << 14) | (3u << 16));
    put_rec(1, 0, 0x8FFF0000u, 0);
    put_rec(2, 1, 0x12340000u, 0);
    put_rec(3, 2, 0x12340000u, 7);
    put_rec(4, 3, 0x12340000u, 0);
    put_rec(5, 4, 0x56780000u, 0);
    put_rec(6, 5, 0x56780000u, 0x10);
    put_rec(7, 6, 0x8FFF0000u, 3);
    put_rec(8, 7, 0x56780000u, 0);
    /* BD0C(0x1234): record 2 (choice 0) goes on, 3 has d, 4 has choice 1 > 0: out = 0 */
    wr32(OUT, 0xDEADBEEFu);
    Stage_reset_tagged_counter(at(OUT), (s32)0x12340000);
    FT_CHECK(rd32(OUT) == 0);
    /* BD0C(0x5678): record 5 has choice 3: out = 0 (only 4 bytes) */
    wr32(OUT, 0xDEADBEEFu);
    wr32(OUT + 4, 0x11223344u);
    Stage_reset_tagged_counter(at(OUT), (s32)0x56780000);
    FT_CHECK(rd32(OUT) == 0 && rd32(OUT + 4) == 0x11223344u);
    /* BD0C(0x8FFF): record 1 has choice 2: out = 0 */
    wr32(OUT, 0xDEADBEEFu);
    Stage_reset_tagged_counter(at(OUT), (s32)0x8FFF0000);
    FT_CHECK(rd32(OUT) == 0);
    /* no record has the high half: the list ends at the null node, out untouched */
    wr32(OUT, 0xDEADBEEFu);
    Stage_reset_tagged_counter(at(OUT), (s32)0x99990000);
    FT_CHECK(rd32(OUT) == 0xDEADBEEFu);
    /* BDC0(0x5678, 0x8FFF): records 1, 5, 8 count (6 and 7 have d): 3, a byte; the byte after it is left */
    wr32(OUT, 0xAAAAAAAAu);
    Stage_count_tagged_records(at(OUT), (s32)0x56780000, 0x8FFF0000u);
    FT_CHECK(rd32(OUT) == 0xAAAAAA03u);
    /* BDC0(0x1234, 0x1234): records 2 and 4: 2 */
    wr32(OUT, 0xAAAAAAAAu);
    Stage_count_tagged_records(at(OUT), (s32)0x12340000, 0x12340000u);
    FT_CHECK(rd32(OUT) == 0xAAAAAA02u);
    /* none: the byte is cleared first */
    wr32(OUT, 0xAAAAAAAAu);
    Stage_count_tagged_records(at(OUT), (s32)0x99990000, 0x99990000u);
    FT_CHECK(rd32(OUT) == 0xAAAAAA00u);
    /* all choices 0: records with the half and d = 0 are passed over */
    wr32(GROUPS + 0x200, 0);
    wr32(OUT, 0xDEADBEEFu);
    Stage_reset_tagged_counter(at(OUT), (s32)0x12340000);
    FT_CHECK(rd32(OUT) == 0xDEADBEEFu);
    memset(at(GROUPS), 0, 0x400);
    /* a full table (no null node): 0x7FF records of (8FFF, 0), choices 0: BD0C passes them all (out untouched); BDC0 counts 0x7FF in a byte: 0xFF */
    for (k = 1; k < NREC; k++) {
        wr32(RECS + 12 * k + 8, K(OBJS)); /* the object of record 1: its flag high half 8FFF */
        wr16(RECS + 12 * k + 6, 0);
    }
    wr32(OUT, 0xAAAAAAAAu);
    Stage_count_tagged_records(at(OUT), (s32)0x8FFF0000, 0x8FFF0000u);
    FT_CHECK(rd32(OUT) == 0xAAAAAAFFu);
    wr32(OUT, 0xDEADBEEFu);
    Stage_reset_tagged_counter(at(OUT), (s32)0x8FFF0000);
    FT_CHECK(rd32(OUT) == 0xDEADBEEFu);
}

/* ---- part 2: Save_encode_title_glyphs -------------------------------------------------------------------------------------------------------- */

static void m_67D10(void) {
    wr16(TITLE + 0x20, rd16(HTAB + 2 + 2 * rd8(IDXB)));
    wr16(TITLE + 0x32, rd16(HTAB + 2 * rd8(DIGITS + (flaw == 8 ? 4 : 5))));
    wr16(TITLE + 0x30, rd16(HTAB + 2 * rd8(DIGITS + 4)));
    wr16(TITLE + 0x2C, rd16(HTAB + 2 * rd8(DIGITS + 3)));
    wr16(TITLE + 0x2A, rd16(HTAB + 2 * rd8(DIGITS + 2)));
    wr16(TITLE + 0x26, rd16(HTAB + 2 * rd8(DIGITS + 1)));
    wr16(TITLE + 0x24, rd16(HTAB + 2 * rd8(DIGITS + 0)));
}

static void fill_tables(u32 s) {
    u32 i;

    for (i = 0; i < 0x100u + 2; i++) {
        wr16(HTAB + 2 * i, (u16)(i * 0x0101u + s * 0x37u + 0x3000u));
    }
    for (i = 0; i < 6; i++) {
        wr8(DIGITS + i, rng());
    }
    wr8(IDXB, rng());
}

static unsigned sweep_67D10(unsigned iters) {
    unsigned it, i, bad = 0;

    for (it = 0; it < iters; it++) {
        memset(ps1ram, 0, PS1_RAM_SIZE);
        seed(1000 + it);
        for (i = 0; i < 0x40; i++) {
            wr8(TITLE + i, 0x40 + i);
        }
        fill_tables(it + 1);
        if (it < 8) { /* the extreme digit bytes and index */
            for (i = 0; i < 6; i++) {
                wr8(DIGITS + i, (it & 1) ? 0xFF : 0);
            }
            wr8(IDXB, (it & 2) ? 0xFF : 0);
        }
        memcpy(ram1, ps1ram, PS1_RAM_SIZE);
        m_67D10();
        memcpy(ram2, ps1ram, PS1_RAM_SIZE);
        memcpy(ps1ram, ram1, PS1_RAM_SIZE);
        Save_encode_title_glyphs();
        bad += memcmp(ps1ram, ram2, PS1_RAM_SIZE) != 0;
        if (flaw == 0) {
            /* by construction: the seven halfwords are the table entries of the digits and the index, the title's other bytes are untouched */
            static const u8 touched[7] = {0x20, 0x24, 0x26, 0x2A, 0x2C, 0x30, 0x32};
            u32 j, ok = 1;

            for (i = 0; i < 0x40; i++) {
                int t = 0;

                for (j = 0; j < 7; j++) {
                    t |= (i == touched[j] || i == (u32)touched[j] + 1u);
                }
                ok &= t || rd8(TITLE + i) == 0x40 + i;
            }
            FT_CHECK(ok);
            FT_CHECK(rd16(TITLE + 0x32) == (u16)(rd8(DIGITS + 5) * 0x0101u + (it + 1) * 0x37u + 0x3000u));
            FT_CHECK(rd16(TITLE + 0x24) == (u16)(rd8(DIGITS) * 0x0101u + (it + 1) * 0x37u + 0x3000u));
            FT_CHECK(rd16(TITLE + 0x20) == (u16)((1 + rd8(IDXB)) * 0x0101u + (it + 1) * 0x37u + 0x3000u));
        }
    }
    return bad;
}

/* ---- part 3: the packer ----------------------------------------------------------------------------------------------------------- */

typedef struct {
    u8 w;          /* width in bytes: 1, 2, 4 or 8 (the unaligned pair) */
    u16 src, dst;
} Cp;

/* the asm's batches of loads and stores: each "all loads, then all stores" */
static const Cp b1[] = {{4, 0x10, 0x128}, {4, 0x14, 0x12C}, {2, 0x18, 0x130}, {2, 0x1A, 0x132}, {4, 0xC, 0x180}, {4, 0x1C, 0x184}, {4, 0x20, 0x188},
                        {4, 0x24, 0x18C}, {4, 0x28, 0x1D00}, {4, 0x2C, 0x1D04}, {4, 0x30, 0x1D08}, {4, 0x34, 0x1D0C}, {4, 0x38, 0x1D10},
                        {4, 0x3C, 0x1D14}, {2, 0x40, 0x1D18}, {2, 0x42, 0x1D1A}, {2, 0x44, 0x1D1C}};
static const Cp b2[] = {{2, 0x46, 0x1D1E}, {2, 0x48, 0x1D20}, {2, 0x4A, 0x1D22}, {4, 0x4C, 0x190}, {1, 0x50, 0x194}, {1, 0x51, 0x195}, {1, 0x52, 0x196},
                        {1, 0x53, 0x197}, {2, 0x60, 0x1D0}, {1, 0x78, 0x204}, {1, 0x79, 0x205}, {1, 0x7A, 0x206}, {1, 0x7B, 0x207}, {1, 0x7C, 0x200},
                        {1, 0x7D, 0x201}, {2, 0x62, 0x1D2}, {4, 0x64, 0x1E0}};
static const Cp b3[] = {{1, 0x54, 0x198}, {1, 0x55, 0x199}, {1, 0x56, 0x19A}, {1, 0x58, 0x19C}, {1, 0x59, 0x19D}, {1, 0x5A, 0x19E}, {1, 0x5B, 0x19F}};
static const Cp p1[] = {{8, 0x14, 0x1C0}, {2, 0x56, 0x1C8}, {2, 0x6E, 0x1CC}, {2, 0xB0, 0x1CE}, {1, 0x16A, 0x1D4}, {1, 0x16B, 0x1D5}, {1, 0x16C, 0x1D6},
                        {1, 0x170, 0x1D8}, {1, 0x171, 0x1D9}, {1, 0x172, 0x1DA}};
static const Cp p2[] = {{1, 0x173, 0x1DB}, {1, 0x44C, 0x1DC}, {1, 0x44E, 0x1DE}, {1, 0x44F, 0x1DF}, {4, 0x450, 0x208}};

static void batch(const Cp *c, unsigned n, u32 srcbase) {
    u8 v[32][8];
    unsigned i;

    for (i = 0; i < n; i++) {
        memcpy(v[i], at(srcbase + c[i].src), c[i].w);
    }
    for (i = 0; i < n; i++) {
        memcpy(at(RING + c[i].dst), v[i], c[i].w);
    }
}

typedef struct {
    u32 src, dst, n; /* bytes: Memory_copy_blocks32 copies 32-byte blocks, Memory_copy_blocks16 16-byte ones */
} Blk;
static const Blk blks[] = {{PW + 0x454, 0x20C, 0x20}, {PW + 0x474, 0x1C80, 0x80}, {PW + 0x4F4, 0x22C, 0x100}, {SCEFLAG, 0x380, 0x100},
                           {GROUPS, 0x480, 0xE00},     {BLK3, 0x1280, 0xA00},      {GW + 0x84, 0x1D40, 0xF0}};

/* the header frame as the layout says: "SC", 0x11, 1, the title (0x40), 28 zero bytes, the palette at +0x60, the icon at +0x80 */
static void m_header(u8 *buf, const u8 *title) {
    buf[0] = 0x53;
    buf[1] = 0x43;
    buf[2] = 0x11;
    buf[3] = 1;
    memcpy(buf + 4, title, 0x40);
    memset(buf + 0x44, 0, 28);
    memcpy(buf + 0x60, at(PALETTE), 0x20);
    memcpy(buf + 0x80, at(ICON), 0x80);
}

static void model_pack(void) {
    unsigned i;

    m_67D10();
    m_header(at(RING), at(TITLE));
    wr8(RING + 0x100, rd8(STAGE) + (flaw == 11));
    for (i = 0; i < 8; i++) {
        wr8(RING + 0x101 + i, rd8(GLYPHS + i));
    }
    Stage_idx_save_choices(); /* the real one: FUNCTIONAL, with its own test; stage 5 and 6 reach the three Group B walks inside it */
    batch(b1, sizeof(b1) / sizeof(b1[0]), GW);
    batch(b2, sizeof(b2) / sizeof(b2[0]) - (flaw == 9), GW);
    batch(b3, sizeof(b3) / sizeof(b3[0]), GW);
    batch(p1, sizeof(p1) / sizeof(p1[0]), PW);
    batch(p2, sizeof(p2) / sizeof(p2[0]), PW);
    for (i = 0; i < sizeof(blks) / sizeof(blks[0]); i++) {
        memmove(at(RING + blks[i].dst), at(blks[i].src), blks[i].n - (flaw == 10 && i == 4 ? 0x20 : 0));
    }
}

/* the expectation by construction: the image sorted by destination, from the layout, on a sentinel. The sources are the snapshots taken from the world the
 * packer runs on (with the effects of the stage 5/6 walks applied by the caller, from the models or hand-derived values). */
typedef struct {
    u16 dst, n;
    u8 from; /* 0 Game_work, 1 Player_work */
    u16 src;
} Fld;
static const Fld flds[] = {
    {0x128, 4, 0, 0x10},  {0x12C, 4, 0, 0x14},  {0x130, 2, 0, 0x18},  {0x132, 2, 0, 0x1A},  {0x180, 4, 0, 0xC},   {0x184, 4, 0, 0x1C},
    {0x188, 4, 0, 0x20},  {0x18C, 4, 0, 0x24},  {0x190, 4, 0, 0x4C},  {0x194, 4, 0, 0x50},  {0x198, 3, 0, 0x54},  {0x19C, 4, 0, 0x58},
    {0x1C0, 8, 1, 0x14},  {0x1C8, 2, 1, 0x56},  {0x1CC, 2, 1, 0x6E},  {0x1CE, 2, 1, 0xB0},  {0x1D0, 2, 0, 0x60},  {0x1D2, 2, 0, 0x62},
    {0x1D4, 3, 1, 0x16A}, {0x1D8, 3, 1, 0x170}, {0x1DB, 1, 1, 0x173}, {0x1DC, 1, 1, 0x44C}, {0x1DE, 2, 1, 0x44E}, {0x1E0, 4, 0, 0x64},
    {0x200, 2, 0, 0x7C},  {0x204, 4, 0, 0x78},  {0x208, 4, 1, 0x450}, {0x1D00, 24, 0, 0x28}, {0x1D18, 12, 0, 0x40},
};

static u8 want[IMG];
static u8 s_gw[0x210], s_pw[0x5F4], s_title[0x40], s_pal[0x20], s_icon[0x80], s_gly[8];
static u8 s_blk0[0x20], s_blk1[0x80], s_blk2[0x100], s_blk3[0x100], s_blk4[0xE00], s_blk5[0xA00], s_blk6[0xF0];

/* take the sources from the world as it is */
static void snapshot(void) {
    memcpy(s_gw, at(GW), sizeof(s_gw));
    memcpy(s_pw, at(PW), sizeof(s_pw));
    memcpy(s_title, at(TITLE), sizeof(s_title));
    memcpy(s_pal, at(PALETTE), sizeof(s_pal));
    memcpy(s_icon, at(ICON), sizeof(s_icon));
    memcpy(s_gly, at(GLYPHS), sizeof(s_gly));
    memcpy(s_blk0, at(PW + 0x454), sizeof(s_blk0));
    memcpy(s_blk1, at(PW + 0x474), sizeof(s_blk1));
    memcpy(s_blk2, at(PW + 0x4F4), sizeof(s_blk2));
    memcpy(s_blk3, at(SCEFLAG), sizeof(s_blk3));
    memcpy(s_blk4, at(GROUPS), sizeof(s_blk4));
    memcpy(s_blk5, at(BLK3), sizeof(s_blk5));
    memcpy(s_blk6, at(GW + 0x84), sizeof(s_blk6));
}

/* the image from the snapshots; Save_encode_title_glyphs's halfwords by construction (the table entry of each digit byte and of the index byte, read from the world) */
static void build_want(void) {
    const u8 *blk[7] = {s_blk0, s_blk1, s_blk2, s_blk3, s_blk4, s_blk5, s_blk6};
    static const u8 tpos[7] = {0x24, 0x26, 0x2A, 0x2C, 0x30, 0x32, 0x20};
    u8 title[0x40];
    unsigned i;

    memcpy(title, s_title, sizeof(title));
    for (i = 0; i < 7; i++) {
        u16 t = (u16)rd16(HTAB + 2 * (i < 6 ? rd8(DIGITS + i) : 1 + rd8(IDXB)));

        memcpy(title + tpos[i], &t, 2);
    }
    memset(want, 0xCC, sizeof(want));
    want[0] = 'S';
    want[1] = 'C';
    want[2] = 0x11;
    want[3] = 1;
    memcpy(want + 4, title, 0x40);
    memset(want + 0x44, 0, 28);
    memcpy(want + 0x60, s_pal, 0x20);
    memcpy(want + 0x80, s_icon, 0x80);
    want[0x100] = s_gw[0x50];
    memcpy(want + 0x101, s_gly, 8);
    for (i = 0; i < sizeof(flds) / sizeof(flds[0]); i++) {
        memcpy(want + flds[i].dst, (flds[i].from ? s_pw : s_gw) + flds[i].src, flds[i].n);
    }
    for (i = 0; i < 7; i++) {
        memcpy(want + blks[i].dst, blk[i], blks[i].n);
    }
}

/* random sources: Game_work, Player_work, the blocks, the title, palette, icon and glyphs from the seed; the stage byte and its group set; no records */
static void fill_world(u32 s, int stage, int grp) {
    u32 i;

    seed(s);
    for (i = 0; i < 0x210; i++) {
        wr8(GW + i, rng());
    }
    for (i = 0; i < 0x5F4; i++) {
        wr8(PW + i, rng());
    }
    for (i = 0; i < 0x100; i++) {
        wr8(SCEFLAG + i, rng());
    }
    for (i = 0; i < 0xA00; i++) {
        wr8(BLK3 + i, rng());
    }
    for (i = 0; i < 0xE00; i++) {
        wr8(GROUPS + i, rng());
    }
    for (i = 0; i < 0x40; i++) {
        wr8(TITLE + i, rng());
    }
    for (i = 0; i < 0x20; i++) {
        wr8(PALETTE + i, rng());
    }
    for (i = 0; i < 0x80; i++) {
        wr8(ICON + i, rng());
    }
    for (i = 0; i < 8; i++) {
        wr8(GLYPHS + i, rng());
    }
    fill_tables(s);
    memset(at(GRPTAB), 0xFF, 16);
    wr8(STAGE, (u32)stage);
    wr8(GRPTAB + (u32)stage, (u32)grp);
    memset(at(RECS), 0, NREC * 12);
    memset(at(RING), 0xCC, IMG);
}

static unsigned pack_cov[6];

/* the sweep: random worlds (stage 0..7, group 0..3 or negative, 0..14 records so that B140 stores no group word); the walks' effects by the models on the
 * sources, the expectation from those; then the C against the expectation and the model packer against the C over the whole RAM */
static unsigned pack_sweep(unsigned iters, u32 seed0) {
    unsigned it, i, bad = 0;

    memset(ps1ram, 0, PS1_RAM_SIZE);
    for (it = 0; it < iters; it++) {
        int stage = (int)(it % 8u), grp = (it % 5u == 0) ? -1 : (int)(it % 4u);

        fill_world(seed0 + it, stage, grp);
        scene_walks(it % 15u);
        wr8(STAGE, (u32)stage); /* scene_walks drew its own stage and groups: the world's stay */
        memset(at(GRPTAB), 0xFF, 16);
        wr8(GRPTAB + (u32)stage, (u32)grp);
        for (i = 0; i < 6; i++) {
            wr32(W5 + 4 * i, HIS[rng() % 4u]);
        }
        if (flaw == 0) {
            pack_cov[(grp < 0 ? 0 : 1) + (stage == 5 ? 2 : stage == 6 ? 4 : 0)]++;
        }
        memcpy(ram1, ps1ram, PS1_RAM_SIZE);
        m_BC44(); /* the effects of the walks on Game_work, from the models */
        snapshot();
        build_want();
        memcpy(ps1ram, ram1, PS1_RAM_SIZE);
        model_pack();
        memcpy(ram2, ps1ram, PS1_RAM_SIZE);
        memcpy(ps1ram, ram1, PS1_RAM_SIZE);
        Save_image_build();
        bad += memcmp(ps1ram, ram2, PS1_RAM_SIZE) != 0;
        if (flaw == 0) {
            FT_CHECK(memcmp(at(RING), want, IMG) == 0);
        }
    }
    return bad;
}

/* ---- hand rows of the packer ------------------------------------------------------------------------------------------------------ */

/* stage 5, group 1: BD0C(W5 = 0x1234) finds record 2 (choice 0, goes on), record 3 has d, record 4 has choice 1: stores 0 at Game_work + 0x34 and ends;
 * BDC0(W5 + 4 = 0x5678, 0x8FFF) counts records 1, 5, 8 (6 and 7 have d): 3 at Game_work + 0x66; B140 stops at the null node of record 9 and leaves the group words. */
static void rows_stage5(void) {
    memset(ps1ram, 0, PS1_RAM_SIZE);
    fill_world(77, 5, 1);
    wr32(W5, 0x12340000u);
    wr32(W5 + 4, 0x56780000u);
    put_rec(1, 0, 0x8FFF0000u, 0);
    put_rec(2, 1, 0x12340000u, 0);
    put_rec(3, 2, 0x12340000u, 7);
    put_rec(4, 3, 0x12340000u, 0);
    put_rec(5, 4, 0x56780000u, 0);
    put_rec(6, 5, 0x56780000u, 0x10);
    put_rec(7, 6, 0x8FFF0000u, 3);
    put_rec(8, 7, 0x56780000u, 0);
    wr32(GROUPS + 0x200, (3u << 2) | (0u << 4) | (3u << 6) | (1u << 8) | (3u << 10) | (3u << 12) | (3u << 14) | (3u << 16));
    snapshot();
    memset(s_gw + 0x34, 0, 4);
    s_gw[0x66] = 3;
    build_want();
    Save_image_build();
    FT_CHECK(memcmp(at(RING), want, IMG) == 0);
    FT_CHECK(rd32(GW + 0x34) == 0 && rd8(GW + 0x66) == 3);
    FT_CHECK(rd32(RECS + 8) == 1 && memcmp(at(GROUPS), s_blk4, sizeof(s_blk4)) == 0);
}

/* stage 6, group 2 (choices of records 1..3: 3): the three BD0C walks (W5 + 8 = 0x1111: record 1 hits; W5 + 12 = 0xABCD: record 2; W5 + 16 = 0x2222: record 3)
 * clear Game_work + 0x28, 0x2C, 0x30; BDC0(W5 + 20 = 0x3333, 0x8FFF) counts record 4 (0x3333, d 0) and 5 (0x8FFF, d 0) but not 6 (d 9): 2 at + 0x67. */
static void rows_stage6(void) {
    memset(ps1ram, 0, PS1_RAM_SIZE);
    fill_world(78, 6, 2);
    wr32(W5 + 8, 0x11110000u);
    wr32(W5 + 12, 0xABCD0000u);
    wr32(W5 + 16, 0x22220000u);
    wr32(W5 + 20, 0x33330000u);
    put_rec(1, 0, 0x11110000u, 0);
    put_rec(2, 1, 0xABCD0000u, 0);
    put_rec(3, 2, 0x22220000u, 0);
    put_rec(4, 3, 0x33330000u, 0);
    put_rec(5, 4, 0x8FFF0000u, 0);
    put_rec(6, 5, 0x33330000u, 9);
    wr32(GROUPS + 0x400, (3u << 2) | (3u << 4) | (3u << 6));
    snapshot();
    memset(s_gw + 0x28, 0, 12);
    s_gw[0x67] = 2;
    build_want();
    Save_image_build();
    FT_CHECK(memcmp(at(RING), want, IMG) == 0);
    FT_CHECK(rd32(GW + 0x28) == 0 && rd32(GW + 0x2C) == 0 && rd32(GW + 0x30) == 0 && rd8(GW + 0x67) == 2);
    FT_CHECK(rd32(RECS + 8) == 1);
}

/* stage 5 with a negative group: B420 answers -1, so BD0C stores nothing; BDC0 still counts (records 2 and 3: 2); B140 returns before it sets its first word */
static void rows_stage5_neg(void) {
    memset(ps1ram, 0, PS1_RAM_SIZE);
    fill_world(79, 5, -1);
    wr32(W5, 0x12340000u);
    wr32(W5 + 4, 0x56780000u);
    put_rec(1, 0, 0x12340000u, 0);
    put_rec(2, 1, 0x56780000u, 0);
    put_rec(3, 2, 0x56780000u, 0);
    snapshot();
    s_gw[0x66] = 2;
    build_want();
    Save_image_build();
    FT_CHECK(memcmp(at(RING), want, IMG) == 0);
    FT_CHECK(rd8(GW + 0x66) == 2 && rd32(RECS + 8) == 0);
}

/* a stage with no walks and an empty list: only B140's first word changes; a negative group leaves it 0 */
static void rows_plain(void) {
    memset(ps1ram, 0, PS1_RAM_SIZE);
    fill_world(80, 3, -1);
    snapshot();
    build_want();
    Save_image_build();
    FT_CHECK(memcmp(at(RING), want, IMG) == 0 && rd32(RECS + 8) == 0);
    memset(ps1ram, 0, PS1_RAM_SIZE);
    fill_world(81, 4, 2);
    snapshot();
    build_want();
    Save_image_build();
    FT_CHECK(memcmp(at(RING), want, IMG) == 0 && rd32(RECS + 8) == 1);
}

/* a full group: records 1..15 all in the list (stage 4, group 2), B140 stores the group's first word before it meets the null node of record 16: for record n the
 * choice becomes 3 if the flag word's top nibble is empty, 0 if the nibble has a bit and the halfword has none in 0xFFF, else stays; the word is in the image */
static void rows_fullgroup(void) {
    u32 n, w0, want_w;

    memset(ps1ram, 0, PS1_RAM_SIZE);
    fill_world(82, 4, 2);
    w0 = rd32(GROUPS + 0x400);
    want_w = w0;
    for (n = 1; n <= 15; n++) {
        u32 d = (n % 4 == 0) ? 0x10u : 0u, nib = (n % 3 == 0) ? 0u : 0x10000000u;

        put_rec(n, n, 0x8FFF0000u, d);
        wr32(FLAGS + 4 * n, nib);
        if (nib == 0) {
            want_w |= 3u << (2 * n);
        } else if ((d & 0xFFF) == 0) {
            want_w &= ~(3u << (2 * n));
        }
    }
    snapshot();
    memcpy(s_blk4 + 0x400, &want_w, 4);
    build_want();
    Save_image_build();
    FT_CHECK(memcmp(at(RING), want, IMG) == 0);
    FT_CHECK(rd32(GROUPS + 0x400) == want_w && want_w != w0);
    FT_CHECK(rd32(RECS + 8) == 1);
}

/* ---- part 4: through the card ----------------------------------------------------------------------------------------------------- */

static void name_of(char *dst, size_t n, int idx) {
    snprintf(dst, n, "BASLUS-00603-DASH%02d", idx);
}

static void pack_for(const CfLayer *L) {
    if (L == &cf_layer_c) {
        Save_image_build();
    } else {
        model_pack();
    }
}

/* byte sum and XOR of the first n bytes (the formula checksums of the file) */
static void sums(const u8 *p, size_t n, unsigned long *sum, unsigned *x) {
    size_t i;

    *sum = 0;
    *x = 0;
    for (i = 0; i < n; i++) {
        *sum += p[i];
        *x ^= p[i];
    }
}

enum { PK_PLAIN, PK_STAGE5, PK_STAGE6, PK_NEG5, PK_COUNT };
static u8 saved[5][IMG], back[IMG];
static unsigned pk_files;

static void check_file(const u8 *img, int idx, const u8 *exp, int blocks_used) {
    McdEntry e;
    char name[32];
    unsigned long s1, s2;
    unsigned x1, x2;
    const u8 *f;

    name_of(name, sizeof(name), idx);
    FT_CHECK(mcd_find(img, name, &e) == MCD_OK);
    f = img + (size_t)e.block * 8192;
    FT_CHECK(e.size == 0x2000 && e.block >= 1 && e.block <= 15 && mcd_dir_frame_ok(img, e.block));
    FT_CHECK(memcmp(f, exp, IMG) == 0);
    sums(f, IMG, &s1, &x1);
    sums(exp, IMG, &s2, &x2);
    FT_CHECK(s1 == s2 && x1 == x2);
    FT_CHECK(mcd_free_blocks(img) == (uint32_t)(15 - blocks_used));
    pk_files++;
}

static void sc_pack(const CfLayer *L, CfObs *o, unsigned arg) {
    static const int stages[PK_COUNT] = {4, 5, 6, 5};
    static const int groups[PK_COUNT] = {2, 1, 2, -1};
    char name[32];
    int i, nsave = arg == PK_PLAIN ? 5 : 1;

    cf_world(1, 1);
    fill_world(200 + arg, stages[arg], groups[arg]);
    if (arg == PK_STAGE5 || arg == PK_NEG5) { /* as rows_stage5: records 1 (0x1234), 2 (0x5678), 3 (0x8FFF), choices 2, 1, 2 */
        wr32(W5, 0x12340000u);
        wr32(W5 + 4, 0x56780000u);
        put_rec(1, 0, 0x12340000u, 0);
        put_rec(2, 1, 0x56780000u, 0);
        put_rec(3, 2, 0x8FFF0000u, 0);
        wr32(GROUPS + 0x200, (2u << 2) | (1u << 4) | (2u << 6));
    }
    if (arg == PK_STAGE6) {
        wr32(W5 + 8, 0x11110000u);
        wr32(W5 + 12, 0xABCD0000u);
        wr32(W5 + 16, 0x22220000u);
        wr32(W5 + 20, 0x33330000u);
        put_rec(1, 0, 0x11110000u, 0);
        put_rec(2, 1, 0xABCD0000u, 0);
        put_rec(3, 2, 0x22220000u, 0);
        put_rec(4, 3, 0x33330000u, 0);
        wr32(GROUPS + 0x400, (3u << 2) | (3u << 4) | (3u << 6));
    }
    for (i = 0; i < nsave; i++) {
        wr8(GW + 0x0C, 0x40 + i); /* another world each time: the saved images differ */
        snapshot();
        if (arg == PK_STAGE5) { /* record 1 (0x1234, choice 2) hits; BDC0 counts records 2 and 3 */
            memset(s_gw + 0x34, 0, 4);
            s_gw[0x66] = 2;
        }
        if (arg == PK_NEG5) {
            s_gw[0x66] = 2;
        }
        if (arg == PK_STAGE6) { /* records 1, 2, 3 hit (choice 3), BDC0 counts record 4 */
            memset(s_gw + 0x28, 0, 12);
            s_gw[0x67] = 1;
        }
        build_want();
        memset(at(RING), 0xCC, IMG);
        pack_for(L);
        FT_CHECK(memcmp(at(RING), want, IMG) == 0);
        memcpy(saved[i], at(RING), IMG);
        name_of(name, sizeof(name), i);
        cf_note(o, L->save(0, name, at(RING), IMG));
        FT_CHECK(o->v[o->n - 1] == 0);
        if (i == 0) {
            check_file(cf_img0, 0, saved[0], 1);
            cf_note(o, L->free_blocks(0));
            cf_note(o, L->free_blocks(1));
            FT_CHECK(o->v[o->n - 2] == 14 && o->v[o->n - 1] == 15);
        }
        cf_note(o, L->save(1, name, at(RING), IMG));
        FT_CHECK(o->v[o->n - 1] == 0);
    }
    if (arg == PK_PLAIN) {
        cf_note(o, L->free_blocks(0));
        cf_note(o, L->free_blocks(1));
        FT_CHECK(o->v[o->n - 2] == 10 && o->v[o->n - 1] == 10);
    }
    for (i = 0; i < nsave; i++) {
        name_of(name, sizeof(name), i);
        check_file(cf_img0, i, saved[i], nsave);
        check_file(cf_img1, i, saved[i], nsave);
        memset(at(RING), 0xEE, IMG); /* the load fills the ring itself */
        cf_note(o, L->load(0, name, at(RING), IMG));
        FT_CHECK(o->v[o->n - 1] == 0 && memcmp(at(RING), saved[i], IMG) == 0);
        memset(back, 0x5A, IMG);
        cf_note(o, L->load(1, name, back, IMG));
        FT_CHECK(o->v[o->n - 1] == 0 && memcmp(back, saved[i], IMG) == 0);
    }
    cf_capture(o);
}

static CfObs obs_c, obs_m;

void functest_card_pack(void) {
    unsigned a, f, bad;
    const char *d;

    /* parts 1 and 2 */
    flaw = 0;
    memset(ps1ram, 0, PS1_RAM_SIZE);
    walks_rows();
    memset(c0, 0, sizeof(c0));
    memset(c1, 0, sizeof(c1));
    memset(c2, 0, sizeof(c2));
    FT_CHECK(walks_sweep(2500, 1) == 0);
    for (a = 0; a < 6; a++) {
        FT_CHECK(c0[a] > 20);
    }
    for (a = 0; a < 5; a++) {
        FT_CHECK(c1[a] > 20 && c2[a] > 100);
    }
    FT_CHECK(sweep_67D10(300) == 0);

    /* part 3 */
    rows_plain();
    rows_stage5();
    rows_stage6();
    rows_stage5_neg();
    rows_fullgroup();
    memset(pack_cov, 0, sizeof(pack_cov));
    FT_CHECK(pack_sweep(480, 5000) == 0);
    for (a = 0; a < 6; a++) {
        FT_CHECK(pack_cov[a] >= 10);
    }

    /* flawed-model controls: every defect must be seen by the sweep it belongs to */
    for (f = 1; f <= FLAW_MAX; f++) {
        flaw = (int)f;
        if (f <= 7) {
            bad = walks_sweep(400, 1);
        } else if (f == 8) {
            bad = sweep_67D10(100);
        } else {
            bad = pack_sweep(40, 5000);
        }
        if (bad == 0) {
            fprintf(stderr, "card_pack: flaw %u not detected\n", f);
        }
        FT_CHECK(bad > 0);
    }
    flaw = 0;

    /* part 4 */
    cf_obs_init(&obs_c);
    cf_obs_init(&obs_m);
    cf_wrong = 0;
    for (a = 0; a < PK_COUNT; a++) {
        pk_files = 0;
        d = cf_run_both(sc_pack, a, &obs_c, &obs_m);
        if (d != NULL) {
            fprintf(stderr, "card_pack: scenario %u: %s\n", a, d);
        }
        FT_CHECK(d == NULL);
    }
    cf_obs_free(&obs_c);
    cf_obs_free(&obs_m);
}
