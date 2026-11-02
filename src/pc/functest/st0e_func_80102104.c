/* DATA-OK: test fixtures, not game data. The hex literals are record offsets and values derived by hand from the asm. */
/* Equivalence test of `func_80102104` of the st0e overlay (src/ovl/st0e/text_8010148C.c; the C symbol of the PC build is st0e__func_80102104): the setup of a stage record
 * that ends in the per-frame handler func_801021D4.
 * The asm (func_80102104.s of the matching build's split, 0xDC bytes), in order, s0 = the record:
 *   - halfwords +0x54 and +0x58 = 0; byte +0 = byte +0 | 2 (stored in the delay slot of the call); func_8002F9C4(rec, 0);
 *   - word +0x158 = 0x02000200; word +0x15C = 0x200 (a whole word, over +0x15E); the byte +2 is the index into the pointer table D_80098844 (one PS1 address per type); the type
 *     record's byte +8 is read (unsigned) as a2; halfword +0x15E = 0x4210; bytes +8 and +0x74 = 1; words +0x78 and +0x10 = D_801102C8 (a PS1 address); byte +0xAC = 0;
 *     halfwords +0x6E, +0xB0, +0xB2 = a2; func_800322A8(rec, 0, 0);
 *   - halfwords +0x46, +0x44, +0x48 = 0; halfword +0x4E = 0x30 (stored in the delay slot of the call); func_801021D4(rec) through an unprototyped declaration, a1 and a2 left as
 *     they are (the callee never reads them: the recording double logs 0, 0).
 *
 * Expectations. (1) `model()`: the asm above in its order on an image of ps1ram, the three callees as **recording doubles** (wraps.h: the generic hook `ft_gen_hook`; a test double of
 * pc_functest only; func_801021D4 is C in the same translation unit, so the double needs FUNCTEST_OVL_DOUBLES): one log record per call (arguments as RAM offsets, a snapshot of the record
 * at the call), the doubles change nothing. The C's call log and the whole of ps1ram must equal the model's.
 * (2) By construction (independent of the model, every case): the stores of the list above, the descriptor byte read from the table. Model-only controls (each must differ from the asm
 * model on at least three cases): +0 |= 1, +0x54 / +0x58 not cleared, +0x158 or +0x15C wrong, the table index not +2, the descriptor byte +7 or +9, +0xAC not cleared, +0x6E / +0xB0 /
 * +0xB2 not stored, +0x15E = 0x4211, +8 = 2, +0x74 = 0, +0x78 not stored, +0x10 off by 4 or not stored, +0x46 / +0x44 / +0x48 not cleared, +0x4E = 0x31, the two first calls swapped, the third
 * argument of func_800322A8 1, +0 stored after the first call, +0xAC stored after the second call, +0x4E stored after the last call. */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "ovl/stgrec.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void st0e__func_80102104(StgRec *rec, s32 arg1, s32 arg2);

#define REC 0x001F0000u /* the record */
#define SZ_R 0x400u
#define TAB1 0x00098844u /* D_80098844: the PS1 address of the pointer table */
#define PT 0x001A0000u   /* the pointer table: one PS1 address per type (256 entries) */
#define RR 0x001B0000u   /* the type records, 16 of 0x10 bytes; PT[i] = KSEG0 | RR + (i & 15) * 0x10 */
#define D102C8 0x001102C8u /* D_801102C8 as a RAM offset */
#define NFLAW 27
#define MAXCALL 4

typedef struct {
    int kind;
    long long v[3];
    u8 rec[SZ_R];
} Call;
typedef struct {
    int n;
    Call c[MAXCALL];
} Log;

static Log mlog, clog;
static u8 pat_ram[PS1_RAM_SIZE], keep_ram[PS1_RAM_SIZE], img[PS1_RAM_SIZE], alt[PS1_RAM_SIZE];
static u8 keep_scr[PS1_SCRATCH_SIZE];

static u32 rd16(const u8 *p) { u16 h; memcpy(&h, p, 2); return h; }
static u32 rd32(const u8 *p) { u32 w; memcpy(&w, p, 4); return w; }
static void wr16(u8 *p, u32 v) { u16 h = (u16)v; memcpy(p, &h, 2); }
static void wr32(u8 *p, u32 v) { memcpy(p, &v, 4); }

static u32 hoff(const void *p) {
    const u8 *b = (const u8 *)p;

    if (b == NULL)
        return 0;
    return (b >= ps1ram && b < ps1ram + PS1_RAM_SIZE) ? (u32)(b - ps1ram) : 0xFFFFFFFFu;
}

static void log_call(Log *l, const u8 *ram, int kind, long long a, long long b, long long c) {
    if (l->n < MAXCALL) {
        Call *r = &l->c[l->n];

        memset(r, 0, sizeof *r);
        r->kind = kind;
        r->v[0] = a;
        r->v[1] = b;
        r->v[2] = c;
        memcpy(r->rec, ram + REC, SZ_R);
    }
    l->n++;
}

/* the C's callees: pointer arguments become RAM offsets */
static long long gen(int kind, long long a, long long b, long long c) {
    if (kind == FTG_F9C4)
        log_call(&clog, ps1ram, kind, hoff((const void *)(intptr_t)a), hoff((const void *)(intptr_t)b), 0);
    else if (kind == FTG_22A8)
        log_call(&clog, ps1ram, kind, hoff((const void *)(intptr_t)a), b, c);
    else if (kind == FTG_ST0E_21D4) /* called with the record alone (the callee never reads a1/a2): log 0, 0 as the model does */
        log_call(&clog, ps1ram, kind, hoff((const void *)(intptr_t)a), 0, 0);
    else
        log_call(&clog, ps1ram, -kind, a, b, c);
    return 0;
}

/* the asm on the image `im`; flaw 0 is the asm, 1.. the model-only controls */
static void model(u8 *im, Log *l, unsigned flaw) {
    u8 *r = im + REC;
    u32 tab, ent, a2, idx;

    /* PS1-layout: the record's offsets, as in the asm above */
    if (flaw != 2)
        wr16(r + 0x54, 0);
    if (flaw != 3)
        wr16(r + 0x58, 0);
    if (flaw == 26)
        ; /* +0 stored after the first call */
    else
        r[0] = (u8)(r[0] | (flaw == 1 ? 1 : 2));
    if (flaw == 22) {
        log_call(l, im, FTG_22A8, REC, 0, 0); /* swapped with the next call */
        log_call(l, im, FTG_F9C4, REC, 0, 0);
    } else {
        log_call(l, im, FTG_F9C4, REC, 0, 0);
    }
    if (flaw == 26)
        r[0] = (u8)(r[0] | 2); /* PS1-layout */
    /* PS1-layout: the record's stores at 0x158, 0x15C, 0x15E, 0x08, 0x74, 0x78, 0x10, 0xAC, 0x6E, 0xB0, 0xB2, 0x44..0x4E, in the asm's order */
    wr32(r + 0x158, flaw == 4 ? 0x02000000u : 0x02000200u);
    wr32(r + 0x15C, flaw == 5 ? 0x100u : 0x200u);
    idx = flaw == 6 ? 0 : r[2];
    tab = rd32(im + TAB1);
    ent = rd32(im + (tab & 0x1FFFFFu) + idx * 4);
    a2 = im[(ent & 0x1FFFFFu) + (flaw == 7 ? 7 : flaw == 8 ? 9 : 8)];
    wr16(r + 0x15E, flaw == 13 ? 0x4211u : 0x4210u);
    r[8] = flaw == 14 ? 2 : 1;
    r[0x74] = flaw == 15 ? 0 : 1;
    if (flaw != 16)
        wr32(r + 0x78, PS1_KSEG0_BASE | D102C8);
    if (flaw != 24)
        wr32(r + 0x10, (PS1_KSEG0_BASE | D102C8) + (flaw == 17 ? 4 : 0));
    if (flaw != 9 && flaw != 25)
        r[0xAC] = 0;
    if (flaw != 10)
        wr16(r + 0x6E, a2);
    wr16(r + 0xB0, flaw == 11 ? 0 : a2);
    if (flaw != 12)
        wr16(r + 0xB2, a2);
    if (flaw != 22)
        log_call(l, im, FTG_22A8, REC, 0, flaw == 23 ? 1 : 0);
    if (flaw == 25)
        r[0xAC] = 0;
    if (flaw != 19)
        wr16(r + 0x46, 0);
    if (flaw != 20)
        wr16(r + 0x44, 0);
    if (flaw != 21)
        wr16(r + 0x48, 0);
    if (flaw != 27)
        wr16(r + 0x4E, flaw == 18 ? 0x31 : 0x30);
    log_call(l, im, FTG_ST0E_21D4, REC, 0, 0);
    if (flaw == 27)
        wr16(r + 0x4E, 0x30); /* PS1-layout */
}

static int run_case(const char *what, u32 seed, unsigned type_sel, int check_lit, unsigned seen[NFLAW + 1]) {
    int ok = 1;
    unsigned f;
    u32 k, i, a2;
    u8 *r;

    memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
    /* the fixtures first, the record over them: an overlapping placement sees the record's bytes */
    wr32(ps1ram + TAB1, PS1_KSEG0_BASE | PT);
    for (i = 0; i < 0x100; i++)
        wr32(ps1ram + PT + i * 4, PS1_KSEG0_BASE | (RR + (i & 15u) * 0x10u));
    for (i = 0; i < 16; i++)
        for (k = 0; k < 0x10; k++)
            ps1ram[RR + i * 0x10 + k] = (u8)((i * 37u + k * 11u + seed) >> 1);
    for (k = 0; k < SZ_R; k++)
        ps1ram[REC + k] = (u8)((k * 29u + seed) >> 2);
    ps1ram[REC + 2] = (u8)type_sel;
    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);

    memcpy(img, keep_ram, PS1_RAM_SIZE);
    mlog.n = 0;
    model(img, &mlog, 0);

    clog.n = 0;
    ft_gen_hook = gen;
    st0e__func_80102104((StgRec *)(ps1ram + REC), 0, 0);
    ft_gen_hook = NULL;

    if (clog.n != mlog.n || memcmp(clog.c, mlog.c, sizeof(Call) * (size_t)(mlog.n < MAXCALL ? mlog.n : MAXCALL)) != 0) {
        fprintf(stderr, "st0e func_80102104 (%s): the call log differs (%d calls, model %d)\n", what, clog.n, mlog.n);
        ok = 0;
    }
    if (memcmp(ps1ram, img, PS1_RAM_SIZE) != 0) {
        for (k = 0; k < PS1_RAM_SIZE; k++)
            if (ps1ram[k] != img[k]) {
                fprintf(stderr, "st0e func_80102104 (%s): first difference at ram 0x%X: got 0x%02X, want 0x%02X\n", what, k, ps1ram[k], img[k]);
                break;
            }
        ok = 0;
    }
    if (memcmp(keep_scr, g_scratch, PS1_SCRATCH_SIZE) != 0) {
        fprintf(stderr, "st0e func_80102104 (%s): a scratchpad store\n", what);
        ok = 0;
    }
    (void)check_lit;
    /* by construction: the descriptor byte comes from the table by hand, the stores from the list above */
    r = ps1ram + REC;
    a2 = keep_ram[RR + (type_sel & 15u) * 0x10u + 8];
    /* PS1-layout: record offsets 0x00, 0x08, 0x10, 0x44..0x4E, 0x54, 0x58, 0x6E, 0x74, 0x78, 0xAC..0xB2, 0x158, 0x15C */
    if (r[0] != (u8)(keep_ram[REC] | 2) || rd16(r + 0x54) != 0 || rd16(r + 0x58) != 0 || rd32(r + 0x158) != 0x02000200u || rd32(r + 0x15C) != 0x42100200u /* PS1-layout: the word 0x200, then +0x15E */ ||
        r[8] != 1 || r[0x74] != 1 || rd32(r + 0x78) != (D102C8 | PS1_KSEG0_BASE) || rd32(r + 0x10) != (D102C8 | PS1_KSEG0_BASE) || r[0xAC] != 0 || rd16(r + 0x6E) != a2 || rd16(r + 0xB0) != a2 ||
        rd16(r + 0xB2) != a2 || rd16(r + 0x46) != 0 || rd16(r + 0x44) != 0 || rd16(r + 0x48) != 0 || rd16(r + 0x4E) != 0x30) { /* PS1-layout */
        fprintf(stderr, "st0e func_80102104 (%s): by construction: a2 %02X, +0x15C %08X, +0x78 %08X\n", what, a2, rd32(r + 0x15C), rd32(r + 0x78) /* PS1-layout */);
        ok = 0;
    }

    if (seen)
        for (f = 1; f <= NFLAW; f++) {
            Log al;

            al.n = 0;
            memcpy(alt, keep_ram, PS1_RAM_SIZE);
            model(alt, &al, f);
            if (memcmp(alt, img, PS1_RAM_SIZE) != 0 || al.n != mlog.n || memcmp(al.c, mlog.c, sizeof(Call) * (size_t)(mlog.n < MAXCALL ? mlog.n : MAXCALL)) != 0)
                seen[f]++;
        }
    return ok;
}

static u32 rnd_next(u32 *s) {
    *s = *s * 1664525u + 1013904223u;
    return *s >> 8;
}

void functest_st0e_func_80102104(void) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    u8 old_scr[PS1_SCRATCH_SIZE];
    unsigned i, f, seen[NFLAW + 1] = {0};
    u32 k, s = 0x51A7C3E9u;

    FT_CHECK(old_ram != NULL);
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(old_scr, g_scratch, PS1_SCRATCH_SIZE);
    for (k = 0; k < PS1_RAM_SIZE; k++)
        pat_ram[k] = (u8)((k * 131u + 7u) >> 3);
    /* literal rows: the type selector (record index = selector & 15), a seed */
    for (i = 0; i < 256; i++) {
        char name[32];

        snprintf(name, sizeof name, "row %u", i);
        FT_CHECK(run_case(name, 0x40u + i * 7u, i, 1, NULL));
    }
    for (i = 0; i < 3000; i++) {
        char name[32];
        u32 sel = rnd_next(&s) & 0xFFu;

        snprintf(name, sizeof name, "random %u", i);
        FT_CHECK(run_case(name, rnd_next(&s), sel, 0, seen));
    }
    for (f = 1; f <= NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "st0e func_80102104: the model-only control %u differs from the asm on %u cases\n", f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, old_scr, PS1_SCRATCH_SIZE);
    free(old_ram);
}
