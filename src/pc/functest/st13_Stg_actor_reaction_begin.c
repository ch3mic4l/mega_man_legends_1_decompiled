/* DATA-OK: test fixtures, not game data. The hex literals are record offsets and values derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `Stg_actor_reaction_begin` of the st13 overlay (src/ovl/st13/objects_and_actors.c; the C symbol of the PC build is st13__Stg_actor_reaction_begin): an actor record's switch to animation 0xD or 0xE.
 * The asm model is ec_model() below. Its one callee, Actor_anim_select_yaw_pose (the animation start), is the recording generic hook of wraps.h (ft_gen_hook, FTG_22A8) that logs the record as it stands at the call.
 *
 * Expectations. (1) `ec_model()` on an image of ps1ram; the C's call log and the whole of ps1ram (and the scratchpad) must equal the model's.
 * (2) By construction (independent of the model): literal rows of both branches.
 * Model-only controls (each must differ from the asm model on at least three cases): see ec_model() flaws 1..12. */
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

void st13__Stg_actor_reaction_begin(StgRec *rec);

#define EC_REC 0x001F0000u /* the record */
#define EC_SZ_R 0x400u
#define EC_MAXCALL 4
#define EC_NFLAW 12

typedef struct {
    long long v[3]; /* record offset, animation number, third argument */
    u8 rec[EC_SZ_R];
} EcCall;
typedef struct {
    int n;
    EcCall c[EC_MAXCALL];
} EcLog;

static EcLog mlog, clog;
static EcLog *ec_hook_log;
static u8 pat_ram[PS1_RAM_SIZE], keep_ram[PS1_RAM_SIZE], img[PS1_RAM_SIZE], alt[PS1_RAM_SIZE];
static u8 keep_scr[PS1_SCRATCH_SIZE];

typedef struct {
    u16 f1da, f56, f380;
    u8 f0e, fac, f0a, f387, f64, f65, f66;
} In;

static u32 ec_rd16(const u8 *p) { u16 h; memcpy(&h, p, 2); return h; }
static void ec_wr16(u8 *p, u32 v) { u16 h = (u16)v; memcpy(p, &h, 2); }

static void ec_log(EcLog *l, const u8 *ram, long long off, long long anim, long long a2) {
    if (l->n < EC_MAXCALL) {
        EcCall *r = &l->c[l->n];

        memset(r, 0, sizeof *r);
        r->v[0] = off;
        r->v[1] = anim;
        r->v[2] = a2;
        memcpy(r->rec, ram + EC_REC, EC_SZ_R);
    }
    l->n++;
}

static long long ec_h_gen(int kind, long long a, long long b, long long c) {
    const u8 *p = (const u8 *)(intptr_t)a;

    if (kind != FTG_22A8) { /* any other callee: a stop (the function calls none) */
        ec_log(ec_hook_log, ps1ram, -2, kind, 0);
        return 0;
    }
    ec_log(ec_hook_log, ps1ram, (p >= ps1ram && p < ps1ram + PS1_RAM_SIZE) ? (long long)(p - ps1ram) : -1, b, c);
    return 0;
}

/* the asm on the image `im`; flaw 0 is the asm, 1.. the model-only controls.
 * If bit 0 of the halfword +0x1DA is set: byte +0xAC = 0xD, Actor_anim_select_yaw_pose(rec, 0xD, 0), byte +0xE = 0; else +0xAC = 0xE, Actor_anim_select_yaw_pose(rec, 0xE, 0), +0xE = 1.
 * Then (+0x380 halfword) = (+0x56 halfword), byte +0xA = 1, byte +0x387 = 1, bytes +0x64, +0x65, +0x66 = 0x10. */
static void ec_model(u8 *im, EcLog *l, unsigned flaw) {
    u8 *r = im + EC_REC;
    int set = flaw == 1 ? (ec_rd16(r + 0x1DA) & 2) != 0 : flaw == 2 ? ec_rd16(r + 0x1DA) != 0 : flaw == 3 ? (r[0x1DB] & 1) != 0 : (ec_rd16(r + 0x1DA) & 1) != 0; /* PS1-layout */

    if (flaw == 4)
        set = !set;
    if (set) {
        r[0xAC] = 0xD; /* PS1-layout */
        if (flaw == 5)
            r[0xAC] = 0xE; /* PS1-layout */
        ec_log(l, im, EC_REC, flaw == 6 ? 0xE : 0xD, flaw == 7 ? 1 : 0);
        r[0xE] = flaw == 8 ? 1 : 0; /* PS1-layout */
    } else {
        r[0xAC] = 0xE; /* PS1-layout */
        ec_log(l, im, EC_REC, 0xE, 0);
        r[0xE] = 1; /* PS1-layout */
    }
    ec_wr16(r + 0x380 /* PS1-layout */, flaw == 9 ? ec_rd16(r + 0x54 /* PS1-layout */) : ec_rd16(r + 0x56 /* PS1-layout */));
    r[0xA] = 1;                                                            /* PS1-layout */
    r[0x387] = flaw == 10 ? 0 : 1;                                          /* PS1-layout */
    r[0x64] = 0x10;                                                         /* PS1-layout */
    r[0x65] = flaw == 11 ? 0 : 0x10;                                        /* PS1-layout */
    r[0x66] = flaw == 12 ? 0x20 : 0x10;                                     /* PS1-layout */
}

static int logs_equal(const EcLog *a, const EcLog *b) {
    return a->n == b->n && memcmp(a->c, b->c, sizeof(EcCall) * (size_t)(b->n < EC_MAXCALL ? b->n : EC_MAXCALL)) == 0;
}

static int run_case(const char *what, u32 seed, const In *in, unsigned seen[EC_NFLAW + 2]) {
    int ok = 1;
    unsigned f;
    u32 k;

    memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
    for (k = 0; k < EC_SZ_R; k++)
        ps1ram[EC_REC + k] = (u8)((k * 29u + seed) >> 2);
    ec_wr16(ps1ram + EC_REC + 0x1DA, in->f1da); /* PS1-layout */
    ec_wr16(ps1ram + EC_REC + 0x56, in->f56);   /* PS1-layout */
    ec_wr16(ps1ram + EC_REC + 0x380, in->f380); /* PS1-layout */
    ps1ram[EC_REC + 0xE] = in->f0e;             /* PS1-layout */
    ps1ram[EC_REC + 0xAC] = in->fac;            /* PS1-layout */
    ps1ram[EC_REC + 0xA] = in->f0a;             /* PS1-layout */
    ps1ram[EC_REC + 0x387] = in->f387;          /* PS1-layout */
    ps1ram[EC_REC + 0x64] = in->f64;            /* PS1-layout */
    ps1ram[EC_REC + 0x65] = in->f65;            /* PS1-layout */
    ps1ram[EC_REC + 0x66] = in->f66;            /* PS1-layout */
    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);

    memcpy(img, keep_ram, PS1_RAM_SIZE);
    mlog.n = 0;
    ec_model(img, &mlog, 0);
    FT_CHECK(memcmp(ps1ram, keep_ram, PS1_RAM_SIZE) == 0);

    clog.n = 0;
    ec_hook_log = &clog;
    ft_gen_hook = ec_h_gen;
    st13__Stg_actor_reaction_begin((StgRec *)(ps1ram + EC_REC));
    ft_gen_hook = NULL;
    ec_hook_log = NULL;

    if (!logs_equal(&clog, &mlog)) {
        fprintf(stderr, "st13 Stg_actor_reaction_begin (%s): the call log differs (%d calls, model %d)\n", what, clog.n, mlog.n);
        ok = 0;
    }
    if (memcmp(ps1ram, img, PS1_RAM_SIZE) != 0) {
        for (k = 0; k < PS1_RAM_SIZE; k++)
            if (ps1ram[k] != img[k]) {
                fprintf(stderr, "st13 Stg_actor_reaction_begin (%s): first difference at ram 0x%X: got 0x%02X, want 0x%02X\n", what, k, ps1ram[k], img[k]);
                break;
            }
        ok = 0;
    }
    if (memcmp(keep_scr, g_scratch, PS1_SCRATCH_SIZE) != 0) {
        fprintf(stderr, "st13 Stg_actor_reaction_begin (%s): a scratchpad store\n", what);
        ok = 0;
    }

    if (seen)
        for (f = 1; f <= EC_NFLAW; f++) {
            EcLog al;

            al.n = 0;
            memcpy(alt, keep_ram, PS1_RAM_SIZE);
            ec_model(alt, &al, f);
            if (memcmp(alt, img, PS1_RAM_SIZE) != 0 || !logs_equal(&al, &mlog))
                seen[f]++;
        }
    return ok;
}

/* written by hand from the description above */
typedef struct {
    In in;
    int anim;       /* 0xD or 0xE: the one call's animation number */
    u8 oAC, o0E;
    u16 o380;
} Lit;

static const Lit lits[] = {
    /* A: bit 0 set (0x0001): animation 0xD, +0xE = 0, +0x380 = +0x56 */
    {{0x0001, 0x1234, 0x0000, 0x55, 0x66, 0x77, 0x88, 1, 2, 3}, 0xD, 0xD, 0, 0x1234},
    /* B: bit 0 clear (0x0000): animation 0xE, +0xE = 1 */
    {{0x0000, 0xBEEF, 0x0001, 0x55, 0x66, 0x77, 0x88, 1, 2, 3}, 0xE, 0xE, 1, 0xBEEF},
    /* C: only bit 1 set (0x0002): bit 0 is clear, so animation 0xE */
    {{0x0002, 0x0102, 0xFFFF, 0x00, 0x00, 0x00, 0x00, 0, 0, 0}, 0xE, 0xE, 1, 0x0102},
    /* D: only a high bit set (0x8000), the odd bit clear: animation 0xE */
    {{0x8000, 0x8001, 0x0000, 0x01, 0x01, 0x01, 0x01, 0, 0, 0}, 0xE, 0xE, 1, 0x8001},
    /* E: 0xFFFF: bit 0 set, animation 0xD */
    {{0xFFFF, 0x7FFF, 0x1234, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF}, 0xD, 0xD, 0, 0x7FFF},
    /* F: 0x0100: the low byte is clear: animation 0xE (a byte test of the high byte would take 0xD) */
    {{0x0100, 0xAAAA, 0x5555, 0x00, 0x00, 0x00, 0x00, 0, 0, 0}, 0xE, 0xE, 1, 0xAAAA},
};

static u32 rnd_next(u32 *s) {
    *s = *s * 1664525u + 1013904223u;
    return *s >> 8;
}

void functest_st13_Stg_actor_reaction_begin(void) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    u8 old_scr[PS1_SCRATCH_SIZE];
    unsigned i, f, seen[EC_NFLAW + 2] = {0};
    u32 s = 0x2C98E1B5u;

    FT_CHECK(old_ram != NULL);
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(old_scr, g_scratch, PS1_SCRATCH_SIZE);
    for (s32 k = 0; k < PS1_RAM_SIZE; k++)
        pat_ram[k] = (u8)(((u32)k * 131u + 7u) >> 3);
    for (i = 0; i < sizeof lits / sizeof lits[0]; i++) {
        char name[32];
        const u8 *r = ps1ram + EC_REC;
        const Lit *L = &lits[i];

        snprintf(name, sizeof name, "row %u", i);
        FT_CHECK(run_case(name, 0x40u + i, &L->in, NULL));
        if (clog.n != 1 || clog.c[0].v[0] != (long long)EC_REC || clog.c[0].v[1] != L->anim || clog.c[0].v[2] != 0 || r[0xAC] != L->oAC || r[0xE] != L->o0E /* PS1-layout */
            || ec_rd16(r + 0x380) != L->o380 || r[0xA] != 1 || r[0x387] != 1 || r[0x64] != 0x10 || r[0x65] != 0x10 || r[0x66] != 0x10 /* PS1-layout */
            || clog.c[0].rec[0xAC] != L->oAC) { /* the animation byte is stored before the call */
            fprintf(stderr, "st13 Stg_actor_reaction_begin (%s): by construction: %d calls, anim %lld/%d, +AC %02X/%02X, +E %02X/%02X, +380 %04X/%04X\n", name, clog.n, clog.c[0].v[1], L->anim,
                    r[0xAC] /* PS1-layout */, L->oAC, r[0xE] /* PS1-layout */, L->o0E, ec_rd16(r + 0x380 /* PS1-layout */), L->o380);
            FT_CHECK(0);
        }
    }
    for (i = 0; i < 4000; i++) {
        char name[32];
        In in;

#define NEXT() rnd_next(&s)
        in.f1da = NEXT() % 3u == 0 ? (u16)(1u << (NEXT() % 16u)) : (u16)NEXT();
        in.f56 = (u16)NEXT();
        in.f380 = (u16)NEXT();
        in.f0e = (u8)NEXT();
        in.fac = (u8)NEXT();
        in.f0a = (u8)NEXT();
        in.f387 = (u8)NEXT();
        in.f64 = (u8)NEXT();
        in.f65 = (u8)NEXT();
        in.f66 = (u8)NEXT();
        snprintf(name, sizeof name, "random %u", i);
        FT_CHECK(run_case(name, (u32)NEXT(), &in, seen));
#undef NEXT
    }
    for (f = 1; f <= EC_NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "st13 Stg_actor_reaction_begin: the model-only control %u differs from the asm on %u cases\n", f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, old_scr, PS1_SCRATCH_SIZE);
    free(old_ram);
}
