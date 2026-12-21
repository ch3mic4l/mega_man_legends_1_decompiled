/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets, selector values and call arguments derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `St19_step_phase_02_stage_request` of the st19 overlay (src/ovl/st19/cutscene_cues.c; the C symbol of the PC build is st19__St19_step_phase_02_stage_request): the f10 phase handler
 * that sets a sound slot / a flag byte, the camera shake word and the player's saved position.
 * The asm (St19_step_phase_02_stage_request.s of the matching build's split, 0x10C bytes). With f = the signed word at rec + 0x10 and P = the player work at RAM 0xB51B0:
 *   f == 0:    byte D_800B55F8 = 0x89; Stg_select_script_pair(0x16); St19_load_stage_request(1, 1)
 *   f == 0xA:  Stg_select_script_pair(0x17)          f == 0x32:  byte D_800B55F8 = 0x88          (any other f: nothing yet)
 *   then       word D_800BC7D4 = (s32)((s16 table St19_scene_eye_y_offsets)[(u16 at scratchpad+2) & 3] << 16)
 *   if f >= 0x33 (signed):  s16 at P+0x43C += 3;  word at P+0x430 = (s16 at P+0x438) << 16
 *   last       Stg_script_pair_advance_player(P)
 *
 * Expectations. (1) `model()`: the table above on an image of ps1ram, the three callees as **recording doubles** (wraps.h: the generic hook `ft_gen_hook`; a test double of
 * pc_functest only; Stg_select_script_pair is C in the same translation unit, so its double needs FUNCTEST_OVL_DOUBLES; St19_load_stage_request and Stg_script_pair_advance_player are C, FTG_D doubles in wraps.c):
 * one log record per call (pointer arguments as RAM offsets). The C's call log, the whole of ps1ram and the scratchpad must equal the model's.
 * (2) By construction (independent of the model, every case): the last call is Stg_script_pair_advance_player(0xB51B0); Stg_select_script_pair is called only for f == 0 or 0xA; D_800BC7D4 equals the
 * table entry read straight from RAM, shifted by 16; for f >= 0x33 the halfword at P+0x43C grew by 3; the scratchpad is unchanged.
 * Model-only controls (each must differ from the asm model on at least three cases): the threshold 0x32 or 0x34, the compare unsigned, the case values moved (0xB, 0x31, 1), the
 * byte values swapped or dropped, a call dropped or its argument changed, the mask 1 or 7, the scratchpad halfword at +0 or the index shifted, the shift 15 or 17, the table store
 * dropped, +2 or +4, the position store dropped, the fix source or shift changed, f only compared with == 0x33. */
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

void st19__St19_step_phase_02_stage_request(StgHdlRec *h);

#define REC 0x001F0000u /* the record (StgHdlRec/StgRec) */
#define PL 0x000B51B0u  /* Player_work, the player work */
#define FLG 0x000B55F8u /* D_800B55F8 (byte) */
#define CAM 0x000BC7D4u /* D_800BC7D4 (word) */
#define TAB 0x00118E88u /* St19_scene_eye_y_offsets (s16 table) */
#define NFLAW 33
#define MAXCALL 6

typedef struct {
    int kind;
    long long v[3];
} Call;
typedef struct {
    int n;
    Call c[MAXCALL];
} Log;

static Log mlog, clog;
static u8 pat_ram[PS1_RAM_SIZE], keep_ram[PS1_RAM_SIZE], img[PS1_RAM_SIZE], alt[PS1_RAM_SIZE];
static u8 keep_scr[PS1_SCRATCH_SIZE];

static u16 rd16(const u8 *p) { u16 w; memcpy(&w, p, 2); return w; }
static u32 rd32(const u8 *p) { u32 w; memcpy(&w, p, 4); return w; }
static void wr16(u8 *p, u16 v) { memcpy(p, &v, 2); }
static void wr32(u8 *p, u32 v) { memcpy(p, &v, 4); }

static u32 hoff(const void *p) {
    const u8 *b = (const u8 *)p;

    if (b == NULL)
        return 0;
    return (b >= ps1ram && b < ps1ram + PS1_RAM_SIZE) ? (u32)(b - ps1ram) : 0xFFFFFFFFu;
}

static void log_call(Log *l, int kind, long long a, long long b, long long c) {
    if (l->n < MAXCALL) {
        Call *r = &l->c[l->n];

        memset(r, 0, sizeof *r);
        r->kind = kind;
        r->v[0] = a;
        r->v[1] = b;
        r->v[2] = c;
    }
    l->n++;
}

/* the C's callees: pointer arguments become RAM offsets */
static long long gen(int kind, long long a, long long b, long long c) {
    if (kind == FTG_ST19_1C6C)
        log_call(&clog, kind, hoff((const void *)(intptr_t)a), 0, 0);
    else if (kind == FTG_ST19_1C08 || kind == FTG_ST19_1B1C)
        log_call(&clog, kind, a, b, c);
    else
        log_call(&clog, -kind, a, b, c);
    return 0;
}

/* the asm on the image `im` (scratch halfword sc0 at +0, sc2 at +2); flaw 0 is the asm, 1.. the model-only controls */
static void model(u8 *im, Log *l, unsigned flaw, u16 sc0, u16 sc2) {
    s32 f = (s32)rd32(im + REC + 0x10);
    u32 thr = flaw == 1 ? 0x32u : flaw == 2 ? 0x34u : 0x33u;
    u16 sc = flaw == 20 ? sc0 : sc2;
    unsigned mask = flaw == 18 ? 1u : flaw == 19 ? 7u : 3u;
    unsigned idx = flaw == 21 ? ((unsigned)(sc >> 1) & 3u) : ((unsigned)sc & mask);
    u32 shift = flaw == 22 ? 15u : flaw == 23 ? 17u : 16u;
    s32 c0 = flaw == 28 ? 1 : 0, ca = flaw == 26 ? 0xB : 0xA, cb = flaw == 27 ? 0x31 : 0x32;
    int hit0 = f == c0 || (flaw == 29 && f == 1);
    int ge = flaw == 3 ? ((u32)f >= thr) : flaw == 33 ? (f == 0x33) : (f >= (s32)thr);

    if (hit0) {
        if (flaw != 7)
            im[FLG] = flaw == 5 ? 0x88 : 0x89;
        if (flaw != 11)
            log_call(l, FTG_ST19_1C08, flaw == 9 ? 0x15 : 0x16, 0, 0);
        if (flaw != 13)
            log_call(l, FTG_ST19_1B1C, flaw == 12 ? 0 : 1, flaw == 14 ? 0 : 1, 0);
    } else if (f == ca) {
        if (flaw != 16)
            log_call(l, FTG_ST19_1C08, flaw == 10 ? 0x16 : 0x17, 0, 0);
    } else if (f == cb) {
        if (flaw != 8)
            im[FLG] = flaw == 6 ? 0x89 : 0x88;
    }
    if (flaw != 24)
        wr32(im + CAM, (u32)((u32)(s32)(s16)rd16(im + TAB + 2 * idx) << shift));
    if (ge) {
        if (flaw != 31)
            wr16(im + PL + 0x43C, (u16)(rd16(im + PL + 0x43C) + (flaw == 4 ? 2u : flaw == 25 ? 4u : 3u)));
        if (flaw != 32)
            wr32(im + PL + 0x430, (u32)((u32)(s32)(s16)rd16(im + PL + (flaw == 30 ? 0x43Au : 0x438u)) << 16));
    }
    if (flaw != 15)
        log_call(l, FTG_ST19_1C6C, flaw == 17 ? PL + 4 : PL, 0, 0);
}

static int same(const Log *a, const Log *b) {
    return a->n == b->n && memcmp(a->c, b->c, sizeof(Call) * (size_t)(a->n < MAXCALL ? a->n : MAXCALL)) == 0;
}

static int run_case(const char *what, u32 seed, u32 f10, unsigned seen[NFLAW + 1]) {
    int ok = 1;
    unsigned f;
    u32 k;
    u16 sc0 = (u16)(seed * 40503u + 17u), sc2 = (u16)(seed * 2654435761u >> 7);
    s16 z0, x0;

    memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
    for (k = 0; k < 0x600; k++)
        ps1ram[REC + k] = (u8)((k * 29u + seed) >> 2);
    for (k = 0; k < 0x40; k++)
        ps1ram[PL + 0x420 + k] = (u8)((k * 53u + seed * 7u) >> 1);
    wr32(ps1ram + REC + 0x10, f10);
    memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE);
    wr16(g_scratch, sc0);
    wr16(g_scratch + 2, sc2);
    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);
    z0 = (s16)rd16(ps1ram + PL + 0x43C);
    x0 = (s16)rd16(ps1ram + PL + 0x438);

    memcpy(img, keep_ram, PS1_RAM_SIZE);
    mlog.n = 0;
    model(img, &mlog, 0, sc0, sc2);

    clog.n = 0;
    ft_gen_hook = gen;
    st19__St19_step_phase_02_stage_request((StgHdlRec *)(ps1ram + REC));
    ft_gen_hook = NULL;

    if (!same(&clog, &mlog)) {
        fprintf(stderr, "st19 St19_step_phase_02_stage_request (%s): the call log differs (%d calls, model %d)\n", what, clog.n, mlog.n);
        ok = 0;
    }
    if (memcmp(ps1ram, img, PS1_RAM_SIZE) != 0) {
        for (k = 0; k < PS1_RAM_SIZE && ps1ram[k] == img[k]; k++) {}
        fprintf(stderr, "st19 St19_step_phase_02_stage_request (%s): RAM differs, first at offset 0x%X\n", what, k);
        ok = 0;
    }
    if (memcmp(keep_scr, g_scratch, PS1_SCRATCH_SIZE) != 0) {
        fprintf(stderr, "st19 St19_step_phase_02_stage_request (%s): a scratchpad store\n", what);
        ok = 0;
    }
    /* by construction, read straight from the fixture */
    if (clog.n < 1 || clog.c[clog.n - 1 < MAXCALL ? clog.n - 1 : MAXCALL - 1].kind != FTG_ST19_1C6C || clog.c[clog.n - 1 < MAXCALL ? clog.n - 1 : MAXCALL - 1].v[0] != (long long)PL) {
        fprintf(stderr, "st19 St19_step_phase_02_stage_request (%s): by construction: the last call is not Stg_script_pair_advance_player(P)\n", what);
        ok = 0;
    }
    for (k = 0; k < (unsigned)clog.n && k < MAXCALL; k++)
        if (clog.c[k].kind == FTG_ST19_1C08 && (s32)f10 != 0 && (s32)f10 != 0xA) {
            fprintf(stderr, "st19 St19_step_phase_02_stage_request (%s): by construction: Stg_select_script_pair called for f10 0x%X\n", what, f10);
            ok = 0;
        }
    if (rd32(ps1ram + CAM) != ((u32)(s32)(s16)rd16(keep_ram + TAB + 2 * (sc2 & 3u)) << 16)) {
        fprintf(stderr, "st19 St19_step_phase_02_stage_request (%s): by construction: D_800BC7D4 is not the table entry << 16\n", what);
        ok = 0;
    }
    if ((s32)f10 >= 0x33 && (s16)rd16(ps1ram + PL + 0x43C) != (s16)(z0 + 3)) {
        fprintf(stderr, "st19 St19_step_phase_02_stage_request (%s): by construction: the saved z did not grow by 3\n", what);
        ok = 0;
    }
    if ((s32)f10 >= 0x33 && rd32(ps1ram + PL + 0x430) != ((u32)(s32)x0 << 16)) {
        fprintf(stderr, "st19 St19_step_phase_02_stage_request (%s): by construction: the saved fix z is not x << 16\n", what);
        ok = 0;
    }

    if (seen)
        for (f = 1; f <= NFLAW; f++) {
            Log al;

            al.n = 0;
            memcpy(alt, keep_ram, PS1_RAM_SIZE);
            model(alt, &al, f, sc0, sc2);
            if (!same(&al, &mlog) || memcmp(alt, img, PS1_RAM_SIZE) != 0)
                seen[f]++;
        }
    return ok;
}

static u32 rnd_next(u32 *s) {
    *s = *s * 1664525u + 1013904223u;
    return *s >> 8;
}

void functest_st19_St19_step_phase_02_stage_request(void) {
    static const u32 sel[] = {0, 1, 2, 9, 0xA, 0xB, 0x31, 0x32, 0x33, 0x34, 0x35, 0x100, 0x7FFFFFFFu, 1u << 31, 0xFFFFFFFFu, 0xFFFFFFCDu, 0x1000000Au, 0x10000000u};
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    u8 old_scr[PS1_SCRATCH_SIZE];
    unsigned i, f, seen[NFLAW + 1] = {0};
    u32 k, s = 0x6F1D2C93u;

    FT_CHECK(old_ram != NULL);
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(old_scr, g_scratch, PS1_SCRATCH_SIZE);
    for (k = 0; k < PS1_RAM_SIZE; k++)
        pat_ram[k] = (u8)((k * 131u + 7u) >> 3);
    for (i = 0; i < sizeof sel / sizeof sel[0]; i++)
        for (k = 0; k < 4; k++) {
            char name[48];

            snprintf(name, sizeof name, "f10 0x%X seed %u", sel[i], k);
            FT_CHECK(run_case(name, 0x31u + k * 11u + i, sel[i], seen));
        }
    for (i = 0; i < 1500; i++) {
        char name[32];
        u32 f10 = rnd_next(&s);

        if ((f10 & 3u) == 0)
            f10 = sel[(f10 >> 2) % (sizeof sel / sizeof sel[0])];
        snprintf(name, sizeof name, "random %u", i);
        FT_CHECK(run_case(name, rnd_next(&s), f10, seen));
    }
    for (f = 1; f <= NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "st19 St19_step_phase_02_stage_request: the model-only control %u differs from the asm on %u cases\n", f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, old_scr, PS1_SCRATCH_SIZE);
    free(old_ram);
}
