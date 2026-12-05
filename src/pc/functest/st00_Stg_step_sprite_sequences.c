/* DATA-OK: test file, not game data (record offsets and synthetic values only). */
/* Equivalence test of the FUNCTIONAL `Stg_step_sprite_sequences` (FAKEMATCH(volatile, F1, D12) in m7-fablepass10, returned to FUNCTIONAL in m7-fablepass10fix1) of the st00 overlay (src/ovl/st00/text_8010A9C8.c; the C symbol of the PC build is st00__Stg_step_sprite_sequences): two sequence players
 * (cursor word St00_sprite_sequence_a_cursor / counter halfword St00_sprite_sequence_a_tick_count, and St00_sprite_sequence_b_cursor / St00_sprite_sequence_b_tick_count) that each advance one step per call. The expectation comes from the original asm
 * (Stg_step_sprite_sequences.s of the matching build's split), read instruction by instruction and written as `model()` over an image of ps1ram, independent of the C:
 *   per half: n := (u16)(counter + 1), stored; cursor c := the word; if (s16)n == the halfword at c+2 (an entry is {u8 id; u8 pad; s16 ticks}): c' := c + 4 is stored, t := the halfword at c'+2
 *   (signed); if t <= 0 the cursor word := c' + t * 4; the counter := 0; then the cursor word is read again, id := the byte at it, Math_pack_divmod_scaled(id, 0x2A, 0x33, 6), and
 *   Model_rows_copy_with_delta(the word at record +0x88, 0x110010 (first half) / 0x130012 (second), the result of Math_pack_divmod_scaled). A half without the match only counts.
 * Math_pack_divmod_scaled and Model_rows_copy_with_delta are recording doubles (wraps.h, ft_hook_anim; test doubles of pc_functest only): the log of the calls, in order, each with the sixteen bytes of both
 * players' state at the call, is compared with the model's. The cursor is the stored PS1 address in any alias, and every step is an add on it: a KSEG1 cursor
 * 0xA0171000 steps to 0xA0171004, a KSEG0-base cursor 0x80000000 to 0x80000004, and cursor 0 (the first trigger has not set it yet) to 4, all three through a match and
 * the jumps of next ticks 1, 0 and -1. Cursor 0 and the step to 4 read the bottom of RAM (KUSEG, the same physical RAM on the PS1; PS1_P_LOW on the PC). The sweep
 * draws KSEG0 or KSEG1 cursors. All of ps1ram is compared after each call.
 * Flawed models run on the same cases and must each be rejected at least once. */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

void st00__Stg_step_sprite_sequences(StgRec *obj);

#define REC 0x00170000u
#define SEQ_A 0x00171000u /* the entry tables of the two players, 64 entries each */
#define SEQ_B 0x00171400u
#define SEQ_N 64u
#define GL 0x00122478u /* cursor 0, counter 0, cursor 1, counter 1 */
#define GL_LEN 16u
#define PSMASK 0x1FFFFFu
#define EFX0 0x110010u
#define EFX1 0x130012u

enum { F_NORESET, F_NOJUMP, F_LT, F_ZEXT, F_ADV2, F_OLDID, F_SWAPEFX, F_SWAPARGS, F_SKIP2, F_CNT1, F_REBUILT, F_NFLAW };
static const char *const FLAW_NAME[F_NFLAW] = {
    "no counter reset", "no jump back", "jump only below -1", "zero-extended compare", "advance by 2", "id from the old cursor",
    "effect constants swapped", "Model_rows_copy_with_delta arguments swapped", "second player skipped", "second player counts with the first counter",
    "next cursor rebuilt as a KSEG0 address (0 kept)",
};

typedef struct {
    int kind;
    u32 a, b, c, d;
    u8 w[GL_LEN];
} Ev;
#define MAXEV 8
typedef struct {
    Ev e[MAXEV];
    unsigned n;
} Log;

static u8 base_ram[PS1_RAM_SIZE], init_ram[PS1_RAM_SIZE], c_ram[PS1_RAM_SIZE], m_ram[PS1_RAM_SIZE], f_ram[PS1_RAM_SIZE], keep_ram[PS1_RAM_SIZE];
static u8 init_scr[PS1_SCRATCH_SIZE], keep_scr[PS1_SCRATCH_SIZE];
static Log c_log, m_log, f_log;
static Log *glog;
static u32 r404;
static unsigned rejected[F_NFLAW];
static int ncases, nlit;
static u32 rs = 0x2545F491u;

static u32 rng(void) {
    rs ^= rs << 13;
    rs ^= rs >> 17;
    rs ^= rs << 5;
    return rs;
}

static u32 d404_value(const Log *l) {
    unsigned i, k = 0;

    for (i = 0; i < l->n; i++) {
        k += l->e[i].kind == FTA_D404;
    }
    return r404 + k * 0x10001u;
}

static long long hook(int kind, long long a, long long b, long long c, long long d) {
    Ev *e;

    FT_CHECK(glog->n < MAXEV);
    if (glog->n >= MAXEV) {
        return 0;
    }
    e = &glog->e[glog->n];
    e->kind = kind;
    e->a = (u32)a;
    e->b = (u32)b;
    e->c = (u32)c;
    e->d = (u32)d;
    memcpy(e->w, ps1ram + GL, GL_LEN);
    glog->n++;
    if (kind == FTA_D404) {
        glog->n--; /* the value counts the earlier calls only */
        {
            s32 v = (s32)d404_value(glog);

            glog->n++;
            return v;
        }
    }
    return 0;
}

static u8 rd8(const u8 *ram, u32 a) {
    return ram[a & PSMASK];
}

static u16 rd16(const u8 *ram, u32 a) {
    u16 v;

    memcpy(&v, ram + (a & PSMASK), 2); /* PS1-layout */
    return v;
}

static u32 rd32(const u8 *ram, u32 a) {
    u32 v;

    memcpy(&v, ram + (a & PSMASK), 4); /* PS1-layout */
    return v;
}

static void wr16(u8 *ram, u32 a, u16 v) {
    memcpy(ram + (a & PSMASK), &v, 2); /* PS1-layout */
}

static void wr32(u8 *ram, u32 a, u32 v) {
    memcpy(ram + (a & PSMASK), &v, 4); /* PS1-layout */
}

static void ev_add(Log *l, const u8 *ram, int kind, u32 a, u32 b, u32 c, u32 d) {
    Ev *e = &l->e[l->n++];

    e->kind = kind;
    e->a = a;
    e->b = b;
    e->c = c;
    e->d = d;
    memcpy(e->w, ram + GL, GL_LEN);
}

/* the r1 C's way back from a host pointer (PS1_A_LOW): the bottom of RAM is 0, anything else is its KSEG0 address */
static u32 rebuilt(u32 a) {
    a &= PSMASK;
    return a == 0 ? 0 : PS1_KSEG0_BASE | a;
}

/* the asm, over `ram`; flaw < 0: the real thing */
static void model(u8 *ram, Log *l, int flaw) {
    unsigned h;

    l->n = 0;
    for (h = 0; h < 2; h++) {
        u32 base = GL + h * 8u;
        u32 cnt = base + 4u;
        u32 efx = h ? EFX1 : EFX0;
        u32 n, cur, nc, c, r;
        s32 t;
        u32 tk;

        if (flaw == F_SKIP2 && h == 1) {
            break;
        }
        if (flaw == F_CNT1 && h == 1) {
            cnt = GL + 4u;
        }
        if (flaw == F_SWAPEFX) {
            efx = h ? EFX0 : EFX1;
        }
        n = (u16)(rd16(ram, cnt) + 1);
        wr16(ram, cnt, (u16)n);
        cur = rd32(ram, base);
        tk = (u32)(s32)(s16)rd16(ram, cur + 2);
        if (flaw == F_ZEXT ? n == tk : (u32)(s32)(s16)n == tk) {
            nc = cur + (flaw == F_ADV2 ? 2u : 4u);
            if (flaw == F_REBUILT) {
                nc = rebuilt(nc);
            }
            wr32(ram, base, nc);
            t = (s16)rd16(ram, nc + 2);
            if (flaw == F_NOJUMP ? 0 : (flaw == F_LT ? t < -1 : t <= 0)) {
                wr32(ram, base, nc + (u32)(t * 4));
            }
            if (flaw != F_NORESET) {
                wr16(ram, cnt, 0);
            }
            c = rd32(ram, base);
            r = (u32)(u8)rd8(ram, flaw == F_OLDID ? cur : c);
            ev_add(l, ram, FTA_D404, r, 0x2A, 0x33, 6);
            r = d404_value(l) - 0; /* the earlier calls only: this call is already in the log */
            r -= 0x10001u;
            if (flaw == F_SWAPARGS) {
                ev_add(l, ram, FTA_D320, efx, rd32(ram, REC + 0x88), r, 0);
            } else {
                ev_add(l, ram, FTA_D320, rd32(ram, REC + 0x88), efx, r, 0);
            }
        }
    }
}

static int ev_eq(const Ev *a, const Ev *b) {
    return a->kind == b->kind && a->a == b->a && a->b == b->b && a->c == b->c && a->d == b->d && memcmp(a->w, b->w, GL_LEN) == 0;
}

static int log_eq(const Log *a, const Log *b) {
    unsigned i;

    if (a->n != b->n) {
        return 0;
    }
    for (i = 0; i < a->n; i++) {
        if (!ev_eq(&a->e[i], &b->e[i])) {
            return 0;
        }
    }
    return 1;
}

/* one half's state: an entry table full of random entries, the entry at `idx` with `tcur` and the next one with `tnext`; cursor on idx in the segment `seg`
 * (PS1_KSEG0_BASE or PS1_KSEG1_BASE), the counter `cnt` */
static void setup_seg(unsigned h, u16 cnt, unsigned idx, s16 tcur, s16 tnext, u32 seg) {
    u32 tab = h ? SEQ_B : SEQ_A;
    unsigned i;

    for (i = 0; i < SEQ_N; i++) {
        ps1ram[tab + i * 4 + 0] = (u8)rng();
        ps1ram[tab + i * 4 + 1] = (u8)rng();
        wr16(ps1ram, tab + i * 4 + 2, (u16)rng());
    }
    wr16(ps1ram, tab + idx * 4 + 2, (u16)tcur);
    wr16(ps1ram, tab + (idx + 1) * 4 + 2, (u16)tnext);
    wr32(ps1ram, GL + h * 8u, seg | (tab + idx * 4));
    wr16(ps1ram, GL + h * 8u + 4, cnt);
}

static void setup_half(unsigned h, u16 cnt, unsigned idx, s16 tcur, s16 tnext) {
    setup_seg(h, cnt, idx, tcur, tnext, PS1_KSEG0_BASE);
}

/* a cursor `cur` on the bottom of RAM (0 or 0x80000000): the entry at byte 0 with `tcur`, the next one at byte 4 with `tnext` */
static void setup_low(unsigned h, u16 cnt, u32 cur, s16 tcur, s16 tnext) {
    wr32(ps1ram, GL + h * 8u, cur);
    wr16(ps1ram, GL + h * 8u + 4, cnt);
    wr16(ps1ram, 2, (u16)tcur);
    wr16(ps1ram, 6, (u16)tnext);
}

static void setup_zero(unsigned h, u16 cnt, s16 w2) {
    wr32(ps1ram, GL + h * 8u, 0);
    wr16(ps1ram, GL + h * 8u + 4, cnt);
    wr16(ps1ram, 2, (u16)w2);
}

static void run_case(void) {
    int f;

    r404 = rng();
    wr32(ps1ram, REC + 0x88, rng());
    memcpy(init_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(init_scr, g_scratch, PS1_SCRATCH_SIZE);

    c_log.n = 0;
    glog = &c_log;
    ft_hook_anim = hook;
    st00__Stg_step_sprite_sequences((StgRec *)(ps1ram + REC));
    ft_hook_anim = NULL;
    memcpy(c_ram, ps1ram, PS1_RAM_SIZE);
    FT_CHECK(memcmp(g_scratch, init_scr, PS1_SCRATCH_SIZE) == 0);

    memcpy(m_ram, init_ram, PS1_RAM_SIZE);
    model(m_ram, &m_log, -1);
    FT_CHECK(log_eq(&c_log, &m_log));
    FT_CHECK(memcmp(c_ram, m_ram, PS1_RAM_SIZE) == 0);
    FT_CHECK(memcmp(c_ram, init_ram, GL) == 0 && memcmp(c_ram + GL + GL_LEN, init_ram + GL + GL_LEN, PS1_RAM_SIZE - GL - GL_LEN) == 0);

    for (f = 0; f < F_NFLAW; f++) {
        memcpy(f_ram, init_ram, PS1_RAM_SIZE);
        model(f_ram, &f_log, f);
        if (!log_eq(&c_log, &f_log) || memcmp(c_ram, f_ram, PS1_RAM_SIZE) != 0) {
            rejected[f]++;
        }
    }
    memcpy(ps1ram, base_ram, PS1_RAM_SIZE);
    ncases++;
}

static const s16 NEXT_T[] = {1, 2, 3, 7, 100, 0, -1, -2, -3, -8, (s16)0x8000};

static void literal_rows(void) {
    static const u16 CNTS[] = {0, 5, 0x7FFE, 0x7FFF, 0xFFFE, 0xFFFF};
    unsigned i, j;

    memcpy(ps1ram, base_ram, PS1_RAM_SIZE);
    for (i = 0; i < sizeof CNTS / sizeof CNTS[0]; i++) {
        for (j = 0; j < sizeof NEXT_T / sizeof NEXT_T[0]; j++) {
            u16 n = (u16)(CNTS[i] + 1);

            setup_half(0, CNTS[i], 10, (s16)n, NEXT_T[j]);
            setup_half(1, CNTS[i], 12, (s16)n, NEXT_T[(j + 3) % (sizeof NEXT_T / sizeof NEXT_T[0])]);
            run_case();
            nlit++;
            setup_half(0, CNTS[i], 10, (s16)(n + 1), NEXT_T[j]);
            setup_half(1, CNTS[i], 12, (s16)n, 5);
            run_case();
            nlit++;
            setup_half(0, CNTS[i], 10, (s16)n, 5);
            setup_half(1, CNTS[i], 12, (s16)(n + 1), NEXT_T[j]);
            run_case();
            nlit++;
        }
    }
    /* cursor 0: counts only */
    setup_zero(0, 5, 0);
    setup_zero(1, 9, 0);
    run_case();
    nlit++;
    setup_half(0, 5, 20, 6, -2);
    setup_zero(1, 0xFFFF - 1, 0x1234);
    run_case();
    nlit++;
    /* KSEG1 cursors (0xA0171000 and 0xA0171400 step by 4 in KSEG1), through every next ticks */
    for (j = 0; j < sizeof NEXT_T / sizeof NEXT_T[0]; j++) {
        setup_seg(0, 5, 0, 6, NEXT_T[j], PS1_KSEG1_BASE);
        setup_seg(1, 0xFFFE, 0, (s16)0xFFFF, NEXT_T[(j + 3) % (sizeof NEXT_T / sizeof NEXT_T[0])], PS1_KSEG1_BASE);
        run_case();
        nlit++;
    }
    /* a matching cursor on the bottom of RAM, 0x80000000 and 0 (step to 4), each half: next ticks 1 (stays at 4), 0 (jump 0) and -1 (back to the base);
     * ticks below -1 would leave RAM, as on the PS1 */
    {
        static const s16 LOW_T[] = {1, 0, -1};
        unsigned h;

        for (h = 0; h < 2; h++) {
            for (j = 0; j < sizeof LOW_T / sizeof LOW_T[0]; j++) {
                setup_half(h ^ 1, 9, 14, 3, 5);
                setup_low(h, 5, PS1_KSEG0_BASE, 6, LOW_T[j]);
                run_case();
                nlit++;
                setup_half(h ^ 1, 9, 14, 3, 5);
                setup_low(h, 5, 0, 6, LOW_T[j]);
                run_case();
                nlit++;
            }
        }
    }
}

static void sweep(unsigned count) {
    unsigned k;

    for (k = 0; k < count; k++) {
        unsigned h;

        memcpy(ps1ram, base_ram, PS1_RAM_SIZE);
        for (h = 0; h < 2; h++) {
            u16 cnt = (rng() & 3) == 0 ? (u16)(0x7FF0u + (rng() & 0x1F)) : (u16)rng();
            u16 n = (u16)(cnt + 1);
            unsigned idx = 8 + rng() % 33;
            s16 tcur = (rng() & 1) ? (s16)n : (s16)(n + 1 + rng() % 1000);
            s16 tnext = NEXT_T[rng() % (sizeof NEXT_T / sizeof NEXT_T[0])];

            setup_seg(h, cnt, idx, tcur, tnext, (rng() & 1) ? PS1_KSEG1_BASE : PS1_KSEG0_BASE);
        }
        run_case();
    }
}

void functest_st00_Stg_step_sprite_sequences(void) {
    u32 i;

    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);
    for (i = 0; i < PS1_RAM_SIZE; i += 4) {
        u32 w = rng();

        memcpy(base_ram + i, &w, 4);
    }
    literal_rows();
    sweep(500);
    FT_CHECK(ft_hook_anim == NULL);
    printf("Stg_step_sprite_sequences: %d cases (%d literal rows); flawed models rejected:", ncases, nlit);
    for (i = 0; i < F_NFLAW; i++) {
        printf(" %u", rejected[i]);
    }
    printf("\n");
    for (i = 0; i < F_NFLAW; i++) {
        if (rejected[i] == 0) {
            fprintf(stderr, "Stg_step_sprite_sequences: the flawed model \"%s\" was never rejected\n", FLAW_NAME[i]);
        }
        FT_CHECK(rejected[i] > 0);
    }
    memcpy(ps1ram, keep_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, keep_scr, PS1_SCRATCH_SIZE);
}
