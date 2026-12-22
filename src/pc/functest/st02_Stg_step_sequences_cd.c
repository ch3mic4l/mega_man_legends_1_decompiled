/* DATA-OK: test file, not game data (record offsets and synthetic values only). */
/* Equivalence test of st02__Stg_step_sequences_cd (src/ovl/st02/opening_flight_scene.c). Two sequence players
 * (cursor word St02_sequence_c_cursor / counter halfword St02_sequence_c_tick_count, and St02_sequence_d_cursor / St02_sequence_d_tick_count) that each advance one step per call. The expectation comes from the original asm
 * (Stg_step_sequences_cd.s of the matching build's split), read instruction by instruction and written as `model()` over an image of ps1ram, independent of the C (an entry is {u8 id; u8 pad; s16 ticks}):
 *   per half: c := the cursor word; t := the signed halfword at c+2; if t <= 0: the counter := 0 and the cursor word := (the cursor word, read again) + t * 4;
 *   then the counter := (u16)(counter + 1), c := the cursor word, and if (s16)counter == the signed halfword at c+2: the cursor word := c + 4, the counter := 0, id := the byte at the cursor
 *   word's new target, Math_pack_divmod_scaled(id, 0x33, 0x37, 5), Model_rows_copy_with_delta(the word at record +0x88, 0x110010 (first half) / 0x130012 (second), the result of Math_pack_divmod_scaled).
 * Math_pack_divmod_scaled and Model_rows_copy_with_delta are recording doubles (wraps.h, ft_hook_anim; test doubles of pc_functest only): the log of the calls, in order, each with the sixteen bytes of both
 * players' state at the call, is compared with the model's. Cursor 0 (the first trigger has not set it yet) reads the start of RAM; only the case with no jump and no match is tested there
 * (a match would step a cursor of 4, an address the original reads from the BIOS area and the PC does not map). All of ps1ram is compared after each call.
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

void st02__Stg_step_sequences_cd(StgRec *a);

#define REC 0x00170000u
#define SEQ_A 0x00171000u /* the entry tables of the two players, 64 entries each */
#define SEQ_B 0x00171400u
#define SEQ_N 64u
#define GL 0x0010A610u /* cursor 0, counter 0, cursor 1, counter 1 */
#define GL_LEN 16u
#define PSMASK 0x1FFFFFu
#define EFX0 0x110010u
#define EFX1 0x130012u

enum { F_NORESET_JUMP, F_NORESET_ADV, F_NOJUMP, F_LT, F_TICKS1, F_ADV2, F_OLDID, F_SWAPEFX, F_SWAPARGS, F_SKIP2, F_CNT1, F_CMPOLD, F_NOINC, F_NFLAW };
static const char *const FLAW_NAME[F_NFLAW] = {
    "no counter reset on the jump", "no counter reset on the advance", "no jump back", "jump only below 0", "jump by ticks, not ticks * 4", "advance by 2",
    "id from the old cursor", "effect constants swapped", "Model_rows_copy_with_delta arguments swapped", "second player skipped", "second player counts with the first counter",
    "compare against the entry before the jump", "counter compared before the increment",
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

/* Math_pack_divmod_scaled's result: one value per call, so a swapped or misplaced result shows */
static u32 d404_value(const Log *l) {
    unsigned i, k = 0;

    for (i = 0; i < l->n; i++) {
        k += l->e[i].kind == FTA_D404;
    }
    return r404 + k * 0x10001u;
}

static long long hook(int kind, long long a, long long b, long long c, long long d) {
    Ev *e;
    long long ret = 0;

    FT_CHECK(glog->n < MAXEV);
    if (glog->n >= MAXEV) {
        return 0;
    }
    if (kind == FTA_D404) {
        ret = (s32)d404_value(glog);
    }
    e = &glog->e[glog->n++];
    e->kind = kind;
    e->a = (u32)a;
    e->b = (u32)b;
    e->c = (u32)c;
    e->d = (u32)d;
    memcpy(e->w, ps1ram + GL, GL_LEN);
    return ret;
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

/* the asm, over `ram`; flaw < 0: the real thing */
static void model(u8 *ram, Log *l, int flaw) {
    unsigned h;

    l->n = 0;
    for (h = 0; h < 2; h++) {
        u32 base = GL + h * 8u;
        u32 cnt = base + 4u;
        u32 efx = h ? EFX1 : EFX0;
        u32 c0, c, n, cmp, r;
        s32 t, tk;

        if (flaw == F_SKIP2 && h == 1) {
            break;
        }
        if (flaw == F_CNT1 && h == 1) {
            cnt = GL + 4u;
        }
        if (flaw == F_SWAPEFX) {
            efx = h ? EFX0 : EFX1;
        }
        c0 = rd32(ram, base);
        t = (s16)rd16(ram, c0 + 2);
        if (flaw == F_NOJUMP ? 0 : (flaw == F_LT ? t < 0 : t <= 0)) {
            if (flaw != F_NORESET_JUMP) {
                wr16(ram, cnt, 0);
            }
            wr32(ram, base, rd32(ram, base) + (u32)(flaw == F_TICKS1 ? t : t * 4));
        }
        n = rd16(ram, cnt);
        cmp = (u16)(n + 1);
        if (flaw != F_NOINC) {
            n = cmp;
        }
        wr16(ram, cnt, (u16)cmp);
        c = rd32(ram, base);
        tk = (s16)rd16(ram, (flaw == F_CMPOLD ? c0 : c) + 2);
        if ((s32)(s16)n == tk) {
            u32 nc = c + (flaw == F_ADV2 ? 2u : 4u);

            wr32(ram, base, nc);
            if (flaw != F_NORESET_ADV) {
                wr16(ram, cnt, 0);
            }
            r = d404_value(l);
            ev_add(l, ram, FTA_D404, ram[((flaw == F_OLDID ? c : nc)) & PSMASK], 0x33, 0x37, 5);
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

/* one half's state: an entry table full of random entries, the cursor on entry `idx` (ticks `tcur`), the counter `cnt`. If tcur <= 0 the entry the jump lands on gets ticks 1 (the
 * counter restarts at 1, so a match) when `hit`; otherwise the entry the counter reaches is set to match when `hit`. */
static void setup_half(unsigned h, u16 cnt, unsigned idx, s16 tcur, int hit) {
    u32 tab = h ? SEQ_B : SEQ_A;
    unsigned i;

    for (i = 0; i < SEQ_N; i++) {
        ps1ram[tab + i * 4 + 0] = (u8)rng();
        ps1ram[tab + i * 4 + 1] = (u8)rng();
        wr16(ps1ram, tab + i * 4 + 2, (u16)rng());
    }
    if (tcur <= 0) {
        u32 tgt = tab + idx * 4 + (u32)((s32)tcur * 4);

        wr16(ps1ram, tab + idx * 4 + 2, (u16)tcur);
        if (hit && tcur != 0) {
            wr16(ps1ram, tgt + 2, 1);
        }
    } else if (hit) {
        cnt = (u16)(tcur - 1);
        wr16(ps1ram, tab + idx * 4 + 2, (u16)tcur);
    } else {
        wr16(ps1ram, tab + idx * 4 + 2, (u16)tcur);
        if ((u16)(cnt + 1) == (u16)tcur) {
            cnt++;
        }
    }
    wr32(ps1ram, GL + h * 8u, PS1_KSEG0_BASE | (tab + idx * 4));
    wr16(ps1ram, GL + h * 8u + 4, cnt);
}

/* cursor 0: the entry is read from the start of RAM; ticks w2 > 0 and the counter not reaching it */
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
    st02__Stg_step_sequences_cd((StgRec *)(ps1ram + REC));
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

static const s16 TCUR[] = {1, 2, 3, 7, 100, 0x7FFF, 0, -1, -2, -3, -8, (s16)0x8000};
#define NTCUR (sizeof TCUR / sizeof TCUR[0])

static void literal_rows(void) {
    static const u16 CNTS[] = {0, 5, 0x7FFE, 0x7FFF, 0xFFFE, 0xFFFF};
    unsigned i, j, k;

    memcpy(ps1ram, base_ram, PS1_RAM_SIZE);
    for (i = 0; i < sizeof CNTS / sizeof CNTS[0]; i++) {
        for (j = 0; j < NTCUR; j++) {
            for (k = 0; k < 4; k++) {
                setup_half(0, CNTS[i], 10, TCUR[j], k & 1);
                setup_half(1, CNTS[(i + 1) % (sizeof CNTS / sizeof CNTS[0])], 12, TCUR[(j + 5) % NTCUR], k >> 1);
                run_case();
                nlit++;
            }
        }
    }
    /* cursor 0: counts only */
    setup_zero(0, 5, 9);
    setup_zero(1, 9, 0x1234);
    run_case();
    nlit++;
    setup_half(0, 5, 20, 6, 0);
    setup_zero(1, 0xFFFF - 1, 0x1234);
    run_case();
    nlit++;
}

static void sweep(unsigned count) {
    unsigned k;

    for (k = 0; k < count; k++) {
        unsigned h;

        memcpy(ps1ram, base_ram, PS1_RAM_SIZE);
        for (h = 0; h < 2; h++) {
            u16 cnt = (rng() & 3) == 0 ? (u16)(0x7FF0u + (rng() & 0x1F)) : (u16)rng();
            unsigned idx = 8 + rng() % 33;
            s16 tcur = (rng() & 1) ? TCUR[rng() % NTCUR] : (s16)(rng() % 1000);

            setup_half(h, cnt, idx, tcur, (int)(rng() & 1));
        }
        run_case();
    }
}

void functest_st02_Stg_step_sequences_cd(void) {
    FtAnimHook *oldhook = ft_hook_anim;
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
    printf("Stg_step_sequences_cd: %d cases (%d literal rows); flawed models rejected:", ncases, nlit);
    for (i = 0; i < F_NFLAW; i++) {
        printf(" %u", rejected[i]);
    }
    printf("\n");
    for (i = 0; i < F_NFLAW; i++) {
        if (rejected[i] == 0) {
            fprintf(stderr, "Stg_step_sequences_cd: the flawed model \"%s\" was never rejected\n", FLAW_NAME[i]);
        }
        FT_CHECK(rejected[i] > 0);
    }
    memcpy(ps1ram, keep_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, keep_scr, PS1_SCRATCH_SIZE);
    ft_hook_anim = oldhook;
    FT_CHECK(memcmp(ps1ram, keep_ram, PS1_RAM_SIZE) == 0);
    FT_CHECK(memcmp(g_scratch, keep_scr, PS1_SCRATCH_SIZE) == 0);
    FT_CHECK(ft_hook_anim == oldhook);
}
