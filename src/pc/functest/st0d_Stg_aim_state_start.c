/* DATA-OK: test fixtures, not game data. The hex literals are record offsets and values derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `Stg_aim_state_start` of the st0d overlay (src/ovl/st0d/boat_shop_scenes.c; the C symbol of the PC build is st0d__Stg_aim_state_start) and of its identical-asm copy
 * `Stg_aim_state_start` (st0b; st0b__Stg_aim_state_start) (m7-stageasm17 r1). 372 bytes of asm, s0 = rec, s1 = aim record (0x30 bytes):
 *   byte +0 |= 6; Table_lookup_entry_stage(rec, 0). halfword +0x44 = 0x100, word +0xB4 = 0x808080, word +0x10 = 0, halfwords +0x46 and +0x48 = 0.
 *   aim +0x10 = (s16)rec+0x44 << 16 (0x01000000), aim +0x14 = (s16)rec+0x48 << 16 (0), aim +0x20 = (s16)rec+0x56 << 16.
 *   aim +0x2C = address of the entry table A when rec byte +3 is 1, else of the table B. loader(rec, aim) (st0d Stg_aim_load_path_step, st0b Stg_aim_load_path_step: recording doubles).
 *   words rec +0xBC, +0xC0, +0xC4, +0xC8 = 0.
 *   p = Pool_take_small_effect(): p != 0: p +0 = 1, +2 = 0x15, +3 = 0, +0xD = 0, +0xC = rec byte +1, +6 |= 0x20.
 *   p = Pool_take_small_effect(): p != 0: p +2 = 0x15, +0 = 1, +3 = 1, +0xC = rec byte +1, +6 |= 0x20.
 *   aim +0x28 = address of Stg_rowtab_create(rec, 2, address of rec + 0x14) (a recording double; 0 for NULL). rec byte +9 = 0; rec byte +8 += 1.
 *
 * Expectations. (1) `model()`: the asm above in its order on an image of ps1ram, the callees as **recording doubles** (Table_lookup_entry_stage and the loader and Stg_rowtab_create through ft_gen_hook,
 * Pool_take_small_effect through ft_hook_debris); one log record per call (callee, arguments with pointers as RAM offsets, a snapshot of the record, the aim record and both effect records at the call). The
 * C's call log and the whole of ps1ram afterwards equal the model's. (2) By construction (independent of the model): the call sequence, the constants, the cleared words, the counter.
 * Model-only controls (each must differ from the asm model on at least three cases): byte +0 |= 4; halfword +0x44 = 0x101; word +0xB4 = 0x808081; aim +0x20 << 8; table choice inverted;
 * table choice by bit 0 of +3; the word +0xC8 kept; first effect kind 2; second effect f3 = 0; first effect +0xD kept; second effect +6 |= 0x40; first effect +0xC from byte +3; count 3;
 * byte +9 kept; byte +8 += 2; second effect skipped when the first is NULL; second effect +2 = 0x14; aim +0x28 kept for a NULL table; aim +0x14 from halfword +0x44. */
#include "functest.h"

#define SIGN_BIT (1u << 31) /* a 32-bit value, not an address */
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void st0d__Stg_aim_state_start(StgRec *rec, s32 *aim);
void st0b__Stg_aim_state_start(StgRec *rec, s32 *aim);

#define REC 0x001F0000u
#define SZ_R 0x100u
#define AIM 0x001F1000u
#define SZ_A 0x30u
#define FX1 0x001F2000u
#define FX2 0x001F2100u
#define SZ_F 0x48u
#define NFLAW 19
#define MAXCALL 8
#define KSEG (0x7FFFFFFFu + 1u) /* the base of the PS1 KSEG0 mirror: the address of RAM offset 0 */
#define K_EVT 1
#define K_LDR 2
#define K_ALLOC 3
#define K_ROW 4

typedef struct {
    int kind;
    long long v[3];
    u8 rec[SZ_R], aim[SZ_A], fx1[SZ_F], fx2[SZ_F];
} Call;
typedef struct {
    int n;
    Call c[MAXCALL];
} Log;

typedef struct {
    const char *name;
    void (*fn)(StgRec *, s32 *);
    int k_ldr, k_row;
    u32 tab_a, tab_b; /* RAM offsets of the two entry tables */
} Member;

static Log mlog, clog;
static Log *curlog;
static u8 img[PS1_RAM_SIZE], keep_ram[PS1_RAM_SIZE], alt[PS1_RAM_SIZE];
static u8 keep_scr[PS1_SCRATCH_SIZE];
static u32 fxoff[2], rt_off; /* the effect records Pool_take_small_effect returns (0: NULL) and the row table Stg_rowtab_create returns */
static int alloc_i, cur_ldr, cur_row;

static u32 rd32(const u8 *p) { u32 v; memcpy(&v, p, 4); return v; }
static u32 rd16(const u8 *p) { u16 h; memcpy(&h, p, 2); return h; }
static void wr32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static void wr16(u8 *p, u32 v) { u16 h = (u16)v; memcpy(p, &h, 2); }

/* an s32 argument seen as the long long the hook gets */
static long long sx32(u32 v) { return v >= SIGN_BIT ? (long long)v - 0x100000000LL : (long long)v; }

static u32 hoff(const void *p) {
    const u8 *b = (const u8 *)p;

    if (b == NULL)
        return 0;
    return (b >= ps1ram && b < ps1ram + PS1_RAM_SIZE) ? (u32)(b - ps1ram) : 0xFFFFFFFFu;
}

static void event(Log *l, const u8 *ram, int kind, long long a, long long b, long long c) {
    Call *k;

    if (l->n < MAXCALL) {
        k = &l->c[l->n];
        memset(k, 0, sizeof *k);
        k->kind = kind;
        k->v[0] = a; k->v[1] = b; k->v[2] = c;
        memcpy(k->rec, ram + REC, SZ_R);
        memcpy(k->aim, ram + AIM, SZ_A);
        memcpy(k->fx1, ram + FX1, SZ_F);
        memcpy(k->fx2, ram + FX2, SZ_F);
    }
    l->n++;
}

static long long h_gen(int kind, long long a, long long b, long long c) {
    if (kind == FTG_F9C4) {
        event(curlog, ps1ram, K_EVT, hoff((const void *)(intptr_t)a), hoff((const void *)(intptr_t)b), 0);
        return 0;
    }
    if (kind == cur_ldr) {
        event(curlog, ps1ram, K_LDR, hoff((const void *)(intptr_t)a), hoff((const void *)(intptr_t)b), 0);
        return 0;
    }
    FT_CHECK(kind == cur_row);
    event(curlog, ps1ram, K_ROW, hoff((const void *)(intptr_t)a), b, c);
    return rt_off != 0 ? (long long)(intptr_t)(ps1ram + rt_off) : 0;
}

static long long h_deb(int kind, long long a, long long b, long long c) {
    u32 o;

    (void)a; (void)b; (void)c;
    FT_CHECK(kind == FTG_31618);
    FT_CHECK(alloc_i < 2);
    event(curlog, ps1ram, K_ALLOC, 0, 0, 0);
    o = fxoff[alloc_i < 2 ? alloc_i : 1];
    alloc_i++;
    return o != 0 ? (long long)(intptr_t)(ps1ram + o) : 0;
}

/* the asm, on the image `ram`, with the model-only control `flaw` */
static void model(u8 *ram, Log *l, int flaw, const Member *m) {
    u8 *r = ram + REC, *a = ram + AIM, *f;
    int sel;
    u32 v56;

    l->n = 0;
    alloc_i = 0;
    /* PS1-layout: owner record byte 0 */
    r[0] |= (flaw == 1) ? 4 : 6;
    event(l, ram, K_EVT, REC, 0, 0);
    wr16(r + 0x44, flaw == 2 ? 0x101u : 0x100u); /* PS1-layout */
    wr32(r + 0xB4, flaw == 3 ? 0x808081u : 0x808080u); /* PS1-layout */
    wr32(r + 0x10, 0); /* PS1-layout */
    wr16(r + 0x46, 0); /* PS1-layout */
    wr16(r + 0x48, 0); /* PS1-layout */
    /* PS1-layout: owner record and aim record offsets */
    wr32(a + 0x10, (u32)(s32)(s16)rd16(r + 0x44) * 0x10000u); /* PS1-layout: aim +0x10 */
    wr32(a + 0x14, (u32)(s32)(s16)rd16(r + (flaw == 19 ? 0x44 : 0x48)) * 0x10000u); /* PS1-layout: aim +0x14 */
    v56 = (u32)(s32)(s16)rd16(r + 0x56); /* PS1-layout */
    if (flaw == 4)
        wr32(a + 0x20, v56 * 0x100u); /* PS1-layout: aim +0x20 */
    else
        wr32(a + 0x20, v56 * 0x10000u); /* PS1-layout */
    sel = (flaw == 5) ? (r[3] != 1) : (flaw == 6) ? (r[3] & 1) : (r[3] == 1); /* PS1-layout */
    wr32(a + 0x2C, KSEG + (sel ? m->tab_a : m->tab_b)); /* PS1-layout: aim +0x2C */
    event(l, ram, K_LDR, REC, AIM, 0);
    wr32(r + 0xBC, 0); /* PS1-layout */
    wr32(r + 0xC0, 0); /* PS1-layout */
    wr32(r + 0xC4, 0); /* PS1-layout */
    if (flaw != 7)
        wr32(r + 0xC8, 0); /* PS1-layout */
    event(l, ram, K_ALLOC, 0, 0, 0);
    alloc_i = 1;
    if (fxoff[0] != 0) {
        f = ram + fxoff[0];
        /* PS1-layout: effect record bytes */
        f[0] = (flaw == 8) ? 2 : 1;
        f[2] = 0x15;
        f[3] = 0;
        if (flaw != 10)
            f[0xD] = 0;
        f[0xC] = (flaw == 12) ? r[3] : r[1]; /* PS1-layout */
        f[6] |= 0x20;
    }
    event(l, ram, K_ALLOC, 0, 0, 0);
    alloc_i = 2;
    if (fxoff[1] != 0 && !(flaw == 16 && fxoff[0] == 0)) {
        f = ram + fxoff[1];
        /* PS1-layout: effect record bytes */
        f[2] = (flaw == 17) ? 0x14 : 0x15;
        f[0] = 1;
        f[3] = (flaw == 9) ? 0 : 1;
        f[0xC] = r[1]; /* PS1-layout */
        f[6] |= (flaw == 11) ? 0x40 : 0x20;
    }
    event(l, ram, K_ROW, REC, flaw == 13 ? 3 : 2, sx32(KSEG + REC + 0x14));
    if (!(flaw == 18 && rt_off == 0))
        wr32(a + 0x28, rt_off != 0 ? KSEG + rt_off : 0); /* PS1-layout: aim +0x28 */
    if (flaw != 14)
        r[9] = 0; /* PS1-layout */
    r[8] = (u8)(r[8] + (flaw == 15 ? 2 : 1)); /* PS1-layout */
}

static u32 lcg(u32 *s) {
    *s = *s * 1664525u + 1013904223u;
    return *s >> 20;
}

static void fill(u32 *s, u32 off, u32 n) {
    u32 k;

    for (k = 0; k < n; k++) {
        *s = *s * 1664525u + 1013904223u;
        ps1ram[off + k] = (u8)(*s >> 16);
    }
}

static int run_case(const char *what, const Member *m, u32 seed, unsigned t, unsigned seen[NFLAW + 1]) {
    u32 k, s = seed * 2654435761u + 977u;
    int ok = 1;
    unsigned f, sc;
    static const u8 b03[] = {1, 1, 0, 2, 3, 0xFF, 1, 0x81};
    static const u16 w56[] = {0, 1, 0x7FFF, 0x8000, 0xFFFF, 0x1234, 0xFFFE, 0x100, 0x4000, 0xC000};
    static const u8 b08[] = {0, 1, 0x7F, 0xFE, 0xFF, 0x80, 5};
    static const u32 rts[] = {0, 0x1F3000u, 0x1F3010u, 0x1F0014u, 0x1F2000u, 0x1F3FFCu, 0};

    memcpy(ps1ram, keep_ram, PS1_RAM_SIZE);
    fill(&s, REC, SZ_R);
    fill(&s, AIM, SZ_A);
    fill(&s, FX1, SZ_F);
    fill(&s, FX2, SZ_F);
    ps1ram[REC + 3] = b03[lcg(&s) % (sizeof b03 / sizeof b03[0])]; /* PS1-layout */
    wr16(ps1ram + REC + 0x56, w56[lcg(&s) % (sizeof w56 / sizeof w56[0])]); /* PS1-layout */
    ps1ram[REC + 8] = b08[lcg(&s) % (sizeof b08 / sizeof b08[0])]; /* PS1-layout */
    sc = (unsigned)(lcg(&s) % 6);
    fxoff[0] = FX1;
    fxoff[1] = FX2;
    if (sc == 1)
        fxoff[0] = 0;
    else if (sc == 2)
        fxoff[1] = 0;
    else if (sc == 3)
        fxoff[0] = fxoff[1] = 0;
    else if (sc == 4)
        fxoff[1] = FX1;
    rt_off = rts[lcg(&s) % (sizeof rts / sizeof rts[0])];
    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);

    memcpy(img, keep_ram, PS1_RAM_SIZE);
    curlog = &mlog;
    model(img, &mlog, 0, m);

    clog.n = 0;
    curlog = &clog;
    alloc_i = 0;
    cur_ldr = m->k_ldr;
    cur_row = m->k_row;
    ft_gen_hook = h_gen;
    ft_hook_debris = h_deb;
    m->fn((StgRec *)(ps1ram + REC), (s32 *)(ps1ram + AIM));
    ft_gen_hook = NULL;
    ft_hook_debris = NULL;

    if (clog.n != mlog.n || memcmp(clog.c, mlog.c, sizeof(Call) * (size_t)(mlog.n < MAXCALL ? mlog.n : MAXCALL)) != 0) {
        fprintf(stderr, "%s (%s, seed %u): the call log differs (%d calls, model %d)\n", m->name, what, seed, clog.n, mlog.n);
        ok = 0;
    }
    if (memcmp(ps1ram, img, PS1_RAM_SIZE) != 0) {
        for (k = 0; k < PS1_RAM_SIZE; k++)
            if (ps1ram[k] != img[k]) {
                fprintf(stderr, "%s (%s, seed %u): first difference at ram 0x%X: got 0x%02X, want 0x%02X\n", m->name, what, seed, k, ps1ram[k], img[k]);
                break;
            }
        ok = 0;
    }
    if (memcmp(keep_scr, g_scratch, PS1_SCRATCH_SIZE) != 0) {
        fprintf(stderr, "%s (%s): a scratchpad store\n", m->name, what);
        ok = 0;
    }

    /* (2) by construction, on the C's result (the initial image is keep_ram) */
    {
        const u8 *r = ps1ram + REC, *o = keep_ram + REC, *a = ps1ram + AIM;
        /* PS1-layout: rec +0, +1, +3, +8, +9, +0x44, +0x56, +0xB4, +0xBC..+0xCB; aim +0x10, +0x14, +0x20, +0x28, +0x2C */
        u32 tab = (o[3] == 1) ? m->tab_a : m->tab_b;
        int good = clog.n == 5 && clog.c[0].kind == K_EVT && clog.c[1].kind == K_LDR && clog.c[2].kind == K_ALLOC && clog.c[3].kind == K_ALLOC && clog.c[4].kind == K_ROW &&
                   clog.c[4].v[1] == 2 && clog.c[4].v[2] == sx32(KSEG + REC + 0x14) && r[0] == (u8)(o[0] | 6) && rd16(r + 0x44) == 0x100 && rd32(r + 0xB4) == 0x808080u &&
                   rd32(a + 0x10) == 0x01000000u && rd32(a + 0x14) == 0 && rd32(a + 0x20) == (u32)((s32)(s16)rd16(o + 0x56) * 0x10000) && rd32(a + 0x2C) == KSEG + tab &&
                   rd32(a + 0x28) == (rt_off != 0 ? KSEG + rt_off : 0) && r[9] == 0 && r[8] == (u8)(o[8] + 1) &&
                   rd32(r + 0xBC) == 0 && rd32(r + 0xC0) == 0 && rd32(r + 0xC4) == 0 && rd32(r + 0xC8) == 0;

        if (!good) {
            fprintf(stderr, "%s (%s, seed %u): by construction: a field or a call is wrong (%d calls)\n", m->name, what, seed, clog.n);
            ok = 0;
        }
    }

    if (seen)
        for (f = 1; f <= NFLAW; f++) {
            static Log al;

            memcpy(alt, keep_ram, PS1_RAM_SIZE);
            curlog = &al;
            model(alt, &al, (int)f, m);
            if (memcmp(alt, img, PS1_RAM_SIZE) != 0 || al.n != mlog.n || memcmp(al.c, mlog.c, sizeof(Call) * (size_t)(mlog.n < MAXCALL ? mlog.n : MAXCALL)) != 0)
                seen[f]++;
        }
    (void)t;
    return ok;
}

void functest_st0d_Stg_aim_state_start(void) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    u8 old_scr[PS1_SCRATCH_SIZE];
    unsigned i, f, seen[NFLAW + 1] = {0};
    u32 k;
    static const Member md = {"st0d Stg_aim_state_start", st0d__Stg_aim_state_start, FTG_ST0D_4800, FTG_ST0D_ROWTAB, 0x10D7D0u, 0x10DA34u};
    static const Member mb = {"st0b Stg_aim_state_start", st0b__Stg_aim_state_start, FTG_ST0B_23C0, FTG_ST0B_ROWTAB, 0x11B788u, 0x11B9ECu};

    FT_CHECK(old_ram != NULL);
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(old_scr, g_scratch, PS1_SCRATCH_SIZE);
    for (k = 0; k < PS1_RAM_SIZE; k++)
        keep_ram[k] = (u8)((k * 2654435761u) >> 24);
    for (i = 0; i < 1500; i++) {
        char name[32];

        snprintf(name, sizeof name, "case %u", i);
        FT_CHECK(run_case(name, &md, 0x7000u + i * 7u, i, seen));
        FT_CHECK(run_case(name, &mb, 0x9000u + i * 11u, i, NULL));
    }
    for (f = 1; f <= NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "st0d Stg_aim_state_start: the model-only control %u differs from the asm on %u cases\n", f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    FT_CHECK(ft_gen_hook == NULL && ft_hook_debris == NULL);
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, old_scr, PS1_SCRATCH_SIZE);
    free(old_ram);
}
