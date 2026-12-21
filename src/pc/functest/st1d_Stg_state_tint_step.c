/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the fixture, record offsets and values derived by hand from the asm. */
/* Equivalence test of the MATCHING `Stg_state_tint_step` (was `func_8010E384`) of the st1d overlay (src/ovl/st1d/gunner_and_patrol.c; the C symbol of the PC build is st1d__Stg_state_tint_step): the colour fade step of
 * a stage 29 actor. The asm (func_8010E384.s of the matching build's split, 272 bytes), step by step, R the record (a0):
 *   - the handler is the word at Subcity_alt_approach_states + 4 * lbu R[0xA], called with a0 = R (four test handlers of this test stand in the table: each counts its call, writes its number into R[0x3F0] and the bytes its
 *     scenario lists, nothing else);
 *   - when lbu R[3] != 2 nothing more happens;
 *   - v = lb R[0x387]; when v != 0: R[0x387] = v - 1, the halfword R[0x15E] = 0x8000, the bytes R[0x66], R[0x65], R[0x64] = 0;
 *   - when v == 0: the halfword R[0x15E] = (R[0x64] & 0x1F) | (R[0x65] & 0x1F) << 5 | (R[0x66] & 0x1F) << 10 (the byte +0x66 is loaded twice, before the store of the next value);
 *     R[0x66] = R[0x66] + 1; R[0x15E] |= 0x8000 (the halfword read back after the first store); when lb R[0x66] < 0x10 that is all;
 *     else R[0x15E] &= 0x7FFF, R[0x66] = 0x10, and when lb R[0x64] != 0x10: R[0x64] += 4 and R[0x65] += 4 (bytes, the second one read after the first store).
 * Nothing else is written but the stack.
 *
 * Expectations. (1) The literal rows `lits`: records with the expected fields written as numbers. (2) `model()`: the asm above on a register copy over the same image, then the C on
 * the same image: the two final 2 MiB images and scratchpads must be equal, and the handler must have been called once with R. (3) Model-only controls (each flaw must differ from the asm
 * model on at least three cases). The hand mutants of the C that this test fails are listed in the report of m7-sweep80-r1. */
#include "functest.h"

#include "common.h"
#include "ovl/stgrec.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "r4.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void st1d__Stg_state_tint_step(StgRec *rec);

#define O_REC 0x0016D000u /* the record (0x400 bytes) */
#define O_TBL 0x00114E94u /* Subcity_alt_approach_states: the handler table, four entries used */
#define A_HANDLER (PS1_KSEG0_BASE + 0x0010E000u) /* the address of the first test handler (entry k: + 0x40 * k) */
#define NCASE 2000

static u32 ae_rd8(u32 off) { return ps1ram[off]; }
static u32 ae_rd16(u32 off) { return (u32)ps1ram[off] | ((u32)ps1ram[off + 1] << 8); }
static u32 ae_rd32(u32 off) { u32 v; memcpy(&v, ps1ram + off, 4); return v; }
static void ae_wr8(u32 off, u32 v) { ps1ram[off] = (u8)v; }
static void ae_wr16(u32 off, u32 v) { ps1ram[off] = (u8)v; ps1ram[off + 1] = (u8)(v >> 8); }
static void ae_wr32(u32 off, u32 v) { memcpy(ps1ram + off, &v, 4); }

static u8 *snap, *img_c, *img_m;
static u8 snap_scr[PS1_SCRATCH_SIZE], scr_c[PS1_SCRATCH_SIZE], scr_m[PS1_SCRATCH_SIZE];
static u8 pat_ram[PS1_RAM_SIZE];

/* the test handlers (the table's data, not a replacement of a game function): count, note the argument and their number, write up to two record bytes of the scenario */
static unsigned h_calls;
static void *h_arg;
static unsigned h_n;
static u32 h_off[2], h_val[2];
static void ae_hand(unsigned k, StgRec *rec) {
    unsigned i;

    h_calls++;
    h_arg = rec;
    ((u8 *)rec)[0x3F0] = (u8)(k + 1); /* PS1-layout */
    for (i = 0; i < h_n; i++)
        ((u8 *)rec)[h_off[i]] = (u8)h_val[i];
}
static void ae_h0(StgRec *rec) { ae_hand(0, rec); }
static void ae_h1(StgRec *rec) { ae_hand(1, rec); }
static void ae_h2(StgRec *rec) { ae_hand(2, rec); }
static void ae_h3(StgRec *rec) { ae_hand(3, rec); }
static StgFn *const ae_hs[4] = {ae_h0, ae_h1, ae_h2, ae_h3};
static const Ps1FnEntry r4_e[] = {{A_HANDLER + 0x00, (void (*)(void))ae_h0}, {A_HANDLER + 0x40, (void (*)(void))ae_h1},
                                  {A_HANDLER + 0x80, (void (*)(void))ae_h2}, {A_HANDLER + 0xC0, (void (*)(void))ae_h3}};
static const char *const r4_n[] = {"ae_h0", "ae_h1", "ae_h2", "ae_h3"};
static const Ps1FnTable r4_t = {r4_e, r4_n, 4, NULL, 0};

/* the flaws of the model-only controls (flaw 0 is the asm) */
enum {
    F_NONE,
    F_IDX0B,    /* the handler index is byte +0xB */
    F_KIND3,    /* byte +3 compared with 3 */
    F_NODEC,    /* the counter is not decremented */
    F_FADE0,    /* the counting arm sets f15E to 0 */
    F_KEEPB,    /* the counting arm leaves +0x66 */
    F_KEEPG,    /* the counting arm leaves +0x65 */
    F_MASKB0F,  /* the blue byte masked with 0xF (the unmasked blue differs from the asm in nothing visible: its bits above 4 leave the halfword or are bit 15) */
    F_NOMASKR,  /* the red byte is not masked */
    F_GSHIFT4,  /* green << 4 */
    F_BSHIFT9,  /* blue << 9 */
    F_NOBIT15,  /* bit 15 not set */
    F_NOINC,    /* +0x66 not incremented */
    F_LIM0F,    /* the limit test is < 0xF */
    F_LIM11,    /* the limit test is < 0x11 */
    F_KEEPBIT,  /* bit 15 kept at the limit */
    F_SET0F,    /* +0x66 set to 0xF at the limit */
    F_STEP3,    /* the step is 3 */
    F_UNSGN90,  /* the first byte 0x90 also stops the step (an unsigned compare of a signed byte) */
    F_NOGREEN,  /* the green byte not stepped */
    F_NLAST
};
#define NFLAW (F_NLAST - 1)

/* the asm on a register copy over the image; the handler is the real test handler, called directly */
static void ae_model(unsigned flaw) {
    u32 r = O_REC;
    u32 w, lim, step, k;
    s32 v, c;

    k = (flaw == F_IDX0B) ? ae_rd8(r + 0xB) : ae_rd8(r + 0xA);
    w = ae_rd32(O_TBL + 4 * k);
    ae_hs[((w - A_HANDLER) >> 6) & 3]((StgRec *)(ps1ram + r));
    if (ae_rd8(r + 3) != (flaw == F_KIND3 ? 3u : 2u))
        return;
    v = (s8)ae_rd8(r + 0x387);
    if (v != 0) {
        if (flaw != F_NODEC)
            ae_wr8(r + 0x387, (u32)(v - 1));
        ae_wr16(r + 0x15E, flaw == F_FADE0 ? 0 : 0x8000);
        if (flaw != F_KEEPB)
            ae_wr8(r + 0x66, 0);
        if (flaw != F_KEEPG)
            ae_wr8(r + 0x65, 0);
        ae_wr8(r + 0x64, 0);
        return;
    }
    w = (ae_rd8(r + 0x64) & (flaw == F_NOMASKR ? 0xFFu : 0x1Fu)) | ((ae_rd8(r + 0x65) & 0x1Fu) << (flaw == F_GSHIFT4 ? 4 : 5)) |
        ((ae_rd8(r + 0x66) & (flaw == F_MASKB0F ? 0x0Fu : 0x1Fu)) << (flaw == F_BSHIFT9 ? 9 : 10));
    ae_wr16(r + 0x15E, w);
    if (flaw != F_NOINC)
        ae_wr8(r + 0x66, ae_rd8(r + 0x66) + 1);
    w = ae_rd16(r + 0x15E) | (flaw == F_NOBIT15 ? 0u : 0x8000u);
    ae_wr16(r + 0x15E, w);
    lim = (flaw == F_LIM0F) ? 0xF : (flaw == F_LIM11) ? 0x11 : 0x10;
    if ((s32)(s8)ae_rd8(r + 0x66) < (s32)lim)
        return;
    ae_wr16(r + 0x15E, flaw == F_KEEPBIT ? w : (w & 0x7FFF));
    ae_wr8(r + 0x66, flaw == F_SET0F ? 0xF : 0x10);
    c = (s8)ae_rd8(r + 0x64);
    if (c == 0x10 || (flaw == F_UNSGN90 && ae_rd8(r + 0x64) == 0x90))
        return;
    step = (flaw == F_STEP3) ? 3 : 4;
    ae_wr8(r + 0x64, (u32)c + step);
    if (flaw != F_NOGREEN)
        ae_wr8(r + 0x65, ae_rd8(r + 0x65) + step);
}

static unsigned ae_last_hand(void) { return ps1ram[O_REC + 0x3F0]; }

static int ae_same_run(const char *what, unsigned seen[NFLAW + 1]) {
    int ok = 1;
    unsigned f, cc, cm;
    void *ac;

    memcpy(snap, ps1ram, PS1_RAM_SIZE);
    memcpy(snap_scr, g_scratch, PS1_SCRATCH_SIZE);
    h_calls = 0;
    h_arg = NULL;
    st1d__Stg_state_tint_step((StgRec *)(ps1ram + O_REC));
    cc = h_calls;
    ac = h_arg;
    memcpy(img_c, ps1ram, PS1_RAM_SIZE);
    memcpy(scr_c, g_scratch, PS1_SCRATCH_SIZE);
    memcpy(ps1ram, snap, PS1_RAM_SIZE);
    memcpy(g_scratch, snap_scr, PS1_SCRATCH_SIZE);
    h_calls = 0;
    ae_model(F_NONE);
    cm = h_calls;
    memcpy(img_m, ps1ram, PS1_RAM_SIZE);
    memcpy(scr_m, g_scratch, PS1_SCRATCH_SIZE);
    if (cc != 1 || cm != 1 || ac != (void *)(ps1ram + O_REC)) {
        fprintf(stderr, "st1d func_8010E384 (%s): the handler was called %u times with %p (asm model %u times; record %p)\n", what, cc, ac, cm, (void *)(ps1ram + O_REC));
        ok = 0;
    }
    if (memcmp(img_c, img_m, PS1_RAM_SIZE) != 0 || memcmp(scr_c, scr_m, PS1_SCRATCH_SIZE) != 0) {
        u32 k;

        for (k = 0; k < PS1_RAM_SIZE; k++)
            if (img_c[k] != img_m[k])
                break;
        fprintf(stderr, "st1d func_8010E384 (%s): the C and the asm model differ (first image byte 0x%X; handler %u)\n", what, (unsigned)k, ae_last_hand());
        ok = 0;
    }
    for (f = 1; f <= NFLAW; f++) {
        memcpy(ps1ram, snap, PS1_RAM_SIZE);
        memcpy(g_scratch, snap_scr, PS1_SCRATCH_SIZE);
        ae_model(f);
        if (memcmp(ps1ram, img_m, PS1_RAM_SIZE) != 0 || memcmp(g_scratch, scr_m, PS1_SCRATCH_SIZE) != 0)
            seen[f]++;
    }
    memcpy(ps1ram, snap, PS1_RAM_SIZE);
    memcpy(g_scratch, snap_scr, PS1_SCRATCH_SIZE);
    return ok;
}

static unsigned long long rng_s;
static u32 ae_rnd(void) {
    rng_s = rng_s * 6364136223846793005ull + 1442695040888963407ull;
    return (u32)(rng_s >> 33);
}

static const u8 ae_edge[] = {0, 1, 2, 3, 0x0C, 0x0E, 0x0F, 0x10, 0x11, 0x1F, 0x20, 0x7F, 0x80, 0x8F, 0x90, 0xF0, 0xFF};
static u32 ae_pick(void) { return ae_edge[ae_rnd() % sizeof ae_edge]; }

/* a seeded case: the whole image patterned, the record random with the interesting bytes (kind +3, state +0xA, counter +0x387, the three colour bytes) biased to their edges, the
 * four table words, and a handler scenario that sometimes rewrites some of those bytes */
static void ae_gen(u32 seed) {
    u32 k;

    rng_s = seed;
    for (k = 0; k < PS1_RAM_SIZE; k++)
        ps1ram[k] = (u8)(pat_ram[k] ^ (u8)seed);
    for (k = 0; k < 0x400; k++)
        ps1ram[O_REC + k] = (u8)ae_rnd();
    for (k = 0; k < 4; k++)
        ae_wr32(O_TBL + 4 * k, A_HANDLER + 0x40 * k);
    ae_wr8(O_REC + 0xA, ae_rnd() % 4);
    ae_wr8(O_REC + 0x3F0, 0);
    ae_wr8(O_REC + 3, (ae_rnd() % 4 == 0) ? (ae_rnd() % 4) : 2);
    ae_wr8(O_REC + 0x387, (ae_rnd() % 2) ? 0 : (ae_rnd() % 3 == 0 ? ae_pick() : (ae_rnd() % 4)));
    if (ae_rnd() % 4 != 0) {
        ae_wr8(O_REC + 0x64, (ae_rnd() % 3 == 0) ? 0x10 : ae_pick());
        ae_wr8(O_REC + 0x65, ae_pick());
        ae_wr8(O_REC + 0x66, ae_pick());
    }
    h_n = 0;
    if (ae_rnd() % 3 == 0) {
        static const u32 offs[] = {3, 0x387, 0x64, 0x66, 0x65};

        h_n = 1 + ae_rnd() % 2;
        for (k = 0; k < h_n; k++) {
            h_off[k] = offs[ae_rnd() % 5];
            h_val[k] = (h_off[k] == 3) ? (ae_rnd() % 4) : ae_pick();
        }
    }
}

static int ae_lit(const char *what, int kind, int counter, int b64, int b65, int b66, int state,
                  int want15E, int want387, int want64, int want65, int want66) {
    u32 k;
    int ok = 1;

    for (k = 0; k < 0x400; k++)
        ps1ram[O_REC + k] = (u8)(0xA0 + k);
    for (k = 0; k < 4; k++)
        ae_wr32(O_TBL + 4 * k, A_HANDLER + 0x40 * k);
    ae_wr8(O_REC + 3, (u32)kind);
    ae_wr8(O_REC + 0xA, (u32)state);
    ae_wr8(O_REC + 0x387, (u32)counter);
    ae_wr8(O_REC + 0x64, (u32)b64);
    ae_wr8(O_REC + 0x65, (u32)b65);
    ae_wr8(O_REC + 0x66, (u32)b66);
    ae_wr16(O_REC + 0x15E, 0x5555);
    h_n = 0;
    h_calls = 0;
    st1d__Stg_state_tint_step((StgRec *)(ps1ram + O_REC));
    if (h_calls != 1 || ae_last_hand() != (unsigned)state + 1) {
        fprintf(stderr, "st1d func_8010E384: literal (%s): handler calls %u, handler %u (want %d)\n", what, h_calls, ae_last_hand(), state + 1);
        ok = 0;
    }
    if (ae_rd16(O_REC + 0x15E) != (u32)want15E || ae_rd8(O_REC + 0x387) != (u32)want387 || ae_rd8(O_REC + 0x64) != (u32)want64 || ae_rd8(O_REC + 0x65) != (u32)want65 ||
        ae_rd8(O_REC + 0x66) != (u32)want66) {
        fprintf(stderr, "st1d func_8010E384: literal (%s): f15E %04X +387 %02X +64 %02X +65 %02X +66 %02X (want %04X %02X %02X %02X %02X)\n", what, ae_rd16(O_REC + 0x15E),
                ae_rd8(O_REC + 0x387), ae_rd8(O_REC + 0x64), ae_rd8(O_REC + 0x65), ae_rd8(O_REC + 0x66), want15E, want387, want64, want65, want66);
        ok = 0;
    }
    return ok;
}

/* the rows: the cases of the asm written as numbers */
static int lits(void) {
    int ok = 1;

    memcpy(snap, ps1ram, PS1_RAM_SIZE);
    /* packed: 3 | 5 << 5 | 7 << 10 = 0x1CA3, bit 15 set; the blue byte counts to 8 */
    ok &= ae_lit("pack", 2, 0, 3, 5, 7, 1, 0x9CA3, 0, 3, 5, 8);
    /* packed 0x0C | 2 << 5 | 15 << 10 = 0x3C4C; the blue byte reaches 0x10: bit 15 cleared again, both steps by 4 */
    ok &= ae_lit("limit", 2, 0, 0x0C, 0x02, 0x0F, 2, 0x3C4C, 0, 0x10, 0x06, 0x10);
    /* the first byte already 0x10: nothing is stepped; 0x10 | 2 << 5 | (0x10 & 0x1F) << 10 = 0x4050 */
    ok &= ae_lit("limit, first byte 0x10", 2, 0, 0x10, 0x02, 0x10, 3, 0x4050, 0, 0x10, 0x02, 0x10);
    /* the blue byte 0x8F counts to 0x90, a negative signed byte: below the limit, so nothing more; the packed word masks the bytes (0x90 -> 0x10, 0x8F -> 0xF): 0x10 | 1 << 5 | 0xF << 10 = 0x3C30 */
    ok &= ae_lit("signed blue", 2, 0, 0x90, 0x01, 0x8F, 0, 0xBC30, 0, 0x90, 0x01, 0x90);
    /* the counter counts down, the colours are cleared, f15E = 0x8000 */
    ok &= ae_lit("counting", 2, 3, 9, 9, 9, 1, 0x8000, 2, 0, 0, 0);
    /* the counter 0x80 is non-zero (signed negative): counts to 0x7F */
    ok &= ae_lit("counting, negative", 2, 0x80, 9, 9, 9, 2, 0x8000, 0x7F, 0, 0, 0);
    /* byte +3 not 2: only the handler runs */
    ok &= ae_lit("kind 1", 1, 0, 3, 5, 7, 3, 0x5555, 0, 3, 5, 7);
    memcpy(ps1ram, snap, PS1_RAM_SIZE);
    return ok;
}

void functest_st1d_Stg_state_tint_step(void) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    u8 old_scr[PS1_SCRATCH_SIZE];
    unsigned i, f, seen[NFLAW + 1] = {0};
    u32 k;
    char what[32];

    FT_CHECK(old_ram != NULL);
    snap = malloc(PS1_RAM_SIZE);
    img_c = malloc(PS1_RAM_SIZE);
    img_m = malloc(PS1_RAM_SIZE);
    FT_CHECK(snap != NULL && img_c != NULL && img_m != NULL);
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(old_scr, g_scratch, PS1_SCRATCH_SIZE);
    for (k = 0; k < PS1_RAM_SIZE; k++)
        pat_ram[k] = (u8)((k * 131u + 7u) >> 3);
    pc_r4_install(&r4_t);
    FT_CHECK(lits());
    for (i = 0; i < NCASE; i++) {
        ae_gen(18000u + i);
        snprintf(what, sizeof what, "case %u", i);
        FT_CHECK(ae_same_run(what, seen));
    }
    for (f = 1; f <= NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "st1d_Stg_state_tint_step: the model-only control %u differs from the asm on %u cases\n", f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    pc_r4_install(NULL);
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, old_scr, PS1_SCRATCH_SIZE);
    free(old_ram);
    free(snap);
    free(img_c);
    free(img_m);
}
