/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the fixture, record offsets and values derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `St13_dispatch_player_area_trigger` of the st13 overlay (src/ovl/st13/objects_and_actors.c; the C symbol of the PC build is st13__St13_dispatch_player_area_trigger):
 * the dispatch of an area record to its mode's handler. The asm (St13_dispatch_player_area_trigger.s of the matching build's split), step by step, with R the record in a0:
 *   - a2 = lbu R+9 [the mode byte f09]; v0 = lb D_800C1B61 [the stage index, signed]; v1 = lb R+0xC [the entry index f0C, signed];
 *   - a2 = a2 << 2; v0 = v0 << 2; a1 = (v1 << 2) + v1, then a1 = a1 << 1 [= f0C * 10];
 *   - v0 = the word at 0x80110000 + v0 + 0x77FC [St13_player_area_trigger_lists[stage index]: the stage's table of entries]; v3 = the word at 0x80110000 + a2 + 0x7828 [St13_player_area_trigger_actions[f09]: the handler];
 *   - jalr v3 with a0 = R (unchanged), a1 = v0 + a1 [the delay slot: the table word plus f0C * 10, a 32-bit wrap], a2 = f09 * 4; the sp frame, ra and the return are the only other
 *     state. Nothing is written to memory but the saved ra on the stack; no global, no scratchpad is touched.
 * So the one observable behaviour is the call: which handler (the entry f09 of the word table), and its three arguments (R, the entry address, the byte offset f09 * 4).
 *
 * Extents (m7-ubfree1fix, review P2). The C indexes two objects: the 11-word stage table St13_player_area_trigger_lists and the 4-word handler table St13_player_area_trigger_actions. Every call of the C under test
 * keeps both indexes inside them: the stage index 0..10 and the mode f09 0..3 (the game's own data: all four handler slots are set, and every live row of the three entry
 * tables, which St13_find_player_area_trigger copies into f09, holds a mode 0..3). An index outside them is run on the assembly model only (raw PS1 addresses, the C is not called).
 * The entry index f0C is not an object index: f0C * 10 is added to the stage word, a number, so any signed byte runs in the C.
 *
 * Doubles. Eight recording handlers d0..d7 (a private R4 table: the PS1 address of double n is 0x80011000 + 0x100 * n); each logs (n, R as the offset from ps1ram, a1, a2) and writes
 * nothing. The handler table St13_player_area_trigger_actions gets, for the entry k (0..3), the address of the double (3k + 1) mod 8 (1, 4, 7, 2), so that a neighbouring entry (k + 1) or a scaled index
 * is a different double. The stage table St13_player_area_trigger_lists gets, for the entry k, the word 0x80120123 + 0x1000 k. The call count must be exactly one.
 *
 * Expectations. (1) `lits`: literal rows written by hand from the description above (stage index, f09, f0C -> double, a1, a2), as numbers. (2) `model()`: the asm above on a
 * register copy over the same image (the memory read through the PS1 addresses the asm forms); the C's call log must equal the model's, and the whole of ps1ram and the scratchpad
 * must be as they were (a collateral store shows). Model-only controls (each must differ from the asm model on at least three cases): the entry f09 + 1, the unscaled offset (f09),
 * the byte offset f09 * 8, f0C read unsigned, the stage index read unsigned, f0C * 12, f0C * 10 missing, the stage word missing, f0C * 10 added to the handler address. Hand mutations
 * of the C under test that this test fails are listed in the report of m7-sweep68-r2. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "r4.h"
#include "ovl/stgrec.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void st13__St13_dispatch_player_area_trigger(StgRec *area);

#define O_REC 0x001F0000u /* the record */
#define REC_LEN 0x40u
#define O_STG 0x000C1B61u /* D_800C1B61, the stage index (a signed byte) */
#define O_STAB 0x001177FCu /* St13_player_area_trigger_lists, the stage table */
#define O_HTAB 0x00117828u /* St13_player_area_trigger_actions, the handler table */
#define NH 8
#define NSTAGE 11 /* the words of St13_player_area_trigger_lists */
#define NMODE 4   /* the words of St13_player_area_trigger_actions */
#define DBL(n) (PS1_KSEG0_BASE + 0x11000u + 0x100u * (n))

typedef struct {
    int n;
    u32 rec, a1;
    s32 a2;
} Ev;
static Ev ev[4];
static int nev;

static void log_ev(int n, StgRec *rec, u32 a1, s32 a2) {
    if (nev < 4) {
        ev[nev].n = n;
        ev[nev].rec = (u32)((u8 *)rec - ps1ram);
        ev[nev].a1 = a1;
        ev[nev].a2 = a2;
    }
    nev++;
}
static void d0(StgRec *r, u32 a, s32 b) { log_ev(0, r, a, b); }
static void d1(StgRec *r, u32 a, s32 b) { log_ev(1, r, a, b); }
static void d2(StgRec *r, u32 a, s32 b) { log_ev(2, r, a, b); }
static void d3(StgRec *r, u32 a, s32 b) { log_ev(3, r, a, b); }
static void d4(StgRec *r, u32 a, s32 b) { log_ev(4, r, a, b); }
static void d5(StgRec *r, u32 a, s32 b) { log_ev(5, r, a, b); }
static void d6(StgRec *r, u32 a, s32 b) { log_ev(6, r, a, b); }
static void d7(StgRec *r, u32 a, s32 b) { log_ev(7, r, a, b); }

static const Ps1FnEntry r4_e[NH] = {
    {DBL(0), (void (*)(void))d0}, {DBL(1), (void (*)(void))d1}, {DBL(2), (void (*)(void))d2}, {DBL(3), (void (*)(void))d3},
    {DBL(4), (void (*)(void))d4}, {DBL(5), (void (*)(void))d5}, {DBL(6), (void (*)(void))d6}, {DBL(7), (void (*)(void))d7},
};
static const char *const r4_n[NH] = {"d0", "d1", "d2", "d3", "d4", "d5", "d6", "d7"};
static const Ps1FnTable r4_t = {r4_e, r4_n, NH, NULL, 0};

static u32 rd32(u32 off) { u32 v; memcpy(&v, ps1ram + off, 4); return v; }
static void wr32(u32 off, u32 v) { memcpy(ps1ram + off, &v, 4); }

static unsigned dbl_of(unsigned k) { return (3u * k + 1u) % NH; }
static u32 stage_word(unsigned k) { return PS1_KSEG0_BASE + 0x00120123u + 0x1000u * k; }

typedef struct {
    u32 base;       /* the record */
    s8 stage;       /* D_800C1B61 */
    u8 f09;
    s8 f0C;
    u8 state;       /* the state byte +0xA: the asm never reads it; the C tests it (two identical arms), so both values are run */
    u32 sw[11];     /* the stage table's words */
} Case;

static u8 keep_ram[PS1_RAM_SIZE], pat_ram[PS1_RAM_SIZE];
static u8 keep_scr[PS1_SCRATCH_SIZE];

/* the case's initial state: the pattern image, the record (sentinels around the three fields), the two tables */
static void setup(const Case *c) {
    u32 k;

    memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
    for (k = 0; k < PS1_SCRATCH_SIZE; k++)
        g_scratch[k] = (u8)(k * 29u + 3u);
    for (k = 0; k < REC_LEN; k++)
        ps1ram[c->base + k] = (u8)(0xA5u ^ (k * 7u));
    ps1ram[c->base + 9] = c->f09;
    ps1ram[c->base + 0xC] = (u8)c->f0C;
    ps1ram[c->base + 0xA] = c->state;
    ps1ram[O_STG] = (u8)c->stage;
    for (k = 0; k < NSTAGE; k++)
        wr32(O_STAB + 4u * k, c->sw[k]);
    for (k = 0; k < NMODE; k++)
        wr32(O_HTAB + 4u * k, DBL(dbl_of(k)));
    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);
    nev = 0;
}

/* the asm on a register copy over the image (the loads at the PS1 addresses the asm forms); flaw 0 is the asm, 1.. the model-only controls */
static void model(const Case *c, unsigned flaw, int *n, u32 *a1, s32 *a2) {
    u32 r_a2 = ps1ram[c->base + 9];                                        /* lbu a2, 9(a0) */
    s32 r_v0 = (s8)ps1ram[O_STG];                                          /* lb v0, D_800C1B61 */
    s32 r_v1 = (s8)ps1ram[c->base + 0xC];                                  /* lb v1, 0xC(a0) */
    u32 r_a1, w, h;

    if (flaw == 4)
        r_v1 = ps1ram[c->base + 0xC];
    if (flaw == 5)
        r_v0 = ps1ram[O_STG];
    r_a2 <<= 2;                                                            /* sll a2, a2, 2 */
    r_v0 = (s32)((u32)r_v0 << 2);                                          /* sll v0, v0, 2 */
    r_a1 = (u32)r_v1 << 2;                                                 /* sll a1, v1, 2 */
    r_a1 += (u32)r_v1;                                                     /* addu a1, a1, v1 */
    r_a1 <<= 1;                                                            /* sll a1, a1, 1 */
    if (flaw == 6)
        r_a1 = (u32)r_v1 * 12u;
    if (flaw == 7)
        r_a1 = 0;
    w = rd32((0x00110000u + (u32)r_v0 + 0x77FCu) & 0x1FFFFFu);             /* lw v0, 0x77FC(at) */
    h = rd32((0x00110000u + (flaw == 1 ? r_a2 + 4u : flaw == 3 ? r_a2 * 2u : r_a2) + 0x7828u) & 0x1FFFFFu); /* lw v1, 0x7828(at) */
    if (flaw == 8)
        w = 0;
    *a1 = w + r_a1;                                                        /* addu a1, v0, a1 (the delay slot of the jalr) */
    if (flaw == 9)
        h += r_a1;
    *a2 = flaw == 2 ? (s32)(r_a2 >> 2) : (s32)r_a2;
    {
        u32 k;

        *n = -1;
        for (k = 0; k < NH; k++)
            if (h == DBL(k))
                *n = (int)k;
    }
}

static void report(const char *what, const Case *c, int n, u32 a1, s32 a2) {
    fprintf(stderr, "st13 St13_dispatch_player_area_trigger(%s) rec 0x%X stage %d f09 %u f0C %d: ", what, (unsigned)c->base, c->stage, c->f09, c->f0C);
    if (nev != 1)
        fprintf(stderr, "%d calls, want 1\n", nev);
    else
        fprintf(stderr, "got double %d rec 0x%X a1 0x%08X a2 %d, want double %d a1 0x%08X a2 %d\n", ev[0].n, (unsigned)ev[0].rec, (unsigned)ev[0].a1, (int)ev[0].a2, n,
                (unsigned)a1, (int)a2);
}

/* one case: the real C against the model; returns 1 when the call and the images are right */
static int run_case(const Case *c, const char *what) {
    int n, ok;
    u32 a1;
    s32 a2;

    setup(c);
    model(c, 0, &n, &a1, &a2);
    st13__St13_dispatch_player_area_trigger((StgRec *)(ps1ram + c->base));
    ok = nev == 1 && ev[0].n == n && ev[0].rec == c->base && ev[0].a1 == a1 && ev[0].a2 == a2 && memcmp(ps1ram, keep_ram, PS1_RAM_SIZE) == 0 &&
         memcmp(g_scratch, keep_scr, PS1_SCRATCH_SIZE) == 0;
    if (!ok)
        report(what, c, n, a1, a2);
    FT_CHECK(ok);
    return ok;
}

typedef struct {
    const char *name;
    s8 stage;
    u8 f09;
    s8 f0C;
    int n;
    u32 a1;
    s32 a2;
} Lit;

/* written by hand from the description in the header (the double of the entry k is (3k + 1) mod 8, the stage word of k is 0x80120123 + 0x1000 k), not from the model */
static const Lit lits[] = {
    {"stage 0, mode 0, entry 0", 0, 0, 0, 1, PS1_KSEG0_BASE + 0x00120123u, 0},
    {"stage 3, mode 3, entry 7", 3, 3, 7, 2, PS1_KSEG0_BASE + 0x00123123u + 70u, 12},
    {"stage 2, mode 1, entry 1", 2, 1, 1, 4, PS1_KSEG0_BASE + 0x00122123u + 10u, 4},
    {"stage 10, mode 2, entry -3", 10, 2, -3, 7, PS1_KSEG0_BASE + 0x0012A123u - 30u, 8},
    {"stage 1, mode 3, entry 127", 1, 3, 127, 2, PS1_KSEG0_BASE + 0x00121123u + 1270u, 12},
    {"stage 4, mode 2, entry -128", 4, 2, -128, 7, PS1_KSEG0_BASE + 0x00124123u - 1280u, 8},
    {"stage 6, mode 1, entry 2", 6, 1, 2, 4, PS1_KSEG0_BASE + 0x00126123u + 20u, 4},
    {"stage 5, mode 0, entry 0", 5, 0, 0, 1, PS1_KSEG0_BASE + 0x00125123u, 0},
    {"stage 7, mode 0, entry -1", 7, 0, -1, 1, PS1_KSEG0_BASE + 0x00127123u - 10u, 0},
    {"stage 8, mode 3, entry 0", 8, 3, 0, 2, PS1_KSEG0_BASE + 0x00128123u, 12},
    {"stage 9, mode 1, entry -1", 9, 1, -1, 4, PS1_KSEG0_BASE + 0x00129123u - 10u, 4},
};

/* wide = 0: a case for the C under test (stage index 0..10, mode 0..3, inside both tables); wide = 1: a case for the assembly model only (any byte) */
static void gen_case(Case *c, unsigned seed, int wide) {
    unsigned s = seed * 2654435761u + 12345u, k;

#define NEXT() (s = s * 1664525u + 1013904223u, s >> 8)
    c->base = (NEXT() & 1u) ? O_REC : O_REC + 4u;
    c->stage = wide ? (s8)NEXT() : (s8)(NEXT() % NSTAGE);
    c->f09 = wide ? (u8)NEXT() : (u8)(NEXT() % NMODE);
    c->f0C = (NEXT() % 3u) ? (s8)(NEXT() % 24u) : (s8)NEXT();
    c->state = (NEXT() & 1u) ? 0 : (u8)(NEXT() | 1u);
    for (k = 0; k < NSTAGE; k++) {
        if (NEXT() & 3u) {
            c->sw[k] = stage_word(k);
        } else {
            u32 hi = NEXT();
            u32 lo = NEXT();

            c->sw[k] = (lo & 7u) ? hi * 0x10001u + lo : 0u; /* sometimes an empty stage word: passed on, never followed */
        }
    }
#undef NEXT
}

#define NCASE 4000
#define NFLAW 9

void functest_st13_St13_dispatch_player_area_trigger(void) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    u8 old_scr[PS1_SCRATCH_SIZE];
    unsigned i, f, k, seen[NFLAW + 1] = {0}, states[2] = {0}, zero_word = 0, stages[NSTAGE] = {0}, modes[NMODE] = {0};
    Case c;

    FT_CHECK(old_ram != NULL);
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(old_scr, g_scratch, PS1_SCRATCH_SIZE);
    for (k = 0; k < PS1_RAM_SIZE; k++)
        pat_ram[k] = (u8)((k * 131u + 7u) >> 3);
    pc_r4_install(&r4_t);

    /* (1) the literal rows, with the stage table the header describes */
    for (i = 0; i < sizeof lits / sizeof lits[0]; i++) {
        const Lit *l = &lits[i];
        int ok;

        memset(&c, 0, sizeof c);
        c.base = O_REC;
        c.stage = l->stage;
        c.f09 = l->f09;
        c.f0C = l->f0C;
        FT_CHECK(l->stage >= 0 && l->stage < NSTAGE && l->f09 < NMODE); /* inside both tables */
        for (k = 0; k < NSTAGE; k++)
            c.sw[k] = stage_word(k);
        setup(&c);
        st13__St13_dispatch_player_area_trigger((StgRec *)(ps1ram + c.base));
        ok = nev == 1 && ev[0].n == l->n && ev[0].rec == O_REC && ev[0].a1 == l->a1 && ev[0].a2 == l->a2 && memcmp(ps1ram, keep_ram, PS1_RAM_SIZE) == 0 &&
             memcmp(g_scratch, keep_scr, PS1_SCRATCH_SIZE) == 0;
        if (!ok)
            fprintf(stderr, "st13 St13_dispatch_player_area_trigger: literal row \"%s\" fails\n", l->name);
        FT_CHECK(ok);
        {
            int n;
            u32 a1;
            s32 a2;

            model(&c, 0, &n, &a1, &a2);       /* the model agrees with the by-hand row */
            FT_CHECK(n == l->n && a1 == l->a1 && a2 == l->a2);
        }
    }

    /* (2) the cases against the asm model (inside both tables), then the model-only controls against the asm model on any byte (the C is not called there) */
    for (i = 0; i < NCASE; i++) {
        gen_case(&c, i, 0);
        FT_CHECK(c.stage >= 0 && c.stage < NSTAGE && c.f09 < NMODE);
        states[c.state != 0]++;
        stages[c.stage]++;
        modes[c.f09]++;
        zero_word += c.sw[c.stage] == 0u;
        run_case(&c, "case");
    }
    for (k = 0; k < NSTAGE; k++)
        FT_CHECK(stages[k] >= 100); /* every stage word ran */
    for (k = 0; k < NMODE; k++)
        FT_CHECK(modes[k] >= 100); /* every handler slot ran */
    for (i = 0; i < NCASE; i++) {
        gen_case(&c, i, i & 1u); /* half in extent, half any byte (raw addresses, model only) */
        setup(&c);
        for (f = 1; f <= NFLAW; f++) {
            int n0, n1;
            u32 a10, a11;
            s32 a20, a21;

            model(&c, 0, &n0, &a10, &a20);
            model(&c, f, &n1, &a11, &a21);
            if (n0 != n1 || a10 != a11 || a20 != a21)
                seen[f]++;
        }
    }
    FT_CHECK(states[0] >= 100 && states[1] >= 100); /* both arms of the state-byte test ran */
    FT_CHECK(zero_word >= 10); /* a zero stage word ran (the entry address is passed as 0 + f0C * 10) */
    for (f = 1; f <= NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "st13 St13_dispatch_player_area_trigger: the model-only control %u differs from the asm on %u cases\n", f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }

    /* (3) the image check rejects a stray store, a missing call and a second call */
    gen_case(&c, 1, 0);
    setup(&c);
    st13__St13_dispatch_player_area_trigger((StgRec *)(ps1ram + c.base));
    FT_CHECK(nev == 1 && memcmp(ps1ram, keep_ram, PS1_RAM_SIZE) == 0);
    ps1ram[PS1_RAM_SIZE - 1] ^= 1;
    FT_CHECK(memcmp(ps1ram, keep_ram, PS1_RAM_SIZE) != 0);
    ps1ram[PS1_RAM_SIZE - 1] ^= 1;
    g_scratch[0x10] ^= 1;
    FT_CHECK(memcmp(g_scratch, keep_scr, PS1_SCRATCH_SIZE) != 0);
    g_scratch[0x10] ^= 1;

    pc_r4_install(NULL);
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, old_scr, PS1_SCRATCH_SIZE);
    free(old_ram);
}
