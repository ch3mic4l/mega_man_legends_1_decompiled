/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the fixture, record offsets and constants derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `func_801071D0` of the st0b overlay (src/ovl/st0b/text_80101270.c; the C symbol of the PC build is st0b__func_801071D0): the set-up of a stage record
 * that owns a row table. The expectation comes from the original asm, read instruction by instruction (func_801071D0.s of the matching build's split, 200 bytes):
 *   - the word at +0x158 = 0x02000200 and the word at +0x15C = 0x42100200 are stored, byte 0 = (byte 0 | 2) is stored in the delay slot of the first call, which is
 *     func_8002F9C4(rec, rec + 3): all three stores are visible to that callee;
 *   - then func_800322A8(rec, 0, 0);
 *   - six bytes at +0x107 + 4 k (k = 0..5) = 0xFF; byte 9 = 3; byte 0xA = 0; byte 0xD = byte 0xD + 1 (wraps at 0x100);
 *   - then the row table: Stg_rowtab_create(rec, 3, 0x8011ABFC) (the target also passes the same address as a 5th stack word, which the 3-parameter function ignores: the test cannot see it);
 *     the word at *arg1 (32 bits) = its result, and the byte 0xC of that result = 7.
 *
 * The test runs the REAL Stg_rowtab_create and func_80031418 (the pool D_8009F108 of 16 slots of 0x3C0 bytes, in-use word D_800987E8, always with a free slot: with a full pool the asm
 * stores through NULL), and records func_8002F9C4 and func_800322A8 through the generic hook (ft_gen_hook), snapshotting the first 0x160 bytes of the record at each call.
 * Expectations. (1) By construction (neither the C nor the model): the slot is the first whose bit 31 - i of the in-use word is clear; that bit is set after the call; *arg1 is the slot's
 * address, the slot's byte 0xC is 7, its row table at +0x88 has 3 rows, and the calls were func_8002F9C4(rec, rec + 3) then func_800322A8(rec, 0, 0), each seeing the stores listed
 * above. (2) `sp_model()`: the asm on a shadow of the image, with the call log; after the call the whole of ps1ram, the scratchpad and the log must equal the model's. Model-only
 * controls (each must differ from the asm model on at least three cases): the words +0x158 / +0x15C wrong, byte 0 or 1 instead of 2, the second argument rec + 4, 22A8's last argument 1,
 * five bytes of -1, the bytes 8 apart, byte 9 = 2, byte 0xA not cleared, byte 0xD not counted, two rows, the first word 0x8011ABF8, *arg1 not stored, byte 0xC = 6, the +0x158 / byte 0
 * stores after the call, and the two calls swapped. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "wraps.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void st0b__func_801071D0(void *arg0, s32 *arg1);
u8 *__real_st0b__Stg_rowtab_create(u8 *owner, s8 count, s32 first);

#define POOL_OFF 0x0009F108u  /* D_8009F108: 16 slots of 0x3C0 bytes */
#define INUSE_OFF 0x000987E8u /* D_800987E8 */
#define SLOT 0x3C0u
#define OWNER_OFF 0x000B0000u /* the stage record (outside the pool) */
#define ARG1_OFF 0x000B4000u  /* the slot that receives the new record's address */
#define SNAP 0x160u           /* the part of the record the callees are shown */
#define FIRST_WORD (PS1_KSEG0_BASE + 0x0011ABFCu)
#define NFLAW 17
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
    if (kind == FTG_F9C4)
        add_call(curlog, ps1ram, kind, hoff((const void *)(intptr_t)a), hoff((const void *)(intptr_t)b), c);
    else if (kind == FTG_22A8)
        add_call(curlog, ps1ram, kind, hoff((const void *)(intptr_t)a), b, c);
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

/* the asm on the image; flaw 0 is the asm, 1.. the model-only controls; the call log goes to lg */
static void sp_model(u8 *img, Log *lg, unsigned flaw) {
    u8 *o = img + OWNER_OFF;
    u32 i, a1, in_use, slot_off, first;
    u8 *rec;
    int k;

    lg->n = 0;
    /* PS1-layout: the stage record's words 0x158 / 0x15C, bytes 0, 1, 3, 9, 0xA, 0xD and 0x107 + 4 k */
    if (flaw != 14) {
        wr32(o + 0x158, flaw == 1 ? 0x02000201u : 0x02000200u); /* PS1-layout */
        wr32(o + 0x15C, flaw == 2 ? 0x42100201u : 0x42100200u); /* PS1-layout */
        o[0] |= (flaw == 3 ? 1 : flaw == 4 ? 0 : 2); /* PS1-layout */
    }
    if (flaw == 17) {
        add_call(lg, img, FTG_22A8, OWNER_OFF, 0, 0);
        add_call(lg, img, FTG_F9C4, OWNER_OFF, OWNER_OFF + 3, 0);
    } else {
        add_call(lg, img, FTG_F9C4, OWNER_OFF, OWNER_OFF + (flaw == 5 ? 4 : 3), 0);
        add_call(lg, img, FTG_22A8, OWNER_OFF, 0, flaw == 6 ? 1 : 0);
    }
    if (flaw == 14) {
        wr32(o + 0x158, 0x02000200u); /* PS1-layout */
        wr32(o + 0x15C, 0x42100200u); /* PS1-layout */
        o[0] |= 2; /* PS1-layout */
    }
    for (k = 0; k < (flaw == 7 ? 5 : 6); k++)
        o[0x107 + k * (flaw == 8 ? 8 : 4)] = 0xFF;
    o[9] = flaw == 9 ? 2 : 3; /* PS1-layout */
    if (flaw != 10)
        o[0xA] = 0; /* PS1-layout */
    if (flaw != 11)
        o[0xD] = (u8)(o[0xD] + 1); /* PS1-layout */

    /* func_80031418: the first slot whose bit 31 - i is clear */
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

    /* Stg_rowtab_create(owner, 3, first) */
    first = flaw == 13 ? FIRST_WORD - 4 : FIRST_WORD;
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
    rec[0x8B] = 3; /* PS1-layout */
    rec[0x93] = 0; /* PS1-layout */
    wr32(rec + 0x98, 0x2E808080u); /* PS1-layout */
    wr32(rec + 0x94, 0); /* PS1-layout */
    for (i = 0; i < (flaw == 12 ? 2u : 3u); i++) {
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

    if (flaw != 15)
        wr32(img + ARG1_OFF, PS1_KSEG0_BASE + slot_off);
    rec[0xC] = flaw == 16 ? 6 : 7; /* PS1-layout */
}

static int run_case(const char *what, u32 seed, unsigned seen[NFLAW + 1]) {
    u32 j, s = seed * 2654435761u + 12345u, in_use, sl, bit, off;
    int ok = 1;
    unsigned f;

    for (j = 0; j < PS1_RAM_SIZE; j++) /* whole image: a pattern */
        ps1ram[j] = (u8)((j * 131u + 7u + seed) >> 3);
    s = s * 1664525u + 1013904223u;
    in_use = s;
    s = s * 1664525u + 1013904223u;
    if ((in_use & 0xFFFF0000u) == 0xFFFF0000u) /* a free slot, always */
        in_use &= ~((1u << 31) >> ((s >> 16) & 15u));
    if ((seed & 3u) == 0) /* some with the first slots used and the last one free */
        in_use = (in_use | 0xFFFE0000u) & ~0x00010000u & 0xFFFFFFFFu, in_use = (in_use & 0xFFFF0000u) | (in_use & 0xFFFFu);
    wr32(ps1ram + INUSE_OFF, in_use);
    for (j = 0; j < 0x180; j++) { /* the stage record: random bytes */
        s = s * 1664525u + 1013904223u;
        ps1ram[OWNER_OFF + j] = (u8)(s >> 16);
    }
    memset(ps1ram + ARG1_OFF, 0x5A, 8);
    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);

    memcpy(exp_ram, keep_ram, PS1_RAM_SIZE);
    sp_model(exp_ram, &m_log, 0);

    curlog = &c_log;
    c_log.n = 0;
    ft_gen_hook = gen;
    st0b__func_801071D0(ps1ram + OWNER_OFF, (s32 *)(ps1ram + ARG1_OFF));
    ft_gen_hook = NULL;

    if (memcmp(ps1ram, exp_ram, PS1_RAM_SIZE) != 0) {
        for (j = 0; j < PS1_RAM_SIZE; j++)
            if (ps1ram[j] != exp_ram[j]) {
                fprintf(stderr, "st0b func_801071D0 (%s, seed %u): first difference at ram 0x%X: got 0x%02X, want 0x%02X\n", what, seed, j, ps1ram[j], exp_ram[j]);
                break;
            }
        ok = 0;
    }
    if (!logs_equal(&c_log, &m_log)) {
        fprintf(stderr, "st0b func_801071D0 (%s, seed %u): the callee log differs (C %d calls, model %d)\n", what, seed, c_log.n, m_log.n);
        ok = 0;
    }
    if (memcmp(keep_scr, g_scratch, PS1_SCRATCH_SIZE) != 0) {
        fprintf(stderr, "st0b func_801071D0 (%s): a scratchpad store\n", what);
        ok = 0;
    }

    /* (1) by construction, on the C's result */
    for (sl = 0; sl < 16; sl++)
        if ((rd32(keep_ram + INUSE_OFF) & ((1u << 31) >> sl)) == 0)
            break;
    bit = (1u << 31) >> sl;
    off = POOL_OFF + sl * SLOT;
    if (rd32(ps1ram + INUSE_OFF) != (rd32(keep_ram + INUSE_OFF) | bit) || rd32(ps1ram + ARG1_OFF) != PS1_KSEG0_BASE + off || ps1ram[off + 0xC] != 7 || ps1ram[off + 0x88] != 3 ||
        ps1ram[off + 0x8B] != 3 || ps1ram[off + 0x88 + 4 + 2] != 7 || ps1ram[off + 0x88 + 4 + 3] != keep_ram[off + 0x88 + 4 + 3] || rd32(ps1ram + off + 0x9C + 0x80 * 2 + 0x70) != FIRST_WORD + 16) {
        fprintf(stderr, "st0b func_801071D0 (%s, seed %u): by construction: slot %u: in-use %08X, *arg1 %08X, byte 0xC %02X\n", what, seed, sl, rd32(ps1ram + INUSE_OFF), rd32(ps1ram + ARG1_OFF), ps1ram[off + 0xC]);
        ok = 0;
    }
    if (c_log.n != 2 || c_log.c[0].kind != FTG_F9C4 || c_log.c[0].a != OWNER_OFF || c_log.c[0].b != OWNER_OFF + 3 || c_log.c[1].kind != FTG_22A8 || c_log.c[1].a != OWNER_OFF ||
        c_log.c[1].b != 0 || c_log.c[1].c != 0 || rd32(c_log.c[0].snap + 0x158) != 0x02000200u || rd32(c_log.c[0].snap + 0x15C) != 0x42100200u ||
        (c_log.c[0].snap[0] & 2) == 0 || c_log.c[0].snap[0] != (keep_ram[OWNER_OFF] | 2)) {
        fprintf(stderr, "st0b func_801071D0 (%s, seed %u): by construction: the calls\n", what, seed);
        ok = 0;
    }

    if (seen)
        for (f = 1; f <= NFLAW; f++) {
            memcpy(alt_ram, keep_ram, PS1_RAM_SIZE);
            sp_model(alt_ram, &a_log, f);
            if (memcmp(alt_ram, exp_ram, PS1_RAM_SIZE) != 0 || !logs_equal(&a_log, &m_log))
                seen[f]++;
        }
    return ok;
}

void functest_st0b_func_801071D0(void) {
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
            fprintf(stderr, "st0b func_801071D0: the model-only control %u differs from the asm on %u cases\n", f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    FT_CHECK(ft_gen_hook == NULL);
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, old_scr, PS1_SCRATCH_SIZE);
    free(old_ram);
}
