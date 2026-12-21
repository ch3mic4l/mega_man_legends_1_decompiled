/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the fixture, record offsets and constants derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `Stg_aim_state_start` of the st0b overlay (src/ovl/st0b/effects_and_shots.c; the C symbol of the PC build is st0b__Stg_aim_state_start): the start of an aim record.
 * arg0 is the stage record, arg1 the aim record. The expectation comes from the original asm, read instruction by instruction (Stg_aim_state_start.s of the matching build's split, 0x174 bytes):
 *   - byte 0 |= 6 is stored in the delay slot of Table_lookup_entry_stage(rec, 0): that store is visible to the callee, the ones below are not;
 *   - then the halfword +0x44 = 0x100, the word +0xB4 = 0x808080, the word +0x10 = 0, the halfwords +0x46 and +0x48 = 0;
 *   - arg1 +0x10 = (s16)[+0x44] << 16, +0x14 = (s16)[+0x48] << 16, +0x20 = (s16)[+0x56] << 16; arg1 +0x2C = St0b_aim_path_variant1 (0x8011B788) when byte 3 == 1, else St0b_aim_path_default (0x8011B9EC);
 *   - Stg_aim_load_path_step(rec, arg1) (the real C; the model reimplements it: it copies five halfwords of the table entry and divides three 16.16 numbers by the halfword +8 of the entry);
 *   - the words +0xBC, +0xC0, +0xC4, +0xC8 = 0;
 *   - Pool_take_small_effect() twice. A non-NULL first record gets bytes [0] = 1, [2] = 0x15, [3] = 0, [0xD] = 0, [0xC] = rec byte 1, [6] |= 0x20; a non-NULL second one [2] = 0x15, [0] = 1, [3] = 1, [0xC] = rec byte 1,
 *     [6] |= 0x20 (its byte 0xD is NOT written);
 *   - Stg_rowtab_create(rec, 2, rec + 0x14) (the target also passes two more words, which the 3-parameter function ignores: the test cannot see them); arg1 +0x28 = its result;
 *   - byte 9 = 0, byte 8 = byte 8 + 1.
 *
 * The test runs the REAL Pool_take_small_effect, Stg_rowtab_create, Pool_take_class20_actor and Stg_aim_load_path_step (the fx pool of 64 records at Pool_class80_records with the in-use words Pool_class80_in_use[0..1], the row-table pool D_8009F108 of 16 slots
 * of 0x3C0 bytes with the in-use word Pool_class20_in_use - always with a free slot: with a full pool the asm stores through NULL), and records Table_lookup_entry_stage through the generic hook (ft_gen_hook), snapshotting the first 0x160
 * bytes of the record at the call. The fx pool is tried with free records, one free record (the second Pool_take_small_effect returns NULL) and none. The two table entries get a divisor (the halfword at +8) that is neither 0 nor 0xFFFF
 * (x86 idiv traps on both). Expectations. (1) By construction (neither the C nor the model): the call is Table_lookup_entry_stage(rec, 0) and sees byte 0 | 6 and the old halfword +0x44; the fx records are the first free ones and
 * carry the fields listed above, the second one's byte 0xD stays as it was; arg1 +0x28 is the address of the first free row-table slot; the stores of the record. (2) `sp_model()`: the asm on a shadow of the image, with the call
 * log; after the call the whole of ps1ram, the scratchpad and the log must equal the model's. Model-only controls (each must differ from the asm model on at least three cases): byte 0 or'ed after the call, or 4 instead of 6,
 * +0x44 = 0x80, +0xB4 wrong, +0x10 / +0x46 / +0x48 not cleared, arg1 +0x10 not shifted, +0x20 from +0x58, the tables swapped, f18 not shifted, f24 not masked, f0C from +8, +0xC8 not cleared, the second fx's byte 0xD set (Pool_take_small_effect clears it, so the asm's missing store is not visible),
 * the byte 3 values swapped, the fx byte 0xC from byte 0, fx byte 6 |= 0x10, one fx record only, three rows, the first word rec + 0x10, arg1 +0x28 not stored, byte 9 = 1 and byte 8 not counted. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "wraps.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void st0b__Stg_aim_state_start(StgRec *rec, s32 *aim);
void __real_st0b__Stg_aim_load_path_step(u8 *owner, u8 *aim);
u8 *__real_st0b__Stg_rowtab_create(u8 *owner, s8 count, s32 first);

#define POOL_OFF 0x0009F108u  /* D_8009F108: 16 slots of 0x3C0 bytes */
#define INUSE_OFF 0x000987E8u /* Pool_class20_in_use */
#define SLOT 0x3C0u
#define FXUSE_OFF 0x00098838u /* Pool_class80_in_use[0..1] */
#define FXPOOL_OFF 0x000A3B40u /* Pool_class80_records: 2 x 32 records of 0x48 bytes */
#define TAB1_OFF 0x0011B788u  /* St0b_aim_path_variant1 */
#define TAB2_OFF 0x0011B9ECu  /* St0b_aim_path_default */
#define OWNER_OFF 0x000B0000u /* the stage record (outside the pools) */
#define ARG1_OFF 0x000B4000u  /* the aim record */
#define SNAP 0x160u           /* the part of the record the callee is shown */
#define NFLAW 24
#define MAXCALL 4

typedef struct {
    int kind;
    long long a, b, c;
    u8 snap[SNAP];
} Call;
typedef struct {
    int n;
    Call c[MAXCALL];
} Log;

static u8 keep_ram[PS1_RAM_SIZE], exp_ram[PS1_RAM_SIZE], alt_ram[PS1_RAM_SIZE];
static u8 keep_scr[PS1_SCRATCH_SIZE];
static Log c_log, m_log, a_log;
static Log *curlog;

static u32 rd32(const u8 *p) { u32 v; memcpy(&v, p, 4); return v; }
static u32 rd16(const u8 *p) { u16 v; memcpy(&v, p, 2); return v; }
static void wr32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static void wr16(u8 *p, u16 v) { memcpy(p, &v, 2); }

static void add_call(Log *lg, const u8 *img, int kind, long long a, long long b, long long c) {
    if (lg->n < MAXCALL) {
        Call *r = &lg->c[lg->n];

        r->kind = kind;
        r->a = a;
        r->b = b;
        r->c = c;
        memcpy(r->snap, img + OWNER_OFF, SNAP);
    }
    lg->n++;
}

static u32 hoff(const void *p) {
    const u8 *b = (const u8 *)p;

    if (b == NULL)
        return 0;
    return (b >= ps1ram && b < ps1ram + PS1_RAM_SIZE) ? (u32)(b - ps1ram) : 0xFFFFFFFFu;
}

static long long gen(int kind, long long a, long long b, long long c) {
    if (kind == FTG_ST0B_ROWTAB)
        return (intptr_t)__real_st0b__Stg_rowtab_create((u8 *)(intptr_t)a, (s8)b, (s32)c);
    if (kind == FTG_ST0B_23C0) {
        __real_st0b__Stg_aim_load_path_step((u8 *)(intptr_t)a, (u8 *)(intptr_t)b);
        return 0;
    }
    if (kind == FTG_F9C4)
        add_call(curlog, ps1ram, kind, hoff((const void *)(intptr_t)a), hoff((const void *)(intptr_t)b), c);
    return 0;
}

static int logs_equal(const Log *x, const Log *y) {
    int i;

    if (x->n != y->n)
        return 0;
    for (i = 0; i < x->n && i < MAXCALL; i++)
        if (x->c[i].kind != y->c[i].kind || x->c[i].a != y->c[i].a || x->c[i].b != y->c[i].b || x->c[i].c != y->c[i].c || memcmp(x->c[i].snap, y->c[i].snap, SNAP) != 0)
            return 0;
    return 1;
}

/* Pool_take_small_effect: the first free record of the two banks (offset in the image, 0 when none) */
static u32 fx_alloc(u8 *img) {
    u32 bank, i;

    for (bank = 0; bank < 2; bank++) {
        u32 w = rd32(img + FXUSE_OFF + 4 * bank);

        for (i = 0; i < 32; i++)
            if ((s32)(w << i) >= 0) {
                u32 off = FXPOOL_OFF + (i + (bank << 5)) * 0x48;
                u8 *s = img + off;

                wr32(img + FXUSE_OFF + 4 * bank, w | ((1u << 31) >> i));
                wr16(s + 2, 0); /* PS1-layout */
                wr32(s + 4, 0); /* PS1-layout */
                wr32(s + 0xC, 0); /* PS1-layout */
                wr32(s + 8, 0); /* PS1-layout */
                s[6] = 3; /* PS1-layout */
                wr32(s + 0x10, 0); /* PS1-layout */
                return off;
            }
    }
    return 0;
}

/* the asm on the image; flaw 0 is the asm, 1.. the model-only controls; the call log goes to lg */
static void sp_model(u8 *img, Log *lg, unsigned flaw) {
    u8 *o = img + OWNER_OFF, *a = img + ARG1_OFF;
    u32 i, a1, in_use, slot_off, first, tab, fx;
    u8 *rec, *src;
    s32 f04, f06, f08, f0A, ang;

    lg->n = 0;
    /* PS1-layout: the stage record's bytes 0, 1, 3, 8, 9, halfwords 0x44, 0x46, 0x48, 0x56, words 0x10, 0xB4, 0xBC..0xC8 */
    if (flaw != 1)
        o[0] |= (flaw == 2 ? 4 : 6); /* PS1-layout */
    add_call(lg, img, FTG_F9C4, OWNER_OFF, 0, 0);
    if (flaw == 1)
        o[0] |= 6; /* PS1-layout */
    wr16(o + 0x44, flaw == 3 ? 0x80 : 0x100); /* PS1-layout */
    wr32(o + 0xB4, flaw == 4 ? 0x808081u : 0x808080u); /* PS1-layout */
    if (flaw != 5)
        wr32(o + 0x10, 0); /* PS1-layout */
    if (flaw != 6)
        wr16(o + 0x46, 0); /* PS1-layout */
    if (flaw != 7)
        wr16(o + 0x48, 0); /* PS1-layout */
    wr32(a + 0x10, /* PS1-layout */ flaw == 8 ? rd16(o + 0x44) : (u32)(rd16(o + 0x44) << 16));
    wr32(a + 0x14, /* PS1-layout */ (u32)(rd16(o + 0x48) << 16));
    wr32(a + 0x20, /* PS1-layout */ (u32)(rd16(o + (flaw == 9 ? 0x58 : 0x56)) << 16));
    tab = (o[3] == 1) != (flaw == 10) ? TAB1_OFF : TAB2_OFF;
    wr32(a + 0x2C, /* PS1-layout */ PS1_KSEG0_BASE + tab);

    /* Stg_aim_load_path_step */
    /* PS1-layout: record a at +0x04..+0x1C, record o at +0x44..+0x56, table src at +0..+0xA */
    src = img + tab;
    wr16(a + 4, /* PS1-layout */ (u16)rd16(src + 8));
    wr16(a + 6, /* PS1-layout */ (u16)rd16(src + 2));
    wr16(a + 8, /* PS1-layout */ (u16)rd16(src + 4));
    wr16(a + 0xA, /* PS1-layout */ (u16)rd16(src + 6));
    wr16(a + 0xC, /* PS1-layout */ (u16)rd16(src + (flaw == 13 ? 8 : 0xA)));
    f04 = (s16)rd16(a + 4); /* PS1-layout */
    f06 = (s16)rd16(a + 6); /* PS1-layout */
    f08 = (s16)rd16(a + 8); /* PS1-layout */
    f0A = (s16)rd16(a + 0xA); /* PS1-layout */
    wr32(a + 0x18, /* PS1-layout */ (u32)((s32)((u32)(f06 - (s16)rd16(o + 0x44)) << (flaw == 11 ? 0 : 16)) / f04));
    wr32(a + 0x1C, /* PS1-layout */ (u32)((s32)((u32)(f08 - (s16)rd16(o + 0x48)) << 16) / f04));
    ang = flaw == 12 ? (s16)(f0A - (s16)rd16(o + 0x56)) : (f0A - (s16)rd16(o + 0x56)) & 0xFFF; /* PS1-layout */
    if (flaw != 12 && ang >= 0x801)
        ang -= 0x1000;
    wr32(a + 0x24, /* PS1-layout */ (u32)((s32)((u32)ang << 16) / f04));

    wr32(o + 0xBC, 0); /* PS1-layout */
    wr32(o + 0xC0, 0); /* PS1-layout */
    wr32(o + 0xC4, 0); /* PS1-layout */
    if (flaw != 14)
        wr32(o + 0xC8, 0); /* PS1-layout */

    fx = fx_alloc(img);
    if (fx != 0) {
        u8 *s = img + fx;

        s[0] = 1; /* PS1-layout */
        s[2] = 0x15; /* PS1-layout */
        s[3] = flaw == 16 ? 1 : 0; /* PS1-layout */
        s[0xD] = 0; /* PS1-layout */
        s[0xC] = flaw == 17 ? o[0] : o[1]; /* PS1-layout */
        s[6] |= (flaw == 18 ? 0x10 : 0x20); /* PS1-layout */
    }
    fx = flaw == 19 ? 0 : fx_alloc(img);
    if (fx != 0) {
        u8 *s = img + fx;

        s[2] = 0x15; /* PS1-layout */
        s[0] = 1; /* PS1-layout */
        s[3] = flaw == 16 ? 0 : 1; /* PS1-layout */
        if (flaw == 15)
            s[0xD] = 1; /* PS1-layout */
        s[0xC] = flaw == 17 ? o[0] : o[1]; /* PS1-layout */
        s[6] |= (flaw == 18 ? 0x10 : 0x20); /* PS1-layout */
    }

    /* Pool_take_class20_actor: the first slot whose bit 31 - i is clear */
    in_use = rd32(img + INUSE_OFF);
    slot_off = POOL_OFF;
    for (a1 = 0; a1 < 16; a1++, slot_off += SLOT)
        if ((s32)(in_use << a1) >= 0)
            break;
    wr32(img + INUSE_OFF, in_use | ((1u << 31) >> a1));
    rec = img + slot_off;
    wr32(rec + 0x10, 0); /* PS1-layout */
    wr32(rec + 0x78, 0); /* PS1-layout */
    wr32(rec + 4, 0); /* PS1-layout */
    wr32(rec + 0xC, 0); /* PS1-layout */
    wr32(rec + 8, 0); /* PS1-layout */
    wr32(rec + 0x74, 0); /* PS1-layout */
    wr16(rec + 2, 0); /* PS1-layout */
    rec[6] = 3; /* PS1-layout */

    /* Stg_rowtab_create(owner, 2, owner + 0x14) */
    first = PS1_KSEG0_BASE + OWNER_OFF + (flaw == 21 ? 0x10u : 0x14u);
    rec[0] = 1; /* PS1-layout */
    rec[2] = 0x12; /* PS1-layout */
    rec[3] = 2; /* PS1-layout */
    rec[0x88] = 3; /* PS1-layout */
    rec[4] = 0; /* PS1-layout */
    wr32(rec + 0xC, 0); /* PS1-layout */
    wr32(rec + 0x10, 0); /* PS1-layout */
    rec[0x89] = 0x3F; /* PS1-layout */
    rec[6] |= 0x20; /* PS1-layout */
    rec[0x8A] = o[1]; /* PS1-layout */
    rec[0x8B] = flaw == 20 ? 3 : 2; /* PS1-layout */
    rec[0x93] = 0; /* PS1-layout */
    wr32(rec + 0x98, 0x2E808080u); /* PS1-layout */
    wr32(rec + 0x94, 0); /* PS1-layout */
    for (i = 0; i < (flaw == 20 ? 3u : 2u); i++) {
        u32 e;

        rec[0x88 + 4 + i] = 7;
        for (e = 0; e < 8; e++) {
            u8 *ent = rec + 0x88 + 0x14 + 0x80 * i + 0x10 * e; /* PS1-layout */

            wr32(ent, first + 8 * i);
            ent[4] = 0; /* PS1-layout */
            ent[5] = 0; /* PS1-layout */
            wr16(ent + 6, 0); /* PS1-layout */
        }
    }
    if (flaw != 22)
        wr32(a + 0x28, PS1_KSEG0_BASE + slot_off); /* PS1-layout */
    o[9] = flaw == 23 ? 1 : 0; /* PS1-layout */
    if (flaw != 24)
        o[8] = (u8)(o[8] + 1); /* PS1-layout */
}

static u32 rnd(u32 *s) {
    *s = *s * 1664525u + 1013904223u;
    return *s >> 8;
}

static int run_case(const char *what, u32 seed, unsigned seen[NFLAW + 1]) {
    u32 j, s = seed * 2654435761u + 12345u, in_use, sl, bit, off, mode, w0, w1, k, fa, fb, idx;
    int ok = 1;
    unsigned f;
    u32 want_aim[7];

    for (j = 0; j < PS1_RAM_SIZE; j++) /* whole image: a pattern */
        ps1ram[j] = (u8)((j * 131u + 7u + seed) >> 3);
    in_use = rnd(&s) << 8 | (rnd(&s) & 0xFF);
    if ((in_use & 0xFFFF0000u) == 0xFFFF0000u) /* a free row-table slot, always */
        in_use &= ~((1u << 31) >> (rnd(&s) & 15u));
    wr32(ps1ram + INUSE_OFF, in_use);
    mode = rnd(&s) % 6;
    w0 = rnd(&s) << 8 | (rnd(&s) & 0xFF);
    w1 = rnd(&s) << 8 | (rnd(&s) & 0xFF);
    if (mode == 1 || mode == 2 || mode == 3 || mode == 5)
        w0 = 0xFFFFFFFFu;
    if (mode == 2 || mode == 4 || mode == 5)
        w1 = 0xFFFFFFFFu;
    if (mode == 3)
        w1 = ~((1u << 31) >> (rnd(&s) & 31u));
    if (mode == 4)
        w0 = ~((1u << 31) >> (rnd(&s) & 31u));
    if (mode == 5)
        w0 &= ~((1u << 31) >> (rnd(&s) & 31u)), w0 &= ~((1u << 31) >> (rnd(&s) & 31u));
    wr32(ps1ram + FXUSE_OFF, w0);
    wr32(ps1ram + FXUSE_OFF + 4, w1);
    for (j = 0; j < 0x180; j++) { /* the stage record: random bytes */
        ps1ram[OWNER_OFF + j] = (u8)rnd(&s);
    }
    if (rnd(&s) & 1)
        ps1ram[OWNER_OFF + 3] = 1;
    for (j = 0; j < 12; j++) { /* the two table entries: random; the divisor (+8) is neither 0 nor 0xFFFF */
        ps1ram[TAB1_OFF + j] = (u8)rnd(&s);
        ps1ram[TAB2_OFF + j] = (u8)rnd(&s);
    }
    if ((rd16(ps1ram + TAB1_OFF + 8) + 1u) % 0x10000u < 2u)
        wr16(ps1ram + TAB1_OFF + 8, 0x37);
    if ((rd16(ps1ram + TAB2_OFF + 8) + 1u) % 0x10000u < 2u)
        wr16(ps1ram + TAB2_OFF + 8, 0x4001);
    if (rnd(&s) & 1) /* some small divisors */
        wr16(ps1ram + TAB1_OFF + 8, (u16)(rnd(&s) % 9u + 1u));
    if (rnd(&s) & 1)
        wr16(ps1ram + TAB2_OFF + 8, (u16)(rnd(&s) % 9u + 1u));
    memset(ps1ram + ARG1_OFF, 0x5A, 0x30);
    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);

    memcpy(exp_ram, keep_ram, PS1_RAM_SIZE);
    sp_model(exp_ram, &m_log, 0);

    curlog = &c_log;
    c_log.n = 0;
    ft_gen_hook = gen;
    st0b__Stg_aim_state_start((StgRec *)(ps1ram + OWNER_OFF), (s32 *)(ps1ram + ARG1_OFF));
    ft_gen_hook = NULL;

    if (memcmp(ps1ram, exp_ram, PS1_RAM_SIZE) != 0) {
        for (j = 0; j < PS1_RAM_SIZE; j++)
            if (ps1ram[j] != exp_ram[j]) {
                fprintf(stderr, "st0b Stg_aim_state_start (%s, seed %u): first difference at ram 0x%X: got 0x%02X, want 0x%02X\n", what, seed, j, ps1ram[j], exp_ram[j]);
                break;
            }
        ok = 0;
    }
    if (!logs_equal(&c_log, &m_log)) {
        fprintf(stderr, "st0b Stg_aim_state_start (%s, seed %u): the callee log differs (C %d calls, model %d)\n", what, seed, c_log.n, m_log.n);
        ok = 0;
    }
    if (memcmp(keep_scr, g_scratch, PS1_SCRATCH_SIZE) != 0) {
        fprintf(stderr, "st0b Stg_aim_state_start (%s): a scratchpad store\n", what);
        ok = 0;
    }

    /* (1) by construction, on the C's result */
    for (sl = 0; sl < 16; sl++)
        if ((rd32(keep_ram + INUSE_OFF) & ((1u << 31) >> sl)) == 0)
            break;
    bit = (1u << 31) >> sl;
    off = POOL_OFF + sl * SLOT;
    fa = 0;
    fb = 0;
    for (idx = 0; idx < 64; idx++) /* the first two free fx records, bank 0 first */
        if ((rd32(keep_ram + FXUSE_OFF + 4 * (idx >> 5)) & ((1u << 31) >> (idx & 31))) == 0) {
            if (fa == 0)
                fa = FXPOOL_OFF + idx * 0x48;
            else if (fb == 0)
                fb = FXPOOL_OFF + idx * 0x48;
        }
    want_aim[0] = (u32)((s32)(s16)rd16(keep_ram + OWNER_OFF + 0x56) << 16);
    want_aim[1] = PS1_KSEG0_BASE + off;
    want_aim[2] = 0;
    want_aim[3] = 0;
    want_aim[4] = 0;
    want_aim[5] = 0;
    want_aim[6] = 0;
    k = 0;
    if (rd32(ps1ram + INUSE_OFF) != (rd32(keep_ram + INUSE_OFF) | bit) || rd32(ps1ram + ARG1_OFF + 0x28) != want_aim[1] || rd32(ps1ram + ARG1_OFF + 0x20) != want_aim[0] ||
        rd32(ps1ram + ARG1_OFF + 0x10) != 0x1000000u || rd32(ps1ram + ARG1_OFF + 0x14) != 0 || ps1ram[off + 0x88] != 3 || ps1ram[off + 0x8B] != 2 || ps1ram[off + 0x88 + 4 + 1] != 7 ||
        ps1ram[off + 0x88 + 4 + 2] != keep_ram[off + 0x88 + 4 + 2] || rd32(ps1ram + off + 0x9C + 0x80 + 0x70) != PS1_KSEG0_BASE + OWNER_OFF + 0x14 + 8 ||
        rd32(ps1ram + off + 0x9C) != PS1_KSEG0_BASE + OWNER_OFF + 0x14 || ps1ram[OWNER_OFF + 9] != 0 || ps1ram[OWNER_OFF + 8] != (u8)(keep_ram[OWNER_OFF + 8] + 1) ||
        rd16(ps1ram + OWNER_OFF + 0x44) != 0x100 || rd32(ps1ram + OWNER_OFF + 0xB4) != 0x808080u || (ps1ram[OWNER_OFF] & 6) != 6 ||
        rd32(ps1ram + ARG1_OFF + 0x2C) != PS1_KSEG0_BASE + (keep_ram[OWNER_OFF + 3] == 1 ? TAB1_OFF : TAB2_OFF)) {
        fprintf(stderr, "st0b Stg_aim_state_start (%s, seed %u): by construction: slot %u: in-use %08X, aim f28 %08X\n", what, seed, sl, rd32(ps1ram + INUSE_OFF), rd32(ps1ram + ARG1_OFF + 0x28));
        ok = 0;
    }
    if (fa != 0 && (ps1ram[fa] != 1 || ps1ram[fa + 2] != 0x15 || ps1ram[fa + 3] != 0 || ps1ram[fa + 0xD] != 0 || ps1ram[fa + 0xC] != keep_ram[OWNER_OFF + 1] || (ps1ram[fa + 6] & 0x20) == 0)) {
        fprintf(stderr, "st0b Stg_aim_state_start (%s, seed %u): by construction: the first fx record\n", what, seed);
        ok = 0;
    }
    if (fb != 0 && (ps1ram[fb] != 1 || ps1ram[fb + 2] != 0x15 || ps1ram[fb + 3] != 1 || ps1ram[fb + 0xD] != 0 || ps1ram[fb + 0xC] != keep_ram[OWNER_OFF + 1] || (ps1ram[fb + 6] & 0x20) == 0)) {
        fprintf(stderr, "st0b Stg_aim_state_start (%s, seed %u): by construction: the second fx record\n", what, seed);
        ok = 0;
    }
    if (c_log.n != 1 || c_log.c[0].kind != FTG_F9C4 || c_log.c[0].a != OWNER_OFF || c_log.c[0].b != 0 || c_log.c[0].snap[0] != (keep_ram[OWNER_OFF] | 6) ||
        rd16(c_log.c[0].snap + 0x44) != rd16(keep_ram + OWNER_OFF + 0x44) || rd32(c_log.c[0].snap + 0xB4) != rd32(keep_ram + OWNER_OFF + 0xB4)) {
        fprintf(stderr, "st0b Stg_aim_state_start (%s, seed %u): by construction: the call\n", what, seed);
        ok = 0;
    }
    (void)k;

    if (seen)
        for (f = 1; f <= NFLAW; f++) {
            memcpy(alt_ram, keep_ram, PS1_RAM_SIZE);
            sp_model(alt_ram, &a_log, f);
            if (memcmp(alt_ram, exp_ram, PS1_RAM_SIZE) != 0 || !logs_equal(&a_log, &m_log))
                seen[f]++;
        }
    return ok;
}

void functest_st0b_Stg_aim_state_start(void) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    u8 old_scr[PS1_SCRATCH_SIZE];
    unsigned i, f, seen[NFLAW + 1] = {0};

    FT_CHECK(old_ram != NULL);
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(old_scr, g_scratch, PS1_SCRATCH_SIZE);
    for (i = 0; i < 400; i++) {
        char name[32];

        snprintf(name, sizeof name, "random %u", i);
        FT_CHECK(run_case(name, i * 40503u + 1u, seen));
    }
    for (f = 1; f <= NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "st0b Stg_aim_state_start: the model-only control %u differs from the asm on %u cases\n", f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    FT_CHECK(ft_gen_hook == NULL);
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, old_scr, PS1_SCRATCH_SIZE);
    free(old_ram);
}
