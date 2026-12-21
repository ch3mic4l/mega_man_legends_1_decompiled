/* DATA-OK: test fixtures, not game data. The hex literals are record offsets and values derived by hand from the asm. */
/* Equivalence test of the `Stg_actor_fade_step` of the st14 overlay (src/ovl/st14/interactive_and_patrol_actors.c; the C symbol of the PC build is st14__Stg_actor_fade_step): a colour-fade step of an actor record.
 * The asm (200 bytes), in order, s0 = the record:
 *   - byte 0xAC = 5; Actor_anim_select_yaw_pose(rec, 5, 0); byte 0xA = 6;
 *   - the bytes b0, b1, b2 at +0x64, +0x65, +0x66 are read (unsigned); halfword 0x15E = (b0 & 0x1F) | ((b1 & 0x1F) << 5) | ((b2 & 0x1F) << 10); the halfword is read back and or-ed with 0xFFFF8000
 *     (bit 15 set); byte 0x66 = b2 + 1; the signed byte at 0x66 is compared with 0x10 (slti); the or-ed halfword is stored to 0x15E in the delay slot of the branch;
 *   - signed byte at 0x66 >= 0x10: halfword 0x15E = (or-ed halfword) & 0x7FFF; byte 0x66 = 0x10; when the signed byte at 0x64 is not 0x10: byte 0x64 = it + 4, byte 0x65 = b1 + 4.
 *
 * Expectations. (1) `model()`: the asm above in its order on an image of ps1ram, Actor_anim_select_yaw_pose as a **recording double** (wraps.h: the generic hook `ft_gen_hook`; a test double of pc_functest
 * only): one log record per call (arguments as RAM offsets, a snapshot of the record at the call), the double changes nothing. The C's call log and the whole of ps1ram must equal the model's.
 * (2) By construction (independent of the model): literal rows of the three bytes and the result (f15E, the three bytes). Model-only controls (each must differ from the asm model on at least
 * three cases): the shift 4 for b1, bit 15 not set, bit 15 not cleared, the packed colour taken from the incremented byte, the test ">= 0x11", the test unsigned, byte 0x66 not held at 0x10,
 * +0x65 not stepped, +0x64 stepped by 5, the 0x10 test on +0x64 inverted, state 7, fAC 4, the call's third argument 1, the state stored before the call (visible in its snapshot), the mask 0x3F. */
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

void st14__Stg_actor_fade_step(StgRec *rec);

#define REC 0x001F0000u /* the record */
#define SZ_R 0x400u
#define NFLAW 14
#define MAXCALL 4

typedef struct {
    int kind;
    long long v[3];
    u8 rec[SZ_R];
} Call;
typedef struct {
    int n;
    Call c[MAXCALL];
} Log;

static Log mlog, clog;
static u8 pat_ram[PS1_RAM_SIZE], keep_ram[PS1_RAM_SIZE], img[PS1_RAM_SIZE], alt[PS1_RAM_SIZE];
static u8 keep_scr[PS1_SCRATCH_SIZE];

static u32 rd16(const u8 *p) { u16 h; memcpy(&h, p, 2); return h; }
static void wr16(u8 *p, u32 v) { u16 h = (u16)v; memcpy(p, &h, 2); }

static u32 hoff(const void *p) {
    const u8 *b = (const u8 *)p;

    if (b == NULL)
        return 0;
    return (b >= ps1ram && b < ps1ram + PS1_RAM_SIZE) ? (u32)(b - ps1ram) : 0xFFFFFFFFu;
}

static void log_call(Log *l, const u8 *ram, long long a, long long b, long long c) {
    if (l->n < MAXCALL) {
        Call *r = &l->c[l->n];

        memset(r, 0, sizeof *r);
        r->kind = FTG_22A8;
        r->v[0] = a;
        r->v[1] = b;
        r->v[2] = c;
        memcpy(r->rec, ram + REC, SZ_R);
    }
    l->n++;
}

/* the C's callee: the pointer argument becomes a RAM offset */
static long long gen(int kind, long long a, long long b, long long c) {
    if (kind == FTG_22A8)
        log_call(&clog, ps1ram, hoff((const void *)(intptr_t)a), b, c);
    else
        log_call(&clog, ps1ram, -kind, a, b);
    return 0;
}

/* the asm on the image `im`; flaw 0 is the asm, 1.. the model-only controls */
static void model(u8 *im, Log *l, unsigned flaw) {
    u8 *r = im + REC;
    u32 b0, b1, b2, v1, packed, nb2;

    /* PS1-layout: the record's offsets 0xA, 0xAC, 0x64..0x66 and 0x15E, as in the asm above */
    if (flaw == 13)
        r[0xA] = 6;
    r[0xAC] = flaw == 12 ? 4 : 5;
    log_call(l, im, REC, 5, flaw == 11 ? 1 : 0);
    if (flaw != 13)
        r[0xA] = flaw == 10 ? 7 : 6;
    b0 = r[0x64];
    b1 = r[0x65];
    b2 = r[0x66];
    nb2 = (b2 + 1) & 0xFF;
    packed = (b0 & 0x1F) | ((b1 & (flaw == 14 ? 0x3Fu : 0x1Fu)) << (flaw == 1 ? 4 : 5)) | (((flaw == 4 ? nb2 : b2) & 0x1F) << 10);
    v1 = (packed | (flaw == 2 ? 0u : 0x8000u)) & 0xFFFF;
    r[0x66] = (u8)nb2;
    wr16(r + 0x15E, v1);
    if (flaw == 6 ? ((nb2 & 0xFF) >= 0x10) : flaw == 5 ? ((s8)nb2 >= 0x11) : flaw == 3 ? ((nb2 & 0xFF) >= 0x10) : ((s8)nb2 >= 0x10)) {
        wr16(r + 0x15E, flaw == 3 ? v1 : (v1 & 0x7FFF)); /* PS1-layout */
        if (flaw != 7)
            r[0x66] = 0x10; /* PS1-layout */
        if (flaw == 9 ? ((s8)r[0x64] == 0x10) : ((s8)r[0x64] != 0x10)) { /* PS1-layout */
            r[0x64] = (u8)((s8)r[0x64] + (flaw == 8 ? 5 : 4)); /* PS1-layout */
            if (flaw != 15)
                r[0x65] = (u8)(b1 + 4); /* PS1-layout */
        }
    }
}

static int run_case(const char *what, u32 seed, unsigned b0, unsigned b1, unsigned b2, int check_lit, unsigned seen[NFLAW + 1]) {
    int ok = 1;
    unsigned f;
    u32 k;
    u8 *r;

    memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
    for (k = 0; k < SZ_R; k++)
        ps1ram[REC + k] = (u8)((k * 29u + seed) >> 2);
    ps1ram[REC + 0x64] = (u8)b0;
    ps1ram[REC + 0x65] = (u8)b1;
    ps1ram[REC + 0x66] = (u8)b2;
    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);

    memcpy(img, keep_ram, PS1_RAM_SIZE);
    mlog.n = 0;
    model(img, &mlog, 0);

    clog.n = 0;
    ft_gen_hook = gen;
    st14__Stg_actor_fade_step((StgRec *)(ps1ram + REC));
    ft_gen_hook = NULL;

    if (clog.n != mlog.n || memcmp(clog.c, mlog.c, sizeof(Call) * (size_t)(mlog.n < MAXCALL ? mlog.n : MAXCALL)) != 0) {
        fprintf(stderr, "st14 Stg_actor_fade_step (%s): the call log differs (%d calls, model %d)\n", what, clog.n, mlog.n);
        ok = 0;
    }
    if (memcmp(ps1ram, img, PS1_RAM_SIZE) != 0) {
        for (k = 0; k < PS1_RAM_SIZE; k++)
            if (ps1ram[k] != img[k]) {
                fprintf(stderr, "st14 Stg_actor_fade_step (%s): first difference at ram 0x%X: got 0x%02X, want 0x%02X\n", what, k, ps1ram[k], img[k]);
                break;
            }
        ok = 0;
    }
    if (memcmp(keep_scr, g_scratch, PS1_SCRATCH_SIZE) != 0) {
        fprintf(stderr, "st14 Stg_actor_fade_step (%s): a scratchpad store\n", what);
        ok = 0;
    }
    (void)check_lit;
    r = ps1ram + REC;
    if (r[0xAC] != 5 || r[0xA] != 6) { /* PS1-layout */
        /* PS1-layout: r[0xAC], r[0xA] */
        fprintf(stderr, "st14 Stg_actor_fade_step (%s): by construction: fAC %u state %u\n", what, r[0xAC], r[0xA]); /* PS1-layout */
        ok = 0;
    }

    if (seen)
        for (f = 1; f <= NFLAW + 1; f++) {
            Log al;

            al.n = 0;
            memcpy(alt, keep_ram, PS1_RAM_SIZE);
            model(alt, &al, f);
            if (memcmp(alt, img, PS1_RAM_SIZE) != 0 || al.n != mlog.n || memcmp(al.c, mlog.c, sizeof(Call) * (size_t)(mlog.n < MAXCALL ? mlog.n : MAXCALL)) != 0)
                seen[f]++;
        }
    return ok;
}

/* written by hand from the description above: b0, b1, b2 -> f15E, b0', b1', b2' */
typedef struct {
    u8 b0, b1, b2;
    u16 f15e;
    u8 o0, o1, o2;
} Lit;

static const Lit lits[] = {
    {0x00, 0x00, 0x00, 0x8000, 0x00, 0x00, 0x01},  /* all zero: bit 15 set, b2 stepped */
    {0x01, 0x02, 0x03, 0x8C41, 0x01, 0x02, 0x04},  /* 1 | 2 << 5 | 3 << 10 = 0x0C41, | 0x8000 */
    {0xFF, 0xFF, 0x00, 0x83FF, 0xFF, 0xFF, 0x01},  /* the bytes masked to 5 bits */
    {0x05, 0x06, 0x0E, 0xB8C5, 0x05, 0x06, 0x0F},  /* b2 + 1 = 0x0F: below the limit */
    {0x05, 0x06, 0x0F, 0x3CC5, 0x09, 0x0A, 0x10},  /* b2 + 1 = 0x10: bit 15 cleared, b2 held, +0x64 and +0x65 stepped by 4 */
    {0x10, 0x06, 0x0F, 0x3CD0, 0x10, 0x06, 0x10},  /* +0x64 already 0x10: no step */
    {0x05, 0x06, 0x7F, 0xFCC5, 0x05, 0x06, 0x80},  /* b2 + 1 = 0x80: negative as a signed byte, no limit */
    {0x05, 0x06, 0xFF, 0xFCC5, 0x05, 0x06, 0x00},  /* b2 + 1 wraps to 0: below the limit, bit 15 stays */
};

static u32 rnd_next(u32 *s) {
    *s = *s * 1664525u + 1013904223u;
    return *s >> 8;
}

void functest_st14_Stg_actor_fade_step(void) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    u8 old_scr[PS1_SCRATCH_SIZE];
    unsigned i, f, b, seen[NFLAW + 2] = {0};
    u32 k, s = 0x2F3D5B79u;

    FT_CHECK(old_ram != NULL);
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(old_scr, g_scratch, PS1_SCRATCH_SIZE);
    for (k = 0; k < PS1_RAM_SIZE; k++)
        pat_ram[k] = (u8)((k * 131u + 7u) >> 3);
    for (i = 0; i < sizeof lits / sizeof lits[0]; i++) {
        char name[32];
        const u8 *r = ps1ram + REC;

        snprintf(name, sizeof name, "row %u", i);
        FT_CHECK(run_case(name, 0x40u + i, lits[i].b0, lits[i].b1, lits[i].b2, 1, NULL));
        if (rd16(r + 0x15E) != lits[i].f15e || r[0x64] != lits[i].o0 || r[0x65] != lits[i].o1 || r[0x66] != lits[i].o2) { /* PS1-layout */
            /* PS1-layout: r +0x15E, 0x64..0x66 */
            fprintf(stderr, "st14 Stg_actor_fade_step (%s): by construction: f15E %04X want %04X, bytes %02X %02X %02X want %02X %02X %02X\n", name, rd16(r + 0x15E), lits[i].f15e, r[0x64], r[0x65], r[0x66], /* PS1-layout */
                    lits[i].o0, lits[i].o1, lits[i].o2);
            FT_CHECK(0);
        }
    }
    for (i = 0; i < 3000; i++) {
        char name[32];
        unsigned v[3];

#define NEXT() rnd_next(&s)
        for (b = 0; b < 3; b++) {
            u32 pick = NEXT() % 6u;

            v[b] = pick == 0 ? 0x0Eu + NEXT() % 4u : pick == 1 ? 0x7Eu + NEXT() % 4u : pick == 2 ? 0xFCu + NEXT() % 4u : pick == 3 ? 0x0Cu + NEXT() % 8u : (u8)NEXT();
        }
        if (NEXT() % 4u == 0)
            v[2] = 0x0Fu;
        snprintf(name, sizeof name, "random %u", i);
        FT_CHECK(run_case(name, (u32)NEXT(), v[0], v[1], v[2], 0, seen));
#undef NEXT
    }
    for (f = 1; f <= NFLAW + 1; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "st14 Stg_actor_fade_step: the model-only control %u differs from the asm on %u cases\n", f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, old_scr, PS1_SCRATCH_SIZE);
    free(old_ram);
}
