/* DATA-OK: test fixtures, not game data. The hex literals are record offsets and values derived by hand from the asm. */
/* Equivalence test of the FAKEMATCH `Stg_chase_player_timed` of the st13 overlay (src/ovl/st13/objects_and_actors.c; the C symbol of the PC build is st13__Stg_chase_player_timed): an actor record's turn and move step.
 * The split symbol func_8010D9F8 (its 60 B tail) is a PS1_ENTRY_ALIAS into this C ([M42]); the C holds the tail as the path every record takes except the fast one (state 2).
 * The asm model is d9_model() in st13_d928_model.h (its text describes it). Its two callees, Bearing_step_yaw and Actor_move_by_heading, are recording wraps.h hooks.
 *
 * Expectations. (1) `d9_model()` on an image of ps1ram; the C's call log and the whole of ps1ram (and the scratchpad) must equal the model's.
 * (2) By construction (independent of the model): literal rows of the clear path, the counter and the tail.
 * Model-only controls (each must differ from the asm model on at least three cases): see d9_model() flaws 1..20. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "wraps.h"
#include "ovl/stgrec.h"
#include "st13_d928_model.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void st13__Stg_chase_player_timed(StgRec *rec);

static D9Log mlog, clog;
static u8 pat_ram[PS1_RAM_SIZE], keep_ram[PS1_RAM_SIZE], img[PS1_RAM_SIZE], alt[PS1_RAM_SIZE];
static u8 keep_scr[PS1_SCRATCH_SIZE];

typedef struct {
    u8 f03, fca, fcb; /* +9 and +0xA are bytes 1 and 2 of the word at +8 */
    u32 w8;
    u16 f44, f56, f382;
} In;

static int logs_equal(const D9Log *a, const D9Log *b) {
    return a->n == b->n && memcmp(a->c, b->c, sizeof(D9Call) * (size_t)(b->n < D9_MAXCALL ? b->n : D9_MAXCALL)) == 0;
}

static int run_case(const char *what, u32 seed, const In *in, unsigned seen[D9_NFLAW + 2]) {
    int ok = 1;
    unsigned f;
    u32 k;

    memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
    for (k = 0; k < D9_SZ_R; k++)
        ps1ram[D9_REC + k] = (u8)((k * 29u + seed) >> 2);
    ps1ram[D9_REC + 3] = in->f03;               /* PS1-layout */
    ps1ram[D9_REC + 0xCA] = in->fca;            /* PS1-layout */
    ps1ram[D9_REC + 0xCB] = in->fcb;            /* PS1-layout */
    memcpy(ps1ram + D9_REC + 8, &in->w8, 4);    /* PS1-layout */
    d9_wr16(ps1ram + D9_REC + 0x44, in->f44);   /* PS1-layout */
    d9_wr16(ps1ram + D9_REC + 0x56, in->f56);   /* PS1-layout */
    d9_wr16(ps1ram + D9_REC + 0x382, in->f382); /* PS1-layout */
    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);

    memcpy(img, keep_ram, PS1_RAM_SIZE);
    mlog.n = 0;
    d9_model(img, &mlog, 0);
    FT_CHECK(memcmp(ps1ram, keep_ram, PS1_RAM_SIZE) == 0);

    clog.n = 0;
    d9_hooks_on(&clog);
    st13__Stg_chase_player_timed((StgRec *)(ps1ram + D9_REC));
    d9_hooks_off();

    if (!logs_equal(&clog, &mlog)) {
        fprintf(stderr, "st13 Stg_chase_player_timed (%s): the call log differs (%d calls, model %d)\n", what, clog.n, mlog.n);
        ok = 0;
    }
    if (memcmp(ps1ram, img, PS1_RAM_SIZE) != 0) {
        for (k = 0; k < PS1_RAM_SIZE; k++)
            if (ps1ram[k] != img[k]) {
                fprintf(stderr, "st13 Stg_chase_player_timed (%s): first difference at ram 0x%X: got 0x%02X, want 0x%02X\n", what, k, ps1ram[k], img[k]);
                break;
            }
        ok = 0;
    }
    if (memcmp(keep_scr, g_scratch, PS1_SCRATCH_SIZE) != 0) {
        fprintf(stderr, "st13 Stg_chase_player_timed (%s): a scratchpad store\n", what);
        ok = 0;
    }

    if (seen)
        for (f = 1; f <= D9_NFLAW; f++) {
            D9Log al;

            al.n = 0;
            memcpy(alt, keep_ram, PS1_RAM_SIZE);
            d9_model(alt, &al, f);
            if (memcmp(alt, img, PS1_RAM_SIZE) != 0 || !logs_equal(&al, &mlog))
                seen[f]++;
        }
    return ok;
}

/* written by hand from the description above; the turn result for (base, lim) is d9_turn_ret(), the one place the rows lean on the model */
typedef struct {
    In in;
    int calls;
    u8 o9, oA, oCA, oCB;
} Lit;

static const Lit lits[] = {
    /* A: state 2, word +8 = 0x00060000, +0xCB = 0xB4 (the limit): clear path: +0xCB = 0, +9 = 1, +0xA = 0, +0xCA 0xFF -> 0x7F; no calls */
    {{2, 0xFF, 0xB4, 0x00060000u, 0x10, 0x20, 0x30}, 0, 1, 0, 0x7F, 0},
    /* B: the same with +0xCB = 0xB3: below the limit, so the two calls and +0xCB = 0xB4; +9 and +0xA stay */
    {{2, 0xFF, 0xB3, 0x00060000u, 0x10, 0x20, 0x30}, 2, 0, 6, 0xFF, 0xB4},
    /* C: word +8 = 0x00060042: the low byte is outside the mask, still the fast path: counter 0 -> 1 */
    {{2, 0x81, 0x00, 0x00060042u, 0x10, 0x20, 0x30}, 2, 0, 6, 0x81, 1},
    /* D: word +8 = 0x00070000: not the fast word, the tail only: no counter step */
    {{2, 0x81, 0x05, 0x00070000u, 0x10, 0x20, 0x30}, 2, 0, 7, 0x81, 5},
    /* E: state 1 with the fast word: the tail only; +0xCB >= 0xB4 stays untouched */
    {{1, 0x81, 0xC0, 0x00060000u, 0x10, 0x20, 0x30}, 2, 0, 6, 0x81, 0xC0},
    /* F: a high bit in the word (0x01060000 & 0xFFFF00 = 0x060000): still the fast path */
    {{2, 0x81, 0x10, 0x01060000u, 0x10, 0x20, 0x30}, 2, 0, 6, 0x81, 0x11},
    /* G: +0xCB = 0xFF is unsigned, so it is above the limit: clear path (a signed compare would take the calls) */
    {{2, 0x81, 0xFF, 0x00060000u, 0x10, 0x20, 0x30}, 0, 1, 0, 0x01, 0},
};

static u32 rnd_next(u32 *s) {
    *s = *s * 1664525u + 1013904223u;
    return *s >> 8;
}

void functest_st13_Stg_chase_player_timed(void) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    u8 old_scr[PS1_SCRATCH_SIZE];
    unsigned i, f, seen[D9_NFLAW + 2] = {0};
    u32 s = 0x51A9C3E7u;

    FT_CHECK(old_ram != NULL);
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(old_scr, g_scratch, PS1_SCRATCH_SIZE);
    for (s32 k = 0; k < PS1_RAM_SIZE; k++)
        pat_ram[k] = (u8)(((u32)k * 131u + 7u) >> 3);
    for (i = 0; i < sizeof lits / sizeof lits[0]; i++) {
        char name[32];
        const u8 *r = ps1ram + D9_REC;
        const Lit *L = &lits[i];
        u8 g9, gA, gCA, gCB;

        snprintf(name, sizeof name, "row %u", i);
        FT_CHECK(run_case(name, 0x40u + i, &L->in, NULL));
        g9 = r[9];     /* PS1-layout */
        gA = r[0xA];   /* PS1-layout */
        gCA = r[0xCA]; /* PS1-layout */
        gCB = r[0xCB]; /* PS1-layout */
        if (clog.n != L->calls || g9 != L->o9 || gA != L->oA || gCA != L->oCA || gCB != L->oCB) {
            fprintf(stderr, "st13 Stg_chase_player_timed (%s): by construction: calls %d/%d, +9 %02X/%02X, +A %02X/%02X, +CA %02X/%02X, +CB %02X/%02X (got/want)\n", name, clog.n, L->calls,
                    g9, L->o9, gA, L->oA, gCA, L->oCA, gCB, L->oCB);
            FT_CHECK(0);
        }
    }
    for (i = 0; i < 4000; i++) {
        char name[32];
        In in;

#define NEXT() rnd_next(&s)
        in.f03 = NEXT() % 3u != 0 ? 2 : (u8)(NEXT() % 4u);
        if (NEXT() % 4u != 0) {
            in.w8 = 0x60000u;
            if (NEXT() % 3u == 0)
                in.w8 |= NEXT() & 0xFFu;
            if (NEXT() % 3u == 0)
                in.w8 |= (NEXT() & 0xFFu) << 24;
        } else {
            in.w8 = NEXT() % 2u == 0 ? 0x70000u + (NEXT() % 3u) * 0x100u : NEXT();
        }
        in.fca = (u8)NEXT();
        in.fcb = NEXT() % 3u == 0 ? (u8)(0xB0u + NEXT() % 8u) : (u8)(NEXT() % 3u == 0 ? NEXT() : NEXT() % 0xB4u);
        in.f44 = (u16)NEXT();
        in.f56 = (u16)NEXT();
        in.f382 = (u16)NEXT();
        snprintf(name, sizeof name, "random %u", i);
        FT_CHECK(run_case(name, (u32)NEXT(), &in, seen));
#undef NEXT
    }
    for (f = 1; f <= D9_NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "st13 Stg_chase_player_timed: the model-only control %u differs from the asm on %u cases\n", f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, old_scr, PS1_SCRATCH_SIZE);
    free(old_ram);
}
