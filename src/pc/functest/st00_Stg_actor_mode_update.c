/* DATA-OK: test file, not game data (record offsets and synthetic values only). */
/* Test of the st00 overlay function `Stg_actor_mode_update` (src/ovl/st00/stage_entry_and_intro_cues.c; the C symbol of the PC build is st00__Stg_actor_mode_update), the per-frame wrapper of an actor slot, for its
 * PS1-layout word: the word at record +0x368 (group +0x40) holds the PS1 address of the effect record `Pool_take_small_effect` returned, and four bytes follow it (+0x36C..+0x36F). A
 * pointer-sized store there would write 8 bytes on the PC, a host address into a 4-byte field (the review of m7-userpath17 r1, finding 1). The branch under test: record flag
 * bit 5 of +3 set (Chase_step_toward_player is not called; group flag 0x10 is cleared), group flags 1 and 2 clear (no state change, no Stg_actor_take_hit), group flag 0x40 set, the handler (a
 * native stand-in reached through the R4 table, St00_actor_mode_handlers[byte +9]) does nothing; the halfword +0x360 counted down underflows (0 or 0x8001..0xFFFF) -> Pool_take_small_effect (real), then,
 * with a record, kind 5, +2 := 0x80, +3 := 0x41 and the record's position (+0x14, 8 bytes) at the effect record's +0x38; then, record or not, Pool_defer_class20_free (real: the actor record is
 * slot 0 of the 0x3C0-byte pool: its pending bit, byte +0 := 0), Stage_pickup_drop_row (asm: a hook, wraps.h: the record, record + 0x180, the halfword +0x32E) and Sound_queue_command_at (real: the
 * sound 0xA1 and the words at +0x180 into the queue). The counters +0x35C, +0x35E, +0x332 (nonzero ones count down) are also checked.
 * The state-done branch (group flag 1, review of m7-fakematch4 r1, finding 1): with record byte +9 = 1 it takes +0xE, with +9 = 6 and the halfword +0x6E below 0x33 it takes 5
 * (the paths that call nothing); then the halfword store of zero at +0xA (state and +0xB, STG_SET_BYTE_PAIR), bit 6 of +3 and group flag 1 cleared (asm: sh zero,10(s0);
 * andi 0xbf; andi 0xfffe). State and +0xB are nonzero before it in every such case.
 * Expectation: by construction from the pre-image (the word is the PS1 address KSEG0 + offset of the first free record, 0 for none; the effect record's header as Pool_take_small_effect leaves it,
 * then the five fields), over ALL of ps1ram and the scratchpad (sf_diff). The four bytes after the word are nonzero in every case, so a store of 8 bytes shows. */
#include "functest.h"
#include "screenfix.h"
#include "wraps.h"
#include "r4.h"

#include <stdlib.h>

void st00__Stg_actor_mode_update(void *rec);

#define REC 0x0009F108u /* D_8009F108: slot 0 of the 0x3C0-byte pool Pool_defer_class20_free returns slots to */
#define REC_LEN 0x3C0u
#define POOL 0x000A3B40u /* Pool_class80_records: 2 banks of 32 records of 0x48 bytes */
#define POOL_LEN (64u * 0x48u)
#define BITS 0x00098838u /* Pool_class80_in_use: the in-use words of the two banks */
#define PEND 0x0009880Cu /* Pool_class20_pending: pending word of the 0x3C0 pool; Pool_class20_in_use its in-use word */
#define USEW 0x000987E8u
#define TBL 0x0011BEA8u /* St00_actor_mode_handlers: 16 handler addresses */
#define QPTR 0x00098938u
#define QBASE 0x000BE4F8u
#define QSENT 0x000BE6D8u
#define TOP (1u << 31) /* the in-use bit of the first record of a bank */
#define HADDR (PS1_KSEG0_BASE + 0x11000u) /* the stand-in handler's PS1 address in the private R4 table */

static u32 h_calls;
static void *h_arg;
static u32 n47, a47_0, a47_1;
static s32 a47_2;

static void handler(void *r) {
    h_calls++;
    h_arg = r;
}

static void hook47(void *a, void *b, s32 c) {
    n47++;
    a47_0 = (u32)((u8 *)a - ps1ram);
    a47_1 = (u32)((u8 *)b - ps1ram);
    a47_2 = c;
}

static const Ps1FnEntry r4_e[] = {{HADDR, (void (*)(void))handler}};
static const char *const r4_n[] = {"handler"};
static const Ps1FnTable r4_t = {r4_e, r4_n, 1, NULL, 0};

typedef struct {
    u32 bits[2];
    u8 f03, f09;
    u16 grp;      /* the group flags, +0x328 */
    u16 c34, c36, ca, c38; /* +0x35C, +0x35E, +0x332, +0x360 */
    u8 st, f0B, f0E; /* +0xA, +0xB, +0xE */
    s16 h6E;      /* +0x6E */
    s16 arg6;     /* +0x32E */
    u32 qslot;
} Case;

static void windows(SfImg *m) {
    sf_add(m, REC, REC_LEN);
    sf_add(m, 0x00098830u, 0x20u);
    sf_add(m, 0x000987E0u, 0x40u);
    sf_add(m, POOL - 0x20u, POOL_LEN + 0x40u);
    sf_add(m, TBL, 0x40u);
    sf_add(m, 0x00098930u, 0x10u);
    sf_add(m, QBASE, QSENT + 0x14u - QBASE);
}

static void build(SfImg *m, const Case *c) {
    u32 i;

    sf_reset(m);
    windows(m);
    sf_random(m);
    for (i = 0; i < 16; i++) {
        sf_st32(m, TBL + 4 * i, HADDR);
    }
    sf_st32(m, BITS, c->bits[0]);
    sf_st32(m, BITS + 4, c->bits[1]);
    sf_st8(m, REC + 3, c->f03);
    sf_st8(m, REC + 9, c->f09);
    sf_st8(m, REC + 0xA, c->st);
    sf_st8(m, REC + 0xB, c->f0B);
    sf_st8(m, REC + 0xE, c->f0E);
    sf_st16(m, REC + 0x6E, (u16)c->h6E);
    sf_st16(m, REC + 0x328, c->grp);
    sf_st16(m, REC + 0x328 + 0x34, c->c34);
    sf_st16(m, REC + 0x328 + 0x36, c->c36);
    sf_st16(m, REC + 0x328 + 0xA, c->ca);
    sf_st16(m, REC + 0x328 + 0x38, c->c38);
    sf_st16(m, REC + 0x328 + 6, (u16)c->arg6);
    for (i = 0x36C; i < 0x370; i++) {
        sf_st8(m, REC + i, (u8)(0xA0u + i)); /* the four bytes after the word: nonzero, distinct */
    }
    sf_st32(m, QPTR, PS1_KSEG0_BASE + QBASE + 20u * c->qslot);
    sf_st32(m, PEND, 0);
    sf_st32(m, USEW, 0xFFFFFFFFu);
}

static void set_scratch(void) {
    u32 i;

    for (i = 0; i < PS1_SCRATCH_SIZE; i += 4) {
        u32 v = sf_rng();

        memcpy(g_scratch + i, &v, 4);
    }
    sf_snapshot_scratch();
}

/* by construction: the first clear bit (bit 31 - i of the bank's word, bank 0 first), -1 for none */
static int first_free(const Case *c) {
    int bank, i;

    for (bank = 0; bank < 2; bank++) {
        for (i = 0; i < 32; i++) {
            if (!(c->bits[bank] & (TOP >> i))) {
                return bank * 32 + i;
            }
        }
    }
    return -1;
}

static void expect(SfImg *w, const Case *c, int *had_fx) {
    u16 g = c->grp;
    u16 c38 = (u16)(c->c38 - 1);
    int k = first_free(c);

    *had_fx = 0;
    g &= 0xFFEF; /* bit 5 of +3 is set: Chase_step_toward_player is skipped and group flag 0x10 cleared */
    if (g & 1) {
        /* state done: only the two paths that call nothing are built (+9 = 1, or 6 with +0x6E < 0x33) */
        sf_st8(w, REC + 9, c->f09 == 1 ? c->f0E : 5);
        sf_st8(w, REC + 0xA, 0);
        sf_st8(w, REC + 0xB, 0);
        sf_st8(w, REC + 3, (u8)(c->f03 & 0xBF));
        g &= 0xFFFE;
    }
    sf_st16(w, REC + 0x328, g);
    if (c->c34 != 0) {
        sf_st16(w, REC + 0x328 + 0x34, (u16)(c->c34 - 1));
    }
    if (c->c36 != 0) {
        sf_st16(w, REC + 0x328 + 0x36, (u16)(c->c36 - 1));
    }
    if (c->ca != 0) {
        sf_st16(w, REC + 0x328 + 0xA, (u16)(c->ca - 1));
    }
    if (!(g & 0x40)) {
        return;
    }
    sf_st16(w, REC + 0x328 + 0x38, c38);
    if ((s16)c38 >= 0) {
        return;
    }
    if (k < 0) {
        sf_st32(w, REC + 0x368, 0);
    } else {
        u32 e = POOL + (u32)k * 0x48u, i;

        *had_fx = 1;
        sf_st32(w, BITS + 4u * (u32)(k / 32), c->bits[k / 32] | (TOP >> (k % 32)));
        sf_st32(w, REC + 0x368, PS1_KSEG0_BASE + e);
        sf_st16(w, e + 2, 0);
        sf_st32(w, e + 4, 0);
        sf_st32(w, e + 8, 0);
        sf_st32(w, e + 0xC, 0);
        sf_st8(w, e + 6, 3);
        sf_st32(w, e + 0x10, 0);
        sf_st8(w, e + 0, 5);
        sf_st8(w, e + 2, 0x80);
        sf_st8(w, e + 3, 0x41);
        for (i = 0; i < 8; i++) {
            sf_st8(w, e + 0x38 + i, sf_ld8(w, REC + 0x14 + i));
        }
    }
    /* Pool_defer_class20_free(rec): slot 0 of its pool */
    sf_st32(w, PEND, TOP);
    sf_st8(w, REC, 0);
    /* Sound_queue_command_at(0xA1, rec + 0x180) */
    {
        u32 q = QBASE + 20u * c->qslot;

        sf_st8(w, q, 1);
        sf_st16(w, q + 2, 0xA1);
        sf_st32(w, q + 4, sf_ld32(w, REC + 0x180));
        sf_st32(w, q + 8, sf_ld32(w, REC + 0x184));
        sf_st32(w, QPTR, PS1_KSEG0_BASE + q + 0x14u);
    }
}

static unsigned c_ok, c_none, c_nobranch, c_done;

static void run(const Case *c, const char *what) {
    SfImg pre, want;
    int had;
    u32 d;
    u8 canary[4];

    set_scratch();
    build(&pre, c);
    want = pre;
    expect(&want, c, &had);
    sf_to_ram(&pre);
    h_calls = n47 = 0;
    st00__Stg_actor_mode_update(ps1ram + REC);
    if (c->grp & 1) {
        c_done++;
        FT_CHECK(ps1ram[REC + 0xA] == 0 && ps1ram[REC + 0xB] == 0); /* stated once more: both bytes of the clear */
    }
    d = sf_diff(&want);
    if (d != 0) {
        fprintf(stderr, "st00 Stg_actor_mode_update: %s: %s differs at 0x%X\n", what, d > PS1_RAM_SIZE ? "the scratchpad" : "ps1ram", d > PS1_RAM_SIZE ? d - 1 - PS1_RAM_SIZE : d - 1);
    }
    FT_CHECK(d == 0);
    FT_CHECK(h_calls == 1 && h_arg == ps1ram + REC);
    {
        u16 g = (u16)(c->grp & 0xFFEF);
        int branch = (g & 0x40) && (s16)(u16)(c->c38 - 1) < 0;

        FT_CHECK(n47 == (branch ? 1u : 0u));
        if (branch) {
            FT_CHECK(a47_0 == REC && a47_1 == REC + 0x180 && a47_2 == c->arg6);
            if (had) {
                c_ok++;
            } else {
                c_none++;
            }
        } else {
            c_nobranch++;
        }
    }
    /* the word is a 4-byte PS1 address and the four bytes after it are the pre-image's (checked in the full compare; stated here once more) */
    memcpy(canary, ps1ram + REC + 0x36C, 4);
    FT_CHECK(canary[0] == (u8)(0xA0u + 0x36C) && canary[1] == (u8)(0xA0u + 0x36D) && canary[2] == (u8)(0xA0u + 0x36E) && canary[3] == (u8)(0xA0u + 0x36F));
}

void functest_st00_Stg_actor_mode_update(void) {
    static u8 ram_save[PS1_RAM_SIZE], sp_save[PS1_SCRATCH_SIZE];
    Case c;
    u32 i;

    memcpy(ram_save, ps1ram, PS1_RAM_SIZE);
    memcpy(sp_save, g_scratch, PS1_SCRATCH_SIZE);
    sf_snapshot();
    pc_r4_install(&r4_t);
    ft_hook_Stage_pickup_drop_row = hook47;
    memset(&c, 0, sizeof(c));
    c.f03 = 0x20;
    c.f09 = 3;
    c.grp = 0x40;
    c.c38 = 0;
    c.arg6 = 0x1234;
    run(&c, "an empty pool: the first record");
    c.bits[0] = 0xF8000000u;
    c.c34 = 3;
    c.c36 = 1;
    c.ca = 0x8000;
    c.grp = 0x5C | 0x10;
    c.qslot = 5;
    c.arg6 = -7;
    run(&c, "five records in use, counters running");
    c.bits[0] = 0xFFFFFFFFu;
    run(&c, "bank 0 full: bank 1's first record");
    c.bits[1] = 0xFFFFFFFEu;
    run(&c, "only the last record free");
    c.bits[1] = 0xFFFFFFFFu;
    run(&c, "all 64 in use: no record, the word is 0 and the four bytes after it stay");
    c.qslot = 23;
    run(&c, "all in use, the last queue slot");
    c.c38 = 1;
    run(&c, "the counter reaches 0: no branch");
    c.c38 = 0x8001;
    c.bits[1] = 0;
    run(&c, "the counter 0x8001 underflows to 0x8000");
    c.c38 = 0x8000;
    run(&c, "0x8000 counts down to 0x7FFF: no branch");
    c.grp = 0x0C;
    c.c38 = 0;
    run(&c, "group flag 0x40 clear: nothing");
    c.grp = 0x41;
    c.f09 = 1;
    c.f0E = 7;
    c.st = 3;
    c.f0B = 0x5A;
    c.f03 = 0x60;
    c.c38 = 0;
    run(&c, "state done, +9 = 1: +9 := +0xE, state and +0xB cleared");
    c.grp = 0x01;
    c.f09 = 6;
    c.h6E = 0x32;
    c.st = 1;
    c.f0B = 1;
    run(&c, "state done, +9 = 6, +0x6E = 0x32: +9 := 5");
    c.h6E = -0x100;
    c.f0B = 0xFF;
    c.st = 0xFF;
    c.grp = 0x4D;
    run(&c, "state done, +9 = 6, +0x6E negative, counters");
    c.f03 = 0x20;
    c.st = c.f0B = 0;
    for (i = 0; i < 400; i++) {
        c.bits[0] = sf_rng() % 3u == 0 ? 0xFFFFFFFFu : (sf_rng() % 2u ? sf_rng() : 0);
        c.bits[1] = sf_rng() % 3u == 0 ? 0xFFFFFFFFu : (sf_rng() % 2u ? sf_rng() : 0);
        c.f09 = (u8)(sf_rng() % 16u);
        c.grp = (u16)((sf_rng() & 0xFFFCu) | (sf_rng() % 2u ? 0x40u : 0u));
        c.c34 = (u16)(sf_rng() % 3u ? sf_rng() % 4u : sf_rng());
        c.c36 = (u16)(sf_rng() % 3u ? sf_rng() % 4u : sf_rng());
        c.ca = (u16)(sf_rng() % 3u ? sf_rng() % 4u : sf_rng());
        c.c38 = (u16)(sf_rng() % 3u ? sf_rng() % 3u : sf_rng());
        c.arg6 = (s16)sf_rng();
        c.qslot = sf_rng() % 24u;
        c.f03 = (u8)(sf_rng() | 0x20u);
        c.st = (u8)(sf_rng() | 1u);
        c.f0B = (u8)(sf_rng() | 1u);
        c.f0E = (u8)sf_rng();
        c.h6E = (s16)(sf_rng() % 2u ? (s32)(sf_rng() % 0x33u) - (s32)(sf_rng() % 2u) * 0x8000 : (s32)sf_rng());
        if (sf_rng() % 2u) {
            /* state done: +9 = 1, or 6 with +0x6E < 0x33 (the paths that call nothing) */
            c.grp |= 1;
            if (c.h6E < 0x33 && sf_rng() % 2u) {
                c.f09 = 6;
            } else {
                c.f09 = 1;
            }
        }
        run(&c, "seeded");
    }
    if (getenv("FT_COUNTS") != NULL) {
        fprintf(stderr, "st00 Stg_actor_mode_update: record %u none %u nobranch %u done %u\n", c_ok, c_none, c_nobranch, c_done);
    }
    FT_CHECK(c_ok > 30 && c_none > 10 && c_nobranch > 100 && c_done > 100);
    ft_hook_Stage_pickup_drop_row = NULL;
    pc_r4_install(NULL);
    memcpy(ps1ram, ram_save, PS1_RAM_SIZE);
    memcpy(g_scratch, sp_save, PS1_SCRATCH_SIZE);
}
