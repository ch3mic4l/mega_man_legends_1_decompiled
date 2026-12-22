/* DATA-OK: test fixtures, not game data. The hex literals are record offsets and values derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `Stg_start_hit_knockback` of the st13 overlay (src/ovl/st13/stage_entry_and_ruins_foes.c; the C symbol of the PC build is st13__Stg_start_hit_knockback): an actor record's turn to its bearing and the move step.
 * The asm, in order, s0 = the record:
 *   - byte +9 == 6, or (word +0xF8) & 0x38000000 == 0: nothing happens;
 *   - halfword +0x108 = 0; facing = Bearing_turn_quadrant(rec + 0x14, rec + 0x100, (s16) +0x56, 0); halfword +0x56 = (facing & 0xFFFF0000) ? (facing + 0x800) & 0xFFF : facing;
 *   - halfwords +0x46 = -0x300, +0x44 = 0x80, +0x4E = 0x80, +0xD4 = 8; byte +0x74 = 1;
 *   - Actor_move_by_heading(rec, (s16) +0x44, (s16) +0x46, (s16) +0x48); byte +9 = 6; byte +0xA = 0; halfword +0x46 = (u16) +0x46 + (u16) +0x4E.
 * Both callees are recording wraps.h hooks (ft_hook_Bearing_turn_quadrant, ft_hook_Actor_move_by_heading); NULL outside a test.
 *
 * Expectations. (1) `model()` on an image of ps1ram; the C's call log and the whole of ps1ram (and the scratchpad) must equal the model's.
 * (2) By construction (independent of the model): literal rows with a forced turn result.
 * Model-only controls (each must differ from the asm model on at least three cases): see model() flaws 1..NFLAW. */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "ovl/stgrec.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void st13__Stg_start_hit_knockback(StgRec *rec);

#define REC 0x001F0000u /* the record */
#define SZ_R 0x400u
#define NFLAW 27
#define MAXCALL 4

typedef struct {
    long long v[5]; /* kind (1 turn, 2 move), then the four arguments */
    u8 rec[SZ_R];
} Call;
typedef struct {
    int n;
    Call c[MAXCALL];
} Log;

static Log mlog, clog;
static Log *hook_log;
static int force_on;
static s32 force_val;
static u8 pat_ram[PS1_RAM_SIZE], keep_ram[PS1_RAM_SIZE], img[PS1_RAM_SIZE], alt[PS1_RAM_SIZE];
static u8 keep_scr[PS1_SCRATCH_SIZE];

static u32 rd16(const u8 *p) { u16 h; memcpy(&h, p, 2); return h; }
static void wr16(u8 *p, u32 v) { u16 h = (u16)v; memcpy(p, &h, 2); }
static u32 rd32(const u8 *p) { u32 w; memcpy(&w, p, 4); return w; }

static u32 hoff(const void *p) {
    const u8 *b = (const u8 *)p;

    return (b >= ps1ram && b < ps1ram + PS1_RAM_SIZE) ? (u32)(b - ps1ram) : 0xFFFFFFFFu;
}

static void log_call(Log *l, const u8 *ram, long long kind, long long a, long long b, long long c, long long d) {
    if (l->n < MAXCALL) {
        Call *r = &l->c[l->n];

        memset(r, 0, sizeof *r);
        r->v[0] = kind;
        r->v[1] = a;
        r->v[2] = b;
        r->v[3] = c;
        r->v[4] = d;
        memcpy(r->rec, ram + REC, SZ_R);
    }
    l->n++;
}

/* the turn's result: a fixed function of its angle argument, in four classes so that both branches and the 0xFFF mask matter:
 * 0..0xFFF, negative, 0x1000..0xFFFF (no high bits, above the mask), and 0x10000 and up */
static s32 turn_ret(s32 angle, s32 flag) {
    u32 h = ((u32)angle & 0xFFFFu) * 40503u ^ ((u32)flag * 2531u);

    if (force_on)
        return force_val;
    switch ((h >> 13) & 3u) {
    case 0: return (s32)(h % 0x1000u);
    case 1: return -(s32)(h % 0xC00u) - 1;
    case 2: return (s32)(0x1000u + h % 0xF000u);
    default: return (s32)((((h >> 7) % 0x7Fu) + 1u) << 16 | (h % 0x1000u));
    }
}

static s32 h_turn(void *pos, u8 *sub, s16 angle, s32 flag) {
    log_call(hook_log, ps1ram, 1, hoff(pos), hoff(sub), angle, flag);
    return turn_ret(angle, flag);
}

static void h_move(u8 *rec, s32 a, s32 b, s32 c) {
    log_call(hook_log, ps1ram, 2, hoff(rec), a, b, c);
}

/* the asm on the image `im`; flaw 0 is the asm, 1.. the model-only controls */
static void model(u8 *im, Log *l, unsigned flaw) {
    u8 *r = im + REC;
    s32 facing, base;
    u32 mask = flaw == 2 ? 0x30000000u : flaw == 3 ? 0x78000000u : 0x38000000u;
    int skip;

    skip = flaw == 1 ? (r[9] != 6) : (r[9] == 6); /* PS1-layout */
    if (skip || (rd32(r + 0xF8) & mask) == 0) /* PS1-layout */
        return;
    if (flaw != 4 && flaw != 5)
        wr16(r + 0x108, 0); /* PS1-layout */
    base = (s16)rd16(r + 0x56); /* PS1-layout */
    log_call(l, im, 1, flaw == 6 ? REC + 0x10 : REC + 0x14, flaw == 7 ? REC + 0xFC : REC + 0x100, flaw == 8 ? (long long)(u16)base : base, flaw == 9 ? 1 : 0);
    facing = turn_ret(flaw == 8 ? (u16)base : base, flaw == 9 ? 1 : 0);
    if (flaw == 10 ? ((u32)facing & 0xFFFF8000u) : flaw == 27 ? (facing > 0xFFFF) : ((u32)facing & 0xFFFF0000u))
        wr16(r + 0x56, (u32)(facing + (flaw == 11 ? 0x400 : 0x800)) & (flaw == 12 ? 0x7FFu : 0xFFFu)); /* PS1-layout */
    else
        wr16(r + 0x56, flaw == 13 ? ((u32)facing & 0xFFFu) : (u32)facing); /* PS1-layout */
    wr16(r + 0x46, flaw == 15 ? (u32)-0x200 : (u32)-0x300);                   /* PS1-layout */
    wr16(r + 0x44, flaw == 14 ? 0x100u : 0x80u);                              /* PS1-layout */
    wr16(r + 0x4E, flaw == 16 ? 0x100u : 0x80u);                              /* PS1-layout */
    if (flaw != 25)
        wr16(r + 0xD4, flaw == 17 ? 4u : 8u);                                 /* PS1-layout */
    if (flaw != 26)
        r[0x74] = flaw == 18 ? 0 : 1;                                         /* PS1-layout */
    if (flaw == 4)
        wr16(r + 0x108, 0); /* PS1-layout */
    log_call(l, im, 2, REC, (s16)rd16(r + 0x44 /* PS1-layout */), flaw == 19 ? (long long)(u16)rd16(r + 0x46 /* PS1-layout */) : (s16)rd16(r + 0x46 /* PS1-layout */), flaw == 20 ? (long long)(u16)rd16(r + 0x48 /* PS1-layout */) : (s16)rd16(r + 0x48 /* PS1-layout */));
    if (flaw == 5)
        wr16(r + 0x108, 0); /* PS1-layout */
    if (flaw == 25)
        wr16(r + 0xD4, 8); /* PS1-layout */
    if (flaw == 26)
        r[0x74] = 1; /* PS1-layout */
    r[9] = flaw == 21 ? 5 : 6; /* PS1-layout */
    if (flaw != 22)
        r[0xA] = 0; /* PS1-layout */
    if (flaw == 24)
        wr16(r + 0x46 /* PS1-layout */, rd16(r + 0x46 /* PS1-layout */) - rd16(r + 0x4E /* PS1-layout */));
    else if (flaw != 23)
        wr16(r + 0x46 /* PS1-layout */, rd16(r + 0x46 /* PS1-layout */) + rd16(r + 0x4E /* PS1-layout */));
}

typedef struct {
    u8 f09;
    u32 fF8;
    u16 f56, f48, f46, f4E, f108, fD4;
} In;

static int logs_equal(const Log *a, const Log *b) {
    return a->n == b->n && memcmp(a->c, b->c, sizeof(Call) * (size_t)(b->n < MAXCALL ? b->n : MAXCALL)) == 0;
}

static int run_case(const char *what, u32 seed, const In *in, unsigned seen[NFLAW + 2]) {
    int ok = 1;
    unsigned f;
    u32 k;

    memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
    for (k = 0; k < SZ_R; k++)
        ps1ram[REC + k] = (u8)((k * 29u + seed) >> 2);
    ps1ram[REC + 9] = in->f09;      /* PS1-layout */
    memcpy(ps1ram + REC + 0xF8, &in->fF8, 4); /* PS1-layout */
    wr16(ps1ram + REC + 0x56, in->f56);   /* PS1-layout */
    wr16(ps1ram + REC + 0x48, in->f48);   /* PS1-layout */
    wr16(ps1ram + REC + 0x46, in->f46);   /* PS1-layout */
    wr16(ps1ram + REC + 0x4E, in->f4E);   /* PS1-layout */
    wr16(ps1ram + REC + 0x108, in->f108); /* PS1-layout */
    wr16(ps1ram + REC + 0xD4, in->fD4);   /* PS1-layout */
    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);

    memcpy(img, keep_ram, PS1_RAM_SIZE);
    mlog.n = 0;
    model(img, &mlog, 0);
    FT_CHECK(memcmp(ps1ram, keep_ram, PS1_RAM_SIZE) == 0);

    clog.n = 0;
    hook_log = &clog;
    ft_hook_Bearing_turn_quadrant = h_turn;
    ft_hook_Actor_move_by_heading = h_move;
    st13__Stg_start_hit_knockback((StgRec *)(ps1ram + REC));
    ft_hook_Bearing_turn_quadrant = NULL;
    ft_hook_Actor_move_by_heading = NULL;
    hook_log = NULL;

    if (!logs_equal(&clog, &mlog)) {
        fprintf(stderr, "st13 Stg_start_hit_knockback (%s): the call log differs (%d calls, model %d)\n", what, clog.n, mlog.n);
        ok = 0;
    }
    if (memcmp(ps1ram, img, PS1_RAM_SIZE) != 0) {
        for (k = 0; k < PS1_RAM_SIZE; k++)
            if (ps1ram[k] != img[k]) {
                fprintf(stderr, "st13 Stg_start_hit_knockback (%s): first difference at ram 0x%X: got 0x%02X, want 0x%02X\n", what, k, ps1ram[k], img[k]);
                break;
            }
        ok = 0;
    }
    if (memcmp(keep_scr, g_scratch, PS1_SCRATCH_SIZE) != 0) {
        fprintf(stderr, "st13 Stg_start_hit_knockback (%s): a scratchpad store\n", what);
        ok = 0;
    }

    if (seen)
        for (f = 1; f <= NFLAW; f++) {
            Log al;

            al.n = 0;
            memcpy(alt, keep_ram, PS1_RAM_SIZE);
            model(alt, &al, f);
            if (memcmp(alt, img, PS1_RAM_SIZE) != 0 || !logs_equal(&al, &mlog))
                seen[f]++;
        }
    return ok;
}

/* written by hand from the description above; the turn result is forced */
typedef struct {
    In in;
    s32 ret;
    int calls;
    u16 o56, o46, o44, o4E, oD4, o108;
    u8 o09, o0A, o74;
} Lit;

static const Lit lits[] = {
    /* A: the state byte is already 6: nothing happens (no call, no store) */
    {{6, 0x38000000u, 0x0111, 0x0222, 0x0333, 0x0444, 0x0555, 0x0666}, 0, 0, 0x0111, 0x0333, 0xFFFF, 0xFFFF, 0x0666, 0x0555, 6, 0xFF, 0xFF},
    /* B: the flag word has none of the bits 0x38000000: nothing happens */
    {{0, 0xC7FFFFFFu, 0x0111, 0x0222, 0x0333, 0x0444, 0x0555, 0x0666}, 0, 0, 0x0111, 0x0333, 0xFFFF, 0xFFFF, 0x0666, 0x0555, 0, 0xFF, 0xFF},
    /* C: one bit (0x08000000) is enough; result 0x123 (no high bits): +0x56 = 0x123; +0x46 = -0x300 + 0x80 = 0xFD80 */
    {{0, 0x08000000u, 0x0111, 0x0222, 0x0333, 0x0444, 0x0555, 0x0666}, 0x123, 2, 0x0123, 0xFD80, 0x80, 0x80, 8, 0, 6, 0, 1},
    /* D: result -1 (high bits): (−1 + 0x800) & 0xFFF = 0x7FF */
    {{0, 0x10000000u, 0x0111, 0x0222, 0x0333, 0x0444, 0x0555, 0x0666}, -1, 2, 0x07FF, 0xFD80, 0x80, 0x80, 8, 0, 6, 0, 1},
    /* E: result 0x10000: (0x10000 + 0x800) & 0xFFF = 0x800 */
    {{0, 0x20000000u, 0x0111, 0x0222, 0x0333, 0x0444, 0x0555, 0x0666}, 0x10000, 2, 0x0800, 0xFD80, 0x80, 0x80, 8, 0, 6, 0, 1},
    /* F: result 0x1234 (above the mask, no high bits): stored as is */
    {{5, 0x38000000u, 0x0111, 0x0222, 0x0333, 0x0444, 0x0555, 0x0666}, 0x1234, 2, 0x1234, 0xFD80, 0x80, 0x80, 8, 0, 6, 0, 1},
    /* G: result 0xFFFF0000 + 0x0F00 = -0xF100: (−0xF100 + 0x800) & 0xFFF = 0x700 (a high bits value that is not -1) */
    {{0, 0x38000000u, 0x0111, 0x0222, 0x0333, 0x0444, 0x0555, 0x0666}, -0xF100, 2, 0x0700, 0xFD80, 0x80, 0x80, 8, 0, 6, 0, 1},
};

static u32 rnd_next(u32 *s) {
    *s = *s * 1664525u + 1013904223u;
    return *s >> 8;
}

void functest_st13_Stg_start_hit_knockback(void) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    u8 old_scr[PS1_SCRATCH_SIZE];
    unsigned i, f, seen[NFLAW + 2] = {0};
    u32 s = 0x2C71E5B3u;

    FT_CHECK(old_ram != NULL);
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(old_scr, g_scratch, PS1_SCRATCH_SIZE);
    for (s32 k = 0; k < PS1_RAM_SIZE; k++)
        pat_ram[k] = (u8)(((u32)k * 131u + 7u) >> 3);
    for (i = 0; i < sizeof lits / sizeof lits[0]; i++) {
        char name[32];
        const u8 *r = ps1ram + REC;
        const Lit *L = &lits[i];
        u32 w44, w4E;
        u8 w0A, w74;

        snprintf(name, sizeof name, "row %u", i);
        force_on = 1;
        force_val = L->ret;
        FT_CHECK(run_case(name, 0x40u + i, &L->in, NULL));
        force_on = 0;
        /* 0xFFFF / 0xFF: the no-op rows leave these untouched, so they keep the filler byte pattern */
        w44 = L->o44 == 0xFFFFu ? rd16(keep_ram + REC + 0x44) : L->o44; /* PS1-layout */
        w4E = L->o4E == 0xFFFFu ? rd16(keep_ram + REC + 0x4E) : L->o4E; /* PS1-layout */
        w0A = L->o0A == 0xFFu ? keep_ram[REC + 0xA] : L->o0A;           /* PS1-layout */
        w74 = L->o74 == 0xFFu ? keep_ram[REC + 0x74] : L->o74;          /* PS1-layout */
        if (clog.n != L->calls || rd16(r + 0x56) != L->o56 || rd16(r + 0x46) != L->o46 || rd16(r + 0x44) != w44 || rd16(r + 0x4E) != w4E || rd16(r + 0xD4) != L->oD4 || /* PS1-layout */
            rd16(r + 0x108) != L->o108 || r[9] != L->o09 || r[0xA] != w0A || r[0x74] != w74) {                                                                         /* PS1-layout */
            fprintf(stderr, "st13 Stg_start_hit_knockback (%s): by construction: calls %d/%d, +56 %04X/%04X, +46 %04X/%04X, +D4 %04X/%04X, +9 %02X/%02X (got/want)\n", name, clog.n, L->calls,
                    rd16(r + 0x56 /* PS1-layout */), L->o56, rd16(r + 0x46 /* PS1-layout */), L->o46, rd16(r + 0xD4 /* PS1-layout */), L->oD4, r[9] /* PS1-layout */, L->o09);
            FT_CHECK(0);
        }
    }
    for (i = 0; i < 4000; i++) {
        char name[32];
        In in;
        u32 w32;

#define NEXT() rnd_next(&s)
        in.f09 = NEXT() % 4u == 0 ? 6 : (u8)NEXT();
        w32 = NEXT() << 8;
        w32 ^= NEXT();
        in.fF8 = NEXT() % 6u == 0 ? (w32 & 0xC7FFFFFFu) : (NEXT() % 3u == 0 ? (0x08000000u << (NEXT() % 3u)) | (w32 & 0xC7FFFFFFu) : w32);
        in.f56 = (u16)NEXT();
        in.f48 = (u16)NEXT();
        in.f46 = (u16)NEXT();
        in.f4E = (u16)NEXT();
        in.f108 = (u16)NEXT();
        in.fD4 = (u16)NEXT();
        snprintf(name, sizeof name, "random %u", i);
        FT_CHECK(run_case(name, (u32)NEXT(), &in, seen));
#undef NEXT
    }
    for (f = 1; f <= NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "st13 Stg_start_hit_knockback: the model-only control %u differs from the asm on %u cases\n", f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, old_scr, PS1_SCRATCH_SIZE);
    free(old_ram);
}
