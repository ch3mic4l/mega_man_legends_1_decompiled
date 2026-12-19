/* DATA-OK: test fixtures, not game data. The hex literals are record offsets and values derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `St06_setup_scene_spawn_two_actors` of the st06 overlay (src/ovl/st06/text_80106618.c; the C symbol of the PC build is st06__St06_setup_scene_spawn_two_actors): a step handler on the record
 * s0 = arg0. The asm (176 bytes), in order: Camera_init_scene_motion(0, 0, 0); word D_800BC7F0 = &St06_two_actor_scene_camera_commands; word +0xA4 = &St06_two_actor_scene_cues; then twice, with s1 = &St06_two_actor_spawn_records and then s1 + 0x14:
 * v = Scene_spawn_record(s1); byte v[6] = v[6] & 0xDF; finally byte Player_work_kind = 3, byte D_800B51B9 = 1, word D_800B51BC = 0.
 *
 * Expectations. (1) `model()`: the asm above in its order on an image of ps1ram, the callees as **recording doubles** (wraps.h: the generic hook `ft_gen_hook`; test doubles of pc_functest only):
 * one log record per call (callee, arguments with pointers as RAM offsets, a snapshot of the record, the three globals and D_800BC7F0 at the call) and the scripted results (Scene_spawn_record: a pointer
 * into RAM, a different one per call, whose byte 6 is noise). The C's call log, and the whole of ps1ram and the scratchpad afterwards, must equal the model's. (2) By construction (independent of the
 * model): the fields of the finished handler. Model-only controls (each must differ from the asm model on at least three cases): mask 0xEF, one pass, three passes, stride 0x10, no stride, Player_work_kind = 2,
 * D_800B51B9 = 0, D_800B51BC cleared as a byte, D_800BC7F0 and +0xA4 swapped, Camera_init_scene_motion's last argument 1, Camera_init_scene_motion called last, the mask applied to the argument instead of the result,
 * byte 7 masked instead of byte 6. */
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

void st06__St06_setup_scene_spawn_two_actors(StgHdlRec *arg0);

#define REC 0x001F0000u
#define SZ_R 0x100u
#define G_BC7F0 0x000BC7F0u
#define G_B51B8 0x000B51B8u /* bytes 8, 9, A, then the word at +4 (D_800B51BC) */
#define A_4434 0x00124434u
#define A_4484 0x00124484u
#define A_45B0 0x001245B0u
#define RET0 0x001F4000u /* the two scripted results lie at RET0 + 0x100 * (random 0..15) */
#define NFLAW 13
#define MAXCALL 6

typedef struct {
    int kind;
    long long v[3];
    u8 rec[SZ_R];
    u8 glob[8];
    u32 bc7f0;
} Call;
typedef struct {
    int n;
    Call c[MAXCALL];
} Log;

static Log mlog, clog;
static Log *curlog;
static u8 *cur_ram;
static u32 retoff[2];
static int eae_n;
static u8 pat_ram[PS1_RAM_SIZE], keep_ram[PS1_RAM_SIZE], img[PS1_RAM_SIZE], alt[PS1_RAM_SIZE];
static u8 keep_scr[PS1_SCRATCH_SIZE];

static u32 rd32(const u8 *p) { u32 v; memcpy(&v, p, 4); return v; }
static void wr32(u8 *p, u32 v) { memcpy(p, &v, 4); }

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
        memcpy(r->glob, cur_ram + G_B51B8, 8);
        r->bc7f0 = rd32(cur_ram + G_BC7F0);
    }
    curlog->n++;
}

static long long gen(int kind, long long a, long long b, long long c) {
    if (kind == FTG_EAE8) {
        event(kind, hoff((const void *)(intptr_t)a), 0, 0);
        return (long long)(intptr_t)(ps1ram + retoff[eae_n++ & 1]);
    }
    event(kind, a, b, c);
    return 0;
}

/* the asm on the image `im`; flaw 0 is the asm, 1.. the model-only controls */
static void model(u8 *im, Log *l, unsigned flaw) {
    u8 *r = im + REC;
    unsigned i, passes = flaw == 2 ? 1 : flaw == 3 ? 3 : 2;

    l->n = 0;
    curlog = l;
    cur_ram = im;
    if (flaw != 11)
        event(FTG_E6C0, 0, 0, flaw == 10 ? 1 : 0);
    wr32(im + G_BC7F0, PS1_KSEG0_BASE | (flaw == 9 ? A_45B0 : A_4484));
    wr32(r + 0xA4, PS1_KSEG0_BASE | (flaw == 9 ? A_4484 : A_45B0)); /* PS1-layout: the handler record's word at +0xA4 */
    for (i = 0; i < passes; i++) {
        u32 arg = A_4434 + (flaw == 4 ? 0x10u : 0x14u) * (flaw == 5 ? 0 : i);
        u8 *v = im + retoff[i & 1];

        event(FTG_EAE8, arg, 0, 0);
        if (flaw == 12)
            im[arg + 6] &= 0xDF;
        else
            v[flaw == 13 ? 7 : 6] &= flaw == 1 ? 0xEF : 0xDF; /* PS1-layout: byte 6 of the record Scene_spawn_record returns */
    }
    im[G_B51B8] = flaw == 6 ? 2 : 3;
    im[G_B51B8 + 1] = flaw == 7 ? 0 : 1;
    if (flaw == 8)
        im[G_B51B8 + 4] = 0;
    else
        wr32(im + G_B51B8 + 4, 0);
    if (flaw == 11)
        event(FTG_E6C0, 0, 0, 0);
}

static int run_case(const char *what, u32 seed, unsigned seen[NFLAW + 1]) {
    u32 k, s = seed * 2654435761u + 977u;
    int ok = 1;
    unsigned f;
    u8 *r;

    memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
    for (k = 0; k < SZ_R; k++) {
        s = s * 1664525u + 1013904223u;
        ps1ram[REC + k] = (u8)(s >> 16);
    }
    for (k = 0; k < 0x60; k++) { /* St06_two_actor_spawn_records.. (the two argument records and their neighbours) */
        s = s * 1664525u + 1013904223u;
        ps1ram[A_4434 + k] = (u8)(s >> 16);
    }
    for (k = 0; k < 16; k++) { /* the globals and D_800BC7F0 */
        s = s * 1664525u + 1013904223u;
        ps1ram[G_B51B8 + k] = (u8)(s >> 16);
    }
    for (k = 0; k < 2; k++) {
        s = s * 1664525u + 1013904223u;
        retoff[k] = RET0 + 0x100u * ((s >> 20) & 15u);
    }
    for (k = 0; k < 0x1000; k++) {
        s = s * 1664525u + 1013904223u;
        ps1ram[RET0 + k] = (u8)(s >> 16);
    }
    if ((seed & 3) == 0)
        retoff[1] = retoff[0]; /* both calls return the same record */
    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);

    memcpy(img, keep_ram, PS1_RAM_SIZE);
    model(img, &mlog, 0);

    clog.n = 0;
    curlog = &clog;
    cur_ram = ps1ram;
    eae_n = 0;
    ft_gen_hook = gen;
    ft_st1a_wrap = 1;
    st06__St06_setup_scene_spawn_two_actors((StgHdlRec *)(ps1ram + REC));
    ft_gen_hook = NULL;
    ft_st1a_wrap = 0;

    if (clog.n != mlog.n || memcmp(clog.c, mlog.c, sizeof(Call) * (size_t)(mlog.n < MAXCALL ? mlog.n : MAXCALL)) != 0) {
        fprintf(stderr, "st06 St06_setup_scene_spawn_two_actors (%s, seed %u): the call log differs (%d calls, model %d)\n", what, seed, clog.n, mlog.n);
        ok = 0;
    }
    if (memcmp(ps1ram, img, PS1_RAM_SIZE) != 0) {
        for (k = 0; k < PS1_RAM_SIZE; k++)
            if (ps1ram[k] != img[k]) {
                fprintf(stderr, "st06 St06_setup_scene_spawn_two_actors (%s, seed %u): first difference at ram 0x%X: got 0x%02X, want 0x%02X\n", what, seed, k, ps1ram[k], img[k]);
                break;
            }
        ok = 0;
    }
    if (memcmp(keep_scr, g_scratch, PS1_SCRATCH_SIZE) != 0) {
        fprintf(stderr, "st06 St06_setup_scene_spawn_two_actors (%s): a scratchpad store\n", what);
        ok = 0;
    }

    /* (2) by construction, on the C's result (the initial image is keep_ram) */
    r = ps1ram + REC;
    {
        int good = clog.n == 3 && clog.c[0].kind == FTG_E6C0 && clog.c[1].v[0] == A_4434 && clog.c[2].v[0] == A_4434 + 0x14 && /* PS1-layout */
                   rd32(ps1ram + G_BC7F0) == (PS1_KSEG0_BASE | A_4484) && rd32(r + 0xA4 /* PS1-layout */) == (PS1_KSEG0_BASE | A_45B0) &&
                   ps1ram[G_B51B8] == 3 &&
                   ps1ram[G_B51B8 + 1] == 1 && rd32(ps1ram + G_B51B8 + 4) == 0 && ps1ram[G_B51B8 + 2] == keep_ram[G_B51B8 + 2] &&
                   (ps1ram[retoff[0] + 6] & 0x20) == 0 && (ps1ram[retoff[1] + 6] & 0x20) == 0 &&
                   ps1ram[retoff[1] + 6] == (keep_ram[retoff[1] + 6] & 0xDF); /* PS1-layout */

        if (!good) {
            fprintf(stderr, "st06 St06_setup_scene_spawn_two_actors (%s, seed %u): by construction: a field is wrong\n", what, seed);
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

void functest_st06_St06_setup_scene_spawn_two_actors(void) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    u8 old_scr[PS1_SCRATCH_SIZE];
    unsigned i, f, seen[NFLAW + 1] = {0};
    u32 k;

    FT_CHECK(old_ram != NULL);
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(old_scr, g_scratch, PS1_SCRATCH_SIZE);
    for (k = 0; k < PS1_RAM_SIZE; k++)
        pat_ram[k] = (u8)((k * 2654435761u) >> 24);
    for (i = 0; i < 600; i++) {
        char name[32];

        snprintf(name, sizeof name, "case %u", i);
        FT_CHECK(run_case(name, 0x6000u + i * 7u, seen));
    }
    for (f = 1; f <= NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "st06 St06_setup_scene_spawn_two_actors: the model-only control %u differs from the asm on %u cases\n", f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, old_scr, PS1_SCRATCH_SIZE);
    free(old_ram);
}
