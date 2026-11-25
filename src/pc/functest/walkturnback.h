/* DATA-OK: test fixtures, not game data. The hex literals are record offsets and expected values derived by hand from the asm.
 * Shared equivalence test of the 112 B stage helper family 255, the walker's turn-back count (tools/families.py --extent: st03 0x8010F878,
 * st08 0x80109530, st10 0x8010988C, st12 0x801065B8, st13 0x80111634, st1b 0x801085E4; disassembly equal but for the relocations,
 * whose one target is rand, psyq_rand on the PC). A file declares its function (StgRec *, s32), defines WT_TARGET (the PC symbol),
 * WT_TEST (the test) and WT_LABEL, then includes this header (the d16pairadd.h pattern). m7-stgapply63 r1 dropped a formlint PLAIN
 * MATCHES cast in three copies (st08, st12, st1b), so each of them has an entry file.
 *
 * The model, read from st08's split instruction by instruction (R = the record):
 *   - the second argument 0 returns (beqz a1);
 *   - n = lhu R+0x348 + 1, sh n; (n & 0xFFFF) < 61 (sltiu) returns;
 *   - else R+0x348 = 0 (sh zero in the delay slot of the call: stored BEFORE rand runs), r = rand(), byte R+9 = 20,
 *     R+0x34A = (lhu R+0x56, read AFTER the call, + (r & 0x3F) + 2000) & 0xFFF.
 * Each case compares ALL of ps1ram and the scratchpad with the model (screenfix.h's sf_diff) and the record at the rand call; the
 * hook scribbles +0x56, +9 and the counter after its call, so a read before the call shows. Negative controls: eight flawed
 * models, each must disagree with the C on some case; six literal rows (worked by hand from the asm) are checked against the C and
 * the model. */
#include "functest.h"
#include "screenfix.h"
#include "wraps.h"
#include "ovl/stgrec.h"

#include <stdlib.h>

#define WT_REC 0x001F0000u
#define WT_LEN 0x400u

typedef struct {
    s32 active;
    u32 rnd;               /* rand's answer */
    u16 s_f56, s_cnt;      /* scribbled (xor) after rand */
    u8 s_f09;
} WtCase;

static const WtCase *wt_c;
static unsigned wt_calls, wt_bad;
static u8 wt_at_call[WT_LEN];

static long long wt_gen(int kind, long long a, long long b, long long c) {
    u16 v;

    (void)a; (void)b; (void)c;
    if (kind != FTG_RAND) {
        wt_bad++;
        return 0;
    }
    wt_calls++;
    memcpy(wt_at_call, ps1ram + WT_REC, WT_LEN);
    memcpy(&v, ps1ram + WT_REC + 0x56, 2);
    v ^= wt_c->s_f56;
    memcpy(ps1ram + WT_REC + 0x56, &v, 2);
    memcpy(&v, ps1ram + WT_REC + 0x348, 2);
    v ^= wt_c->s_cnt;
    memcpy(ps1ram + WT_REC + 0x348, &v, 2);
    ps1ram[WT_REC + 9] ^= wt_c->s_f09;
    return (long long)(s32)wt_c->rnd;
}

enum { WP_OFF, WP_LOW, WP_TURN, WP_N };

/* flaw 0 = the asm; 1..8 = the flawed models. Returns the number of rand calls; *at gets the record at the call. */
static unsigned wt_model(SfImg *m, const WtCase *c, int flaw, u8 *at, unsigned *paths) {
    u32 n, r, i;
    u16 f56;

    if (c->active == 0 && flaw != 7) {
        paths[WP_OFF]++;
        return 0;
    }
    n = (sf_ld16(m, WT_REC + 0x348) + 1u) & 0xFFFFu;
    sf_st16(m, WT_REC + 0x348, (u16)n);
    if (n < (flaw == 1 ? 62u : 61u)) {
        paths[WP_LOW]++;
        return 0;
    }
    paths[WP_TURN]++;
    if (flaw != 2) {
        sf_st16(m, WT_REC + 0x348, 0);
    }
    f56 = sf_ld16(m, WT_REC + 0x56); /* flaw 3 uses this value, read before the call */
    for (i = 0; i < WT_LEN; i++) {
        at[i] = sf_ld8(m, WT_REC + i);
    }
    r = c->rnd;
    sf_st16(m, WT_REC + 0x56, sf_ld16(m, WT_REC + 0x56) ^ c->s_f56);
    sf_st16(m, WT_REC + 0x348, sf_ld16(m, WT_REC + 0x348) ^ c->s_cnt);
    sf_st8(m, WT_REC + 9, sf_ld8(m, WT_REC + 9) ^ c->s_f09);
    if (flaw == 2) {
        sf_st16(m, WT_REC + 0x348, 0);
    }
    sf_st8(m, WT_REC + 9, flaw == 8 ? 21 : 20);
    if (flaw != 3) {
        f56 = sf_ld16(m, WT_REC + 0x56);
    }
    sf_st16(m, WT_REC + 0x34A, (u16)(((u32)f56 + (r & (flaw == 4 ? 0x7Fu : 0x3Fu)) + (flaw == 5 ? 2001u : 2000u)) & (flaw == 6 ? 0xFFFFu : 0xFFFu)));
    return 1;
}

typedef struct {
    const char *what;
    s32 active;
    u16 cnt, f56;
    u32 rnd;
    u16 x_cnt, x_34a;
    u8 x_09;
    unsigned x_calls;
} WtRow;
#define WT_09 0x5Au
#define WT_34A 0x1234u
static const WtRow wt_rows[] = {
    {"off: nothing", 0, 0x3C, 0x0F00, 0x41, 0x3C, WT_34A, WT_09, 0},
    {"count 0x3B -> 0x3C: below 61", 1, 0x3B, 0x0F00, 0x41, 0x3C, WT_34A, WT_09, 0},
    {"count 0x3C -> 0x3D: the turn", 1, 0x3C, 0x0F00, 0x41, 0, 0x6D1, 20, 1},
    {"count 0xFFFF -> 0: below 61", 1, 0xFFFF, 0x0F00, 0x41, 0, WT_34A, WT_09, 0},
    {"count 0x100, f56 0xFFFF, rand 0x3F: the 12-bit wrap", 1, 0x100, 0xFFFF, 0x3F, 0, 0x80E, 20, 1},
    {"negative argument counts as nonzero", -1, 0x3C, 0, 0xFFFFFFFFu, 0, 0x80F, 20, 1},
};

static u32 wt_rng_state = 0x255B00u;
static u32 wt_rng(void) {
    wt_rng_state = wt_rng_state * 1103515245u + 12345u;
    return wt_rng_state >> 7;
}

/* runs the C on pre and returns 1 when it agrees with model `flaw` (whole RAM, the call count and the record at the call) */
static int wt_agree(SfImg *pre, const WtCase *c, int flaw) {
    static SfImg want;
    static u8 at[WT_LEN];
    unsigned junk[WP_N] = {0}, calls;
    u32 d;

    want = *pre;
    calls = wt_model(&want, c, flaw, at, junk);
    sf_to_ram(pre);
    wt_c = c;
    wt_calls = 0;
    WT_TARGET((StgRec *)(ps1ram + WT_REC), c->active);
    d = sf_diff(&want);
    if (d != 0) {
        return 0;
    }
    sf_restore();
    return wt_calls == calls && (calls == 0 || memcmp(wt_at_call, at, WT_LEN) == 0);
}

void WT_TEST(void) {
    static u8 ram_save[PS1_RAM_SIZE], sp_save[PS1_SCRATCH_SIZE];
    static SfImg pre, want;
    static u8 at[WT_LEN];
    static const u16 cnts[] = {0, 1, 0x3B, 0x3C, 0x3D, 0x3E, 0x7FFF, 0x8000, 0xFFFE, 0xFFFF};
    FtGenHook *old_gen = ft_gen_hook;
    WtCase c;
    unsigned i, f, k, paths[WP_N], junk[WP_N] = {0}, rejected[9];
    unsigned nrows = (unsigned)(sizeof(wt_rows) / sizeof(wt_rows[0]));

    memcpy(ram_save, ps1ram, PS1_RAM_SIZE);
    memcpy(sp_save, g_scratch, PS1_SCRATCH_SIZE);
    sf_snapshot();
    ft_gen_hook = wt_gen;
    wt_bad = 0;
    memset(paths, 0, sizeof(paths));
    memset(rejected, 0, sizeof(rejected));

    /* (1) the literal rows */
    for (i = 0; i < nrows; i++) {
        const WtRow *w = &wt_rows[i];

        memset(&c, 0, sizeof(c));
        c.active = w->active;
        c.rnd = w->rnd;
        sf_reset(&pre);
        sf_add(&pre, WT_REC, WT_LEN);
        sf_random(&pre);
        sf_st16(&pre, WT_REC + 0x348, w->cnt);
        sf_st16(&pre, WT_REC + 0x56, w->f56);
        sf_st8(&pre, WT_REC + 9, WT_09);
        sf_st16(&pre, WT_REC + 0x34A, WT_34A);
        want = pre;
        FT_CHECK(wt_model(&want, &c, 0, at, junk) == w->x_calls);
        FT_CHECK(sf_ld16(&want, WT_REC + 0x348) == w->x_cnt && sf_ld16(&want, WT_REC + 0x34A) == w->x_34a && sf_ld8(&want, WT_REC + 9) == w->x_09);
        k = (unsigned)wt_agree(&pre, &c, 0);
        if (!k) {
            fprintf(stderr, WT_LABEL ": literal row \"%s\": the C differs from the model\n", w->what);
        }
        FT_CHECK(k);
    }

    /* (2) random cases: the C == the model; each flawed model must disagree somewhere */
    for (i = 0; i < 1200; i++) {
        memset(&c, 0, sizeof(c));
        c.active = (wt_rng() & 3) == 0 ? 0 : (s32)(wt_rng() | 1u);
        c.rnd = wt_rng() ^ (wt_rng() << 16);
        if (wt_rng() & 1) {
            c.s_f56 = (u16)wt_rng();
            c.s_cnt = (u16)wt_rng();
            c.s_f09 = (u8)wt_rng();
        }
        sf_reset(&pre);
        sf_add(&pre, WT_REC, WT_LEN);
        sf_random(&pre);
        sf_st16(&pre, WT_REC + 0x348, (wt_rng() & 3) ? cnts[wt_rng() % (sizeof(cnts) / sizeof(cnts[0]))] : (u16)wt_rng());
        want = pre;
        (void)wt_model(&want, &c, 0, at, paths);
        k = (unsigned)wt_agree(&pre, &c, 0);
        if (!k) {
            fprintf(stderr, WT_LABEL ": random case %u (active %d, counter 0x%X): the C differs from the model\n", i, (int)c.active, sf_ld16(&pre, WT_REC + 0x348));
        }
        FT_CHECK(k);
        for (f = 1; f <= 8; f++) {
            if (!rejected[f] && !wt_agree(&pre, &c, (int)f)) {
                rejected[f]++;
            }
        }
    }
    for (f = 1; f <= 8; f++) {
        if (!rejected[f]) {
            fprintf(stderr, WT_LABEL ": flawed model %u was not rejected\n", f);
        }
        FT_CHECK(rejected[f] != 0);
    }
    for (i = 0; i < WP_N; i++) {
        FT_CHECK(paths[i] != 0);
    }
    FT_CHECK(wt_bad == 0);

    ft_gen_hook = old_gen;
    memcpy(ps1ram, ram_save, PS1_RAM_SIZE);
    memcpy(g_scratch, sp_save, PS1_SCRATCH_SIZE);
}
