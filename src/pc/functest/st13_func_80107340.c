/* DATA-OK: test fixtures, not game data. The hex literals are record offsets and values derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `func_80107340` of the st13 overlay (src/ovl/st13/text_80104F90.c; the C symbol of the PC build is st13__func_80107340): an actor record's start-up
 * sound and scene flag. The asm model is sv_model() below. Its callees are recording hooks: Sce_flag_test (a canned answer per flag), func_8001A050 (the sound) and func_8001DA8C
 * (ft_gen_hook, FTG_DA8C); each logs its arguments and the record as it stands at the call.
 *
 * Expectations. (1) `sv_model()` on an image of ps1ram; the C's call log and the whole of ps1ram (and the scratchpad) must equal the model's.
 * (2) By construction (independent of the model): literal rows for the byte +5 of 0, 1, 2 and 3.
 * Model-only controls (each must differ from the asm model on at least three cases): see sv_model() flaws 1..13. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "wraps.h"
#include "ovl/stgrec.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void st13__func_80107340(StgRec *rec);

#define SV_REC 0x001F0000u /* the record */
#define SV_SZ_R 0x40u
#define SV_MAXCALL 6
#define SV_NFLAW 13

typedef struct {
    long long v[3]; /* kind (1 flag test, 2 sound, 3 flag set), first and second argument */
    u8 rec[SV_SZ_R];
} SvCall;
typedef struct {
    int n;
    SvCall c[SV_MAXCALL];
} SvLog;

static SvLog mlog, clog;
static SvLog *sv_hook_log;
static s32 sv_ret[3]; /* the answers of Sce_flag_test for 0x604, 0x605, 0x606 */
static u8 pat_ram[PS1_RAM_SIZE], keep_ram[PS1_RAM_SIZE], img[PS1_RAM_SIZE], alt[PS1_RAM_SIZE];
static u8 keep_scr[PS1_SCRATCH_SIZE];

typedef struct {
    u8 f05, f09, f0b;
    u32 f2c;
    s32 r604, r605, r606;
} In;

static u32 sv_rd32(const u8 *p) { u32 w; memcpy(&w, p, 4); return w; }
static void sv_wr32(u8 *p, u32 v) { memcpy(p, &v, 4); }

static void sv_log(SvLog *l, const u8 *ram, long long kind, long long a, long long b) {
    if (l->n < SV_MAXCALL) {
        SvCall *r = &l->c[l->n];

        memset(r, 0, sizeof *r);
        r->v[0] = kind;
        r->v[1] = a;
        r->v[2] = b;
        memcpy(r->rec, ram + SV_REC, SV_SZ_R);
    }
    l->n++;
}

static s32 sv_ret_of(u32 n) { return n == 0x604 ? sv_ret[0] : n == 0x605 ? sv_ret[1] : sv_ret[2]; }

static s32 sv_h_flag(u32 n) {
    sv_log(sv_hook_log, ps1ram, 1, n, 0);
    return sv_ret_of(n);
}

static void sv_h_sound(s16 id, void *pos) {
    const u8 *p = (const u8 *)pos;

    sv_log(sv_hook_log, ps1ram, 2, id, (p >= ps1ram && p < ps1ram + PS1_RAM_SIZE) ? (long long)(p - ps1ram) : -1);
}

static long long sv_h_gen(int kind, long long a, long long b, long long c) {
    (void)b;
    (void)c;
    if (kind != FTG_DA8C) { /* any other callee: a stop (the function calls none) */
        sv_log(sv_hook_log, ps1ram, -2, kind, 0);
        return 0;
    }
    sv_log(sv_hook_log, ps1ram, 3, a, 0);
    return 0;
}

/* the asm on the image `im`; flaw 0 is the asm, 1.. the model-only controls.
 * Byte +5 of 0, 1 or 2 picks the scene flag 0x605, 0x606 or 0x604: Sce_flag_test(flag); if it is 0, func_8001A050(0x11E, rec + 0x38); then func_8001DA8C(flag). Any other value: no call.
 * Then the word +0x2C = 0x10, byte +9 = 2, byte +0xB = 0x80. */
static void sv_model(u8 *im, SvLog *l, unsigned flaw) {
    u8 *r = im + SV_REC;
    u32 k = r[5];                                                     /* PS1-layout */
    u32 flag = 0, old2c;
    int hit = 1;

    if (flaw == 8)
        k &= 3;
    if (k == 0)
        flag = flaw == 1 ? 0x606 : 0x605;
    else if (k == 1)
        flag = flaw == 2 ? 0x605 : 0x606;
    else if (k == 2)
        flag = flaw == 3 ? 0x605 : 0x604;
    else
        hit = 0;
    if (flaw == 7 && !hit) {
        flag = 0x604;
        hit = 1;
    }
    if (hit) {
        s32 ret = sv_ret_of(flag);
        int play;

        sv_log(l, im, 1, flag, 0);
        play = flaw == 4 ? ret != 0 : flaw == 12 ? ret == 0 || ret > 1 : ret == 0;
        if (play)
            sv_log(l, im, 2, flaw == 5 ? 0x11F : 0x11E, SV_REC + (flaw == 6 ? 0x3A : 0x38));
        sv_log(l, im, 3, flag, 0);
    }
    old2c = sv_rd32(r + 0x2C /* PS1-layout */);
    sv_wr32(r + 0x2C /* PS1-layout */, flaw == 9 ? 0x11 : 0x10);
    r[9] = flaw == 10 ? 3 : 2;                                        /* PS1-layout */
    r[0xB] = flaw == 11 ? 0x7F : 0x80;                                /* PS1-layout */
    if (flaw == 13) /* only the low 16 bits stored */
        sv_wr32(r + 0x2C /* PS1-layout */, (old2c & 0xFFFF0000u) | 0x10);
}

static int logs_equal(const SvLog *a, const SvLog *b) {
    return a->n == b->n && memcmp(a->c, b->c, sizeof(SvCall) * (size_t)(b->n < SV_MAXCALL ? b->n : SV_MAXCALL)) == 0;
}

static int run_case(const char *what, u32 seed, const In *in, unsigned seen[SV_NFLAW + 2]) {
    int ok = 1;
    unsigned f;
    u32 k;

    memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
    for (k = 0; k < SV_SZ_R; k++)
        ps1ram[SV_REC + k] = (u8)((k * 29u + seed) >> 2);
    ps1ram[SV_REC + 5] = in->f05;   /* PS1-layout */
    ps1ram[SV_REC + 9] = in->f09;   /* PS1-layout */
    ps1ram[SV_REC + 0xB] = in->f0b; /* PS1-layout */
    sv_wr32(ps1ram + SV_REC + 0x2C /* PS1-layout */, in->f2c);
    sv_ret[0] = in->r604;
    sv_ret[1] = in->r605;
    sv_ret[2] = in->r606;
    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);

    memcpy(img, keep_ram, PS1_RAM_SIZE);
    mlog.n = 0;
    sv_hook_log = &mlog;
    sv_model(img, &mlog, 0);
    FT_CHECK(memcmp(ps1ram, keep_ram, PS1_RAM_SIZE) == 0);

    clog.n = 0;
    sv_hook_log = &clog;
    ft_hook_Sce_flag_test = sv_h_flag;
    ft_hook_func_8001A050 = sv_h_sound;
    ft_gen_hook = sv_h_gen;
    st13__func_80107340((StgRec *)(ps1ram + SV_REC));
    ft_gen_hook = NULL;
    ft_hook_func_8001A050 = NULL;
    ft_hook_Sce_flag_test = NULL;
    sv_hook_log = NULL;

    if (!logs_equal(&clog, &mlog)) {
        fprintf(stderr, "st13 func_80107340 (%s): the call log differs (%d calls, model %d)\n", what, clog.n, mlog.n);
        ok = 0;
    }
    if (memcmp(ps1ram, img, PS1_RAM_SIZE) != 0) {
        for (k = 0; k < PS1_RAM_SIZE; k++)
            if (ps1ram[k] != img[k]) {
                fprintf(stderr, "st13 func_80107340 (%s): first difference at ram 0x%X: got 0x%02X, want 0x%02X\n", what, k, ps1ram[k], img[k]);
                break;
            }
        ok = 0;
    }
    if (memcmp(keep_scr, g_scratch, PS1_SCRATCH_SIZE) != 0) {
        fprintf(stderr, "st13 func_80107340 (%s): a scratchpad store\n", what);
        ok = 0;
    }

    if (seen)
        for (f = 1; f <= SV_NFLAW; f++) {
            SvLog al;

            al.n = 0;
            memcpy(alt, keep_ram, PS1_RAM_SIZE);
            sv_hook_log = &al;
            sv_model(alt, &al, f);
            sv_hook_log = NULL;
            if (memcmp(alt, img, PS1_RAM_SIZE) != 0 || !logs_equal(&al, &mlog))
                seen[f]++;
        }
    return ok;
}

/* written by hand from the description above */
typedef struct {
    In in;
    int ncalls;      /* calls of the C */
    long long flag;  /* the scene flag tested and set (0 if none) */
    int sound;       /* the sound is played */
} Lit;

static const Lit lits[] = {
    /* A: byte 0, flag clear: test 0x605, sound, set 0x605 */
    {{0, 0x11, 0x22, 0x01234567u, 0, 0, 0}, 3, 0x605, 1},
    /* B: byte 0, flag set: no sound */
    {{0, 0x11, 0x22, 0x01234567u, 0, 1, 0}, 2, 0x605, 0},
    /* C: byte 1, flag clear: 0x606 */
    {{1, 0x33, 0x44, 0xFFFFFFFFu, 5, 5, 0}, 3, 0x606, 1},
    /* D: byte 1, flag set to a value other than 1: no sound */
    {{1, 0x33, 0x44, 0xFFFFFFFFu, 0, 0, 0x100}, 2, 0x606, 0},
    /* E: byte 2, flag clear: 0x604 */
    {{2, 0x55, 0x66, 0x7FFFFFFEu, 0, 1, 1}, 3, 0x604, 1},
    /* F: byte 2, flag set: no sound */
    {{2, 0x55, 0x66, 0x7FFFFFFEu, 2, 0, 0}, 2, 0x604, 0},
    /* G: byte 3 and byte 0xFF: no call at all */
    {{3, 0x77, 0x88, 0x0000FFFFu, 0, 0, 0}, 0, 0, 0},
    {{0xFF, 0x00, 0x00, 0x00000000u, 0, 0, 0}, 0, 0, 0},
};

static u32 rnd_next(u32 *s) {
    *s = *s * 1664525u + 1013904223u;
    return *s >> 8;
}

static s32 rnd_ret(u32 v) {
    static const s32 tab[] = {0, 0, 1, 2, 0x100, -1};

    return tab[v % 6u];
}

void functest_st13_func_80107340(void) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    u8 old_scr[PS1_SCRATCH_SIZE];
    unsigned i, f, seen[SV_NFLAW + 2] = {0};
    u32 s = 0x7340A5C3u;

    FT_CHECK(old_ram != NULL);
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(old_scr, g_scratch, PS1_SCRATCH_SIZE);
    for (s32 k = 0; k < PS1_RAM_SIZE; k++)
        pat_ram[k] = (u8)(((u32)k * 131u + 7u) >> 3);
    for (i = 0; i < sizeof lits / sizeof lits[0]; i++) {
        char name[32];
        const u8 *r = ps1ram + SV_REC;
        const Lit *L = &lits[i];

        snprintf(name, sizeof name, "row %u", i);
        FT_CHECK(run_case(name, 0x40u + i, &L->in, NULL));
        if (clog.n != L->ncalls || (L->ncalls != 0 && (clog.c[0].v[0] != 1 || clog.c[0].v[1] != L->flag || clog.c[L->ncalls - 1].v[0] != 3 || clog.c[L->ncalls - 1].v[1] != L->flag))
            || (L->sound && (clog.c[1].v[0] != 2 || clog.c[1].v[1] != 0x11E || clog.c[1].v[2] != (long long)SV_REC + 0x38)) /* PS1-layout */
            || sv_rd32(r + 0x2C) != 0x10 || r[9] != 2 || r[0xB] != 0x80) { /* PS1-layout */
            fprintf(stderr, "st13 func_80107340 (%s): by construction: %d calls, want %d\n", name, clog.n, L->ncalls);
            FT_CHECK(0);
        }
    }
    for (i = 0; i < 4000; i++) {
        char name[32];
        In in;

#define NEXT() rnd_next(&s)
        in.f05 = NEXT() % 2u == 0 ? (u8)(NEXT() % 5u) : (u8)NEXT();
        in.f09 = (u8)NEXT();
        in.f0b = (u8)NEXT();
        in.f2c = NEXT() * 2654435761u;
        in.r604 = rnd_ret(NEXT());
        in.r605 = rnd_ret(NEXT());
        in.r606 = rnd_ret(NEXT());
        snprintf(name, sizeof name, "random %u", i);
        FT_CHECK(run_case(name, (u32)NEXT(), &in, seen));
#undef NEXT
    }
    for (f = 1; f <= SV_NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "st13 func_80107340: the model-only control %u differs from the asm on %u cases\n", f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, old_scr, PS1_SCRATCH_SIZE);
    free(old_ram);
}
