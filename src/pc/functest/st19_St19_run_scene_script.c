/* DATA-OK: test fixtures, not game data. The hex literals are record offsets and values derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `St19_run_scene_script` of the st19 overlay (src/ovl/st19/sparks_and_particles.c; the C symbol of the PC build is
 * st19__St19_run_scene_script): the per-frame step of a stage record s0 (148 bytes). The asm, in order: if the byte +8 is 0xFF the block below runs
 * without calling anything first; else the handler word [[s0+0xA4]+4] is called with s0 (jalr, argument in the delay slot), then
 * Scene_check_skip_request(); if its result is nonzero, or the byte +0xA (read after the handler ran) is 1, the block runs. The block: Fade_start_task(0xA);
 * byte +5 = 0; byte +4 += 1. The tail, always: Camera_step_scene_script(); Scene_step_script_record().
 *
 * Expectations. (1) `model()`: the asm above on an image of ps1ram, the callees as **recording doubles** (wraps.h: the generic hook
 * `ft_gen_hook`, reached by Camera_step_scene_script and Scene_step_script_record only with ft_st1a_wrap set; the handler through an R4 table): one log record per
 * call (callee, arguments, a snapshot of the record); the handler stand-in stores a scripted byte to +0xA (so the read order shows) and
 * Scene_check_skip_request returns a scripted word (0, 1, 0x100, a word with only the top bit, -1). The C's call log and the whole of ps1ram afterwards
 * must equal the model's. (2) By construction: the final fields. Model-only controls (each must differ from the asm model on >= 3 cases):
 * the state test dropped, the 0xFF skip not taken, byte +4 += 2, Scene_check_skip_request's result ignored, byte +5 left, Fade_start_task(0xB), the tail
 * swapped, the state test against 2, the state read before the handler, Scene_check_skip_request's result narrowed to a byte, byte +4 = 1, the
 * 0xFF test against 0xFE, Scene_step_script_record left out of the block case. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "r4.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void st19__St19_run_scene_script(StgRec *rec);

#define REC 0x001F0000u
#define SZ_R 0x100u
#define TBL 0x001F1000u /* the handler table: word +4 is the handler's address */
#define HFN 0x0001D854u /* the handler's (fake) code address */
#define NFLAW 13
#define MAXCALL 8
#define K_HND 900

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
static Log *curlog;
static u8 *cur_ram;
static s32 retDE84;
static u8 hnd_state; /* the byte the handler stores to +0xA */
static u8 pat_ram[PS1_RAM_SIZE], keep_ram[PS1_RAM_SIZE], img[PS1_RAM_SIZE], alt[PS1_RAM_SIZE];

static u32 hoff(const void *p) {
    const u8 *b = (const u8 *)p;

    if (b == NULL)
        return 0;
    return (b >= ps1ram && b < ps1ram + PS1_RAM_SIZE) ? (u32)(b - ps1ram) : 0xFFFFFFFFu;
}

static void event(int kind, long long a, long long b, long long c) {
    if (curlog->n < MAXCALL) {
        Call *r = &curlog->c[curlog->n];

        memset(r, 0, sizeof *r);
        r->kind = kind;
        r->v[0] = a;
        r->v[1] = b;
        r->v[2] = c;
        memcpy(r->rec, cur_ram + REC, SZ_R);
    }
    curlog->n++;
}

static long long gen(int kind, long long a, long long b, long long c) {
    event(kind, a, b, c);
    return kind == FTG_DE84 ? retDE84 : 0;
}

static void handler(StgHdlRec *r) {
    event(K_HND, hoff(r), 0, 0);
    ((u8 *)r)[0xA] = hnd_state; /* PS1-layout */
}

static const Ps1FnEntry r4_e[] = {{PS1_KSEG0_BASE + HFN, (void (*)(void))handler}};
static const char *const r4_n[] = {"st19_hnd"};
static const Ps1FnTable r4_t = {r4_e, r4_n, 1, NULL, 0};

/* the asm on the image `im`; flaw 0 is the asm, 1.. the model-only controls */
static void model(u8 *im, Log *l, unsigned flaw) {
    u8 *r = im + REC;
    int block = 0;
    u8 early;

    l->n = 0;
    curlog = l;
    cur_ram = im;
    early = r[0xA]; /* PS1-layout */
    if (r[8] == (flaw == 12 ? 0xFE : 0xFF)) { /* PS1-layout */
        block = flaw != 2 ? 1 : 0;
    }
    if (!block) {
        event(K_HND, REC, 0, 0);
        r[0xA] = hnd_state; /* PS1-layout */
        event(FTG_DE84, 0, 0, 0);
        {
            s32 q = retDE84;
            u8 st = flaw == 9 ? early : r[0xA]; /* PS1-layout */

            if (flaw == 4 ? 0 : (flaw == 10 ? (u8)q != 0 : q != 0))
                block = 1;
            if (flaw != 1 && st == (flaw == 8 ? 2 : 1))
                block = 1;
        }
    }
    if (block) {
        event(FTG_17C30, flaw == 6 ? 0xB : 0xA, 0, 0);
        if (flaw != 5)
            r[5] = 0; /* PS1-layout */
        r[4] = flaw == 3 ? (u8)(r[4] + 2) : flaw == 11 ? 1 : (u8)(r[4] + 1); /* PS1-layout */
    }
    if (flaw == 7) {
        event(FTG_F070, 0, 0, 0);
        event(FTG_EC0C, 0, 0, 0);
    } else {
        event(FTG_EC0C, 0, 0, 0);
        if (!(flaw == 13 && block))
            event(FTG_F070, 0, 0, 0);
    }
}

static int run_case(const char *what, unsigned seed, unsigned t, unsigned seen[NFLAW + 1]) {
    static const u8 f8v[] = {0xFF, 0, 1, 0xFE, 0xFF, 0x7F, 0x80, 0};
    static const u8 hsv[] = {0, 1, 2, 1, 0x81, 0xFF, 1, 0};
    static const s32 rv[] = {0, 1, 0x100, (s32)(1u << 31), -1, 0, 0, 0x7F00};
    u32 s = seed, k;
    unsigned f;
    int ok = 1;
    u8 *r;

    memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
    for (k = 0; k < SZ_R; k++) {
        s = s * 1664525u + 1013904223u;
        ps1ram[REC + k] = (u8)(s >> 16);
    }
    s = s * 1664525u + 1013904223u;
    ps1ram[REC + 8] = f8v[(s >> 16) % sizeof f8v];
    s = s * 1664525u + 1013904223u;
    hnd_state = hsv[(s >> 16) % sizeof hsv];
    s = s * 1664525u + 1013904223u;
    retDE84 = rv[(s >> 16) % 8u];
    if (t % 5 == 0)
        ps1ram[REC + 0xA] = 1;
    else if (t % 5 == 1)
        ps1ram[REC + 0xA] = 2;
    ps1ram[REC + 5] = (u8)(t | 1);
    {
        u32 w = PS1_KSEG0_BASE | TBL;

        memcpy(ps1ram + REC + 0xA4, &w, 4);
        w = PS1_KSEG0_BASE + HFN;
        memcpy(ps1ram + TBL + 4, &w, 4);
    }
    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);

    memcpy(img, keep_ram, PS1_RAM_SIZE);
    model(img, &mlog, 0);

    clog.n = 0;
    curlog = &clog;
    cur_ram = ps1ram;
    ft_gen_hook = gen;
    ft_st1a_wrap = 1;
    pc_r4_install(&r4_t);
    st19__St19_run_scene_script((StgRec *)(ps1ram + REC));
    pc_r4_install(NULL);
    ft_gen_hook = NULL;
    ft_st1a_wrap = 0;

    if (clog.n != mlog.n || memcmp(clog.c, mlog.c, sizeof(Call) * (size_t)(mlog.n < MAXCALL ? mlog.n : MAXCALL)) != 0) {
        fprintf(stderr, "st19 St19_run_scene_script (%s, seed %u): the call log differs (%d calls, model %d)\n", what, seed, clog.n, mlog.n);
        ok = 0;
    }
    if (memcmp(ps1ram, img, PS1_RAM_SIZE) != 0) {
        for (k = 0; k < PS1_RAM_SIZE; k++)
            if (ps1ram[k] != img[k]) {
                fprintf(stderr, "st19 St19_run_scene_script (%s, seed %u): first difference at ram 0x%X: got 0x%02X, want 0x%02X\n", what, seed, k, ps1ram[k], img[k]);
                break;
            }
        ok = 0;
    }

    /* (2) by construction, on the C's result (the initial image is keep_ram) */
    r = ps1ram + REC;
    {
        const u8 *o = keep_ram + REC;
        int skip = o[8] == 0xFF; /* PS1-layout */
        int blk = skip || retDE84 != 0 || hnd_state == 1;
        int good = clog.n == (skip ? 2 : 4) + (blk ? 1 : 0);

        if (blk)
            good = good && r[5] == 0 && r[4] == (u8)(o[4] + 1); /* PS1-layout */
        else
            good = good && r[5] == o[5] && r[4] == o[4]; /* PS1-layout */
        good = good && r[0xA] == (skip ? o[0xA] : hnd_state); /* PS1-layout */
        if (!good) {
            fprintf(stderr, "st19 St19_run_scene_script (%s, seed %u): by construction: a field is wrong\n", what, seed);
            ok = 0;
        }
    }

    if (seen)
        for (f = 1; f <= NFLAW; f++) {
            Log al;

            memcpy(alt, keep_ram, PS1_RAM_SIZE);
            model(alt, &al, f);
            if (memcmp(alt, img, PS1_RAM_SIZE) != 0 || al.n != mlog.n || memcmp(al.c, mlog.c, sizeof(Call) * (size_t)(mlog.n < MAXCALL ? mlog.n : MAXCALL)) != 0)
                seen[f]++;
        }
    return ok;
}

void functest_st19_St19_run_scene_script(void) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    unsigned i, f, seen[NFLAW + 1] = {0};
    u32 k;

    FT_CHECK(old_ram != NULL);
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    for (k = 0; k < PS1_RAM_SIZE; k++)
        pat_ram[k] = (u8)((k * 2654435761u) >> 24);
    for (i = 0; i < 800; i++) {
        char name[32];

        snprintf(name, sizeof name, "case %u", i);
        FT_CHECK(run_case(name, 0x7000u + i * 7u, i, seen));
    }
    for (f = 1; f <= NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "st19 St19_run_scene_script: the model-only control %u differs from the asm on %u cases\n", f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    free(old_ram);
}
