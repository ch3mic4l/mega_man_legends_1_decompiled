/* DATA-OK: test fixtures, not game data. The hex literals are record offsets and values derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `Stg_intro_step` of the st12 overlay (src/ovl/st12/walker_route_actor.c; the C symbol of the PC build is st12__Stg_intro_step) and of `Stg_intro_step` of st03
 * (src/ovl/st03/text_8010EC54.c, st03__Stg_intro_step), `Stg_intro_step` of st10 (src/ovl/st10/walker_and_shots.c, st10__Stg_intro_step) and `Stg_intro_step` of st1b (src/ovl/st1b/text_801079C0.c, st1b__Stg_intro_step), and `func_80110E1C` of st13 (src/ovl/st13/text_80110A10.c, st13__Stg_intro_step): equivalent 472-byte asm in the five overlays (m7-walkstops1 r2; st10 added by m7-stageasm15 r1). A stage-intro step on the byte at +9 of its record (s0), with the player record
 * s1 = Player_work. The asm, in order (s2 is a register that is always 0: it is added to the halfword at +0x56 and tested, so both are no-ops):
 *   state >= 0x17: return. The table: 0 -> A, 1 -> B, 2 -> C, 3 and 21 -> E, 4 -> D, 20 -> F, 22 -> G, every other state returns.
 *   A (0): if the byte +0xAC != 3: Actor_anim_select_yaw_pose(rec, 0, 0); byte +0xB = 0; byte +9 += 1. Falls into B.
 *   B (1): halfword +0x56 = (+0x56) & 0xFFF; if Camera_is_blending() != 0 return; Moji_start_stage_message(0, (s8)byte +0xC); then H.
 *   C (2): w = D_80098A58; if w & 0x08000000 return; if (s8)Game_stage != 0x12, or (s8)byte +0xC != 0, or (w & 0xFF) != 0: H; else byte +9 = 0x14 and return.
 *   D (4): if Camera_is_blending() != 0 return; byte (s1 + 0xBD) &= 0xBF; byte s1[0] |= 2; if byte +0xAC != 3: byte +8 = 1, byte +9 = 0. Return.
 *   F (20): byte +0 &= 0xFD; byte +9 += 1. Return.
 *   E (3, 21): Camera_move_end_scene_restore(); then H.   H: byte +9 += 1 (read again). Return.
 *   G (22): if Camera_is_blending() != 0 return; byte (s1 + 0xBD) &= 0xBF (stored before Sce_flag_set runs: the delay slot of its jal); Sce_flag_set(0x238); byte s1[0] |= 2 (stored before
 *     Pool_defer_class20_free runs: its delay slot); Pool_defer_class20_free(rec).
 *
 * Expectations. (1) `model()`: the asm above in its order on an image of ps1ram, the callees as **recording doubles** (wraps.h: the generic hook `ft_gen_hook` for Actor_anim_select_yaw_pose, Moji_start_stage_message and
 * Sce_flag_set, `ft_hook_Pool_defer_class20_free` and `ft_hook_camera_end_restore`; test doubles of pc_functest only): one log record per call (callee, arguments with pointers as RAM offsets, a snapshot of the
 * record and the player at the call). Camera_is_blending runs for real on the byte Camera_blend_ticks (it answers 1 when the byte is >= 0). The C's call log, and the whole of ps1ram and the scratchpad afterwards, must
 * equal the model's, for the st12 function and for the st03 one. (2) By construction (independent of the model): the fields each state leaves. Model-only controls (each must differ from the asm model
 * on at least three cases): the halfword +0x56 not masked, masked to 8 bits; state 0 not falling into 1; the test of Camera_is_blending inverted in state 1; Moji_start_stage_message's first argument 1, its second
 * argument unsigned; the flag 0x04000000; state 2 jumping to 0x15; the stage compared with 0x13; the low byte of D_80098A58 ignored; state 4 not clearing the 0x40 bit, setting 4 instead of 2; state 22's
 * sound 0x239, its f00 bit set after Pool_defer_class20_free; state 20 masking 0xFB; states 3 and 21 not stepping; the byte +0xAC test inverted in state 4; state 5 stepping; state 0 not clearing +0xB. */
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

void st12__Stg_intro_step(StgRec *rec);
void st03__Stg_intro_step(StgRec *rec);
void st10__Stg_intro_step(StgRec *rec);
void st1b__Stg_intro_step(StgRec *rec);
void st13__Stg_intro_step(StgRec *rec);

#define REC 0x001F0000u
#define SZ_R 0x100u
#define PLO 0x000B51B0u /* Player_work */
#define SZ_P 0x100u /* the player bytes the function touches lie below +0xC0 */
#define A_98A58 0x00098A58u /* D_80098A58 */
#define A_STAGE 0x000C1B60u /* Game_stage */
#define A_3962 0x000A3962u /* Camera_blend_ticks: Camera_is_blending's byte */
#define NFLAW 19
#define MAXCALL 6
#define K_31824 190 /* the log kind of Pool_defer_class20_free (own hook) */
#define K_CAMEND 191 /* the log kind of Camera_move_end_scene_restore (own hook) */

typedef struct {
    int kind;
    long long v[3];
    u8 rec[SZ_R];
    u8 pl[SZ_P];
} Call;
typedef struct {
    int n;
    Call c[MAXCALL];
} Log;

static Log mlog, clog;
static Log *curlog;
static u8 *cur_ram;
static u8 pat_ram[PS1_RAM_SIZE], keep_ram[PS1_RAM_SIZE], img[PS1_RAM_SIZE], alt[PS1_RAM_SIZE];
static u8 keep_scr[PS1_SCRATCH_SIZE];

static u32 rd32(const u8 *p) { u32 v; memcpy(&v, p, 4); return v; }
static u32 rd16(const u8 *p) { u16 h; memcpy(&h, p, 2); return h; }
static void wr32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static void wr16(u8 *p, u32 v) { u16 h = (u16)v; memcpy(p, &h, 2); }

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
        memcpy(r->pl, cur_ram + PLO, SZ_P);
    }
    curlog->n++;
}

static long long gen(int kind, long long a, long long b, long long c) {
    if (kind == FTG_22A8)
        event(kind, hoff((const void *)(intptr_t)a), b, c);
    else if (kind == FTG_53A08)
        event(kind, (u32)a, (s32)b, 0);
    else
        event(kind, (u32)a, 0, 0);
    return 0;
}
static void hook31824(u8 *rec) { event(K_31824, hoff(rec), 0, 0); }
static void hookcam(void) { event(K_CAMEND, 0, 0, 0); }

/* the asm on the image `im`; flaw 0 is the asm, 1.. the model-only controls */
static void model(u8 *im, Log *l, unsigned flaw) {
    u8 *r = im + REC, *p = im + PLO;
    u32 st = r[9], w, v56; /* PS1-layout */
    int h = 0; /* PS1-layout: every offset of r and p is that of the asm above */

    l->n = 0;
    curlog = l;
    cur_ram = im;
    if (st >= 0x17)
        return;
    if (flaw == 18 && st == 5)
        st = 20 + 1000; /* state 5 steps */
    switch (st) {
    case 0:
    case 1:
        if (st == 0) {
            if (r[0xAC] != 3) { /* PS1-layout */
                event(FTG_22A8, REC, 0, 0);
                if (flaw != 19)
                    r[0xB] = 0; /* PS1-layout */
                r[9] = (u8)(r[9] + 1); /* PS1-layout */
            }
            if (flaw == 3)
                return;
        }
        v56 = rd16(r + 0x56); /* PS1-layout */
        wr16(r + 0x56, flaw == 1 ? v56 : flaw == 2 ? (v56 & 0xFF) : (v56 & 0xFFF)); /* PS1-layout */
        if (flaw == 4 ? (((u32)~(s32)(s8)im[A_3962]) >> 31) == 0 : (((u32)~(s32)(s8)im[A_3962]) >> 31) != 0)
            return;
        event(FTG_53A08, flaw == 5 ? 1 : 0, flaw == 6 ? (s32)(u32)r[0xC] : (s32)(s8)r[0xC], 0); /* PS1-layout */
        h = 1;
        break;
    case 2:
        w = rd32(im + A_98A58);
        if (w & (flaw == 7 ? 0x04000000u : 0x08000000u))
            return;
        if ((s8)im[A_STAGE] != (flaw == 9 ? 0x13 : 0x12) || (s8)r[0xC] != 0 || (flaw != 10 && (w & 0xFF) != 0)) { /* PS1-layout */
            h = 1;
            break;
        }
        r[9] = flaw == 8 ? 0x15 : 0x14; /* PS1-layout */
        return;
    case 4:
        if (((u32)~(s32)(s8)im[A_3962] >> 31) != 0)
            return;
        if (flaw != 11)
            p[0xBD] = (u8)(p[0xBD] & 0xBF); /* PS1-layout */
        p[0] = (u8)(p[0] | (flaw == 12 ? 4 : 2)); /* PS1-layout */
        if (flaw == 17 ? r[0xAC] == 3 : r[0xAC] != 3) { /* PS1-layout */
            r[8] = 1; /* PS1-layout */
            r[9] = 0; /* PS1-layout */
        }
        return;
    case 20:
        r[0] = (u8)(r[0] & (flaw == 15 ? 0xFB : 0xFD)); /* PS1-layout */
        r[9] = (u8)(r[9] + 1); /* PS1-layout */
        return;
    case 3:
    case 21:
        event(K_CAMEND, 0, 0, 0);
        h = flaw != 16;
        if (!h)
            return;
        break;
    case 22:
        if (((u32)~(s32)(s8)im[A_3962] >> 31) != 0)
            return;
        p[0xBD] = (u8)(p[0xBD] & 0xBF); /* PS1-layout */
        event(FTG_DA8C, flaw == 13 ? 0x239 : 0x238, 0, 0);
        if (flaw != 14)
            p[0] = (u8)(p[0] | 2); /* PS1-layout */
        event(K_31824, REC, 0, 0);
        if (flaw == 14)
            p[0] = (u8)(p[0] | 2); /* PS1-layout */
        return;
    case 1020: /* flaw 18 */
        r[9] = (u8)(r[9] + 1); /* PS1-layout */
        return;
    default:
        return;
    }
    if (h)
        r[9] = (u8)(r[9] + 1); /* PS1-layout */
}

typedef void StepFn(StgRec *);

static int run_case(const char *what, const char *fn, StepFn *step, u32 seed, unsigned t, unsigned seen[NFLAW + 1]) {
    FtGenHook *old_gen = ft_gen_hook;
    FtFree *old_free = ft_hook_Pool_defer_class20_free;
    FtVoidHook *old_camera = ft_hook_camera_end_restore;
    u32 k, s = seed * 2654435761u + 977u;
    int ok = 1;
    unsigned f;
    u8 *r, *p;
    static const u8 st[] = {0, 1, 2, 3, 4, 20, 21, 22, 5, 6, 19, 23, 0xFF, 0, 1, 2, 4, 22, 0x16, 17};
    static const u8 gate[] = {0x00, 0x7F, 0x80, 0xFF, 0x01, 0xC0};
    static const u8 stage[] = {0x12, 0x12, 0x13, 0x00, 0x92, 0x12};
    static const u8 ac[] = {3, 0, 3, 7, 0xFF};
    static const u8 c0c[] = {0, 0, 1, 0x80, 0xFF, 5};
    static const u32 w98[] = {0, 0x08000000u, 0x04000000u, 0x01, 0x80, 0x0800FF00u, 0xFF00u, 0x04000001u};

    memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
    for (k = 0; k < SZ_R; k++) {
        s = s * 1664525u + 1013904223u;
        ps1ram[REC + k] = (u8)(s >> 16);
    }
    for (k = 0; k < SZ_P; k++) {
        s = s * 1664525u + 1013904223u;
        ps1ram[PLO + k] = (u8)(s >> 16);
    }
    ps1ram[REC + 9] = st[t % sizeof st];
    s = s * 1664525u + 1013904223u;
    ps1ram[A_3962] = gate[(s >> 20) % sizeof gate];
    s = s * 1664525u + 1013904223u;
    ps1ram[A_STAGE] = stage[(s >> 20) % sizeof stage];
    s = s * 1664525u + 1013904223u;
    ps1ram[REC + 0xAC] = ac[(s >> 20) % sizeof ac];
    s = s * 1664525u + 1013904223u;
    ps1ram[REC + 0xC] = c0c[(s >> 20) % sizeof c0c];
    s = s * 1664525u + 1013904223u;
    wr32(ps1ram + A_98A58, w98[(s >> 20) % (sizeof w98 / sizeof w98[0])]);
    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);

    memcpy(img, keep_ram, PS1_RAM_SIZE);
    model(img, &mlog, 0);

    clog.n = 0;
    curlog = &clog;
    cur_ram = ps1ram;
    ft_gen_hook = gen;
    ft_hook_Pool_defer_class20_free = hook31824;
    ft_hook_camera_end_restore = hookcam;
    step((StgRec *)(ps1ram + REC));
    ft_gen_hook = old_gen;
    ft_hook_Pool_defer_class20_free = old_free;
    ft_hook_camera_end_restore = old_camera;

    if (clog.n != mlog.n || memcmp(clog.c, mlog.c, sizeof(Call) * (size_t)(mlog.n < MAXCALL ? mlog.n : MAXCALL)) != 0) {
        fprintf(stderr, "%s (%s, seed %u): the call log differs (%d calls, model %d)\n", fn, what, seed, clog.n, mlog.n);
        ok = 0;
    }
    if (memcmp(ps1ram, img, PS1_RAM_SIZE) != 0) {
        for (k = 0; k < PS1_RAM_SIZE; k++)
            if (ps1ram[k] != img[k]) {
                fprintf(stderr, "%s (%s, seed %u): first difference at ram 0x%X: got 0x%02X, want 0x%02X\n", fn, what, seed, k, ps1ram[k], img[k]);
                break;
            }
        ok = 0;
    }
    if (memcmp(keep_scr, g_scratch, PS1_SCRATCH_SIZE) != 0) {
        fprintf(stderr, "%s (%s): a scratchpad store\n", fn, what);
        ok = 0;
    }

    /* (2) by construction, on the C's result (the initial image is keep_ram) */
    r = ps1ram + REC;
    p = ps1ram + PLO;
    {
        u32 s9 = keep_ram[REC + 9];
        int neg = (s8)keep_ram[A_3962] < 0; /* Camera_is_blending answers 0 */
        u32 w = rd32(keep_ram + A_98A58);
        int same = memcmp(ps1ram, keep_ram, PS1_RAM_SIZE) == 0;
        int good = 1;

        if (s9 >= 0x17 || (s9 >= 5 && s9 <= 19)) {
            good = same && clog.n == 0;
        } else if (s9 == 0 || s9 == 1) {
            u32 steps = (s9 == 0 && keep_ram[REC + 0xAC] != 3) ? 1u : 0u;

            good = rd16(r + 0x56) == (rd16(keep_ram + REC + 0x56) & 0xFFF) && (neg ? r[9] == (u8)(s9 + steps + 1) && clog.n == (int)steps + 1 : r[9] == (u8)(s9 + steps) && clog.n == (int)steps) && /* PS1-layout */
                   (steps == 0 || r[0xB] == 0); /* PS1-layout */
        } else if (s9 == 2) {
            if (w & 0x08000000u)
                good = same && clog.n == 0;
            else if ((s8)keep_ram[A_STAGE] == 0x12 && (s8)keep_ram[REC + 0xC] == 0 && (w & 0xFF) == 0)
                good = r[9] == 0x14 && clog.n == 0; /* PS1-layout */
            else
                good = r[9] == 3 && clog.n == 0; /* PS1-layout */
        } else if (s9 == 3 || s9 == 21) {
            good = r[9] == (u8)(s9 + 1) && clog.n == 1; /* PS1-layout */
        } else if (s9 == 20) {
            good = r[9] == 21 && r[0] == (keep_ram[REC] & 0xFD) && clog.n == 0; /* PS1-layout */
        } else if (s9 == 4) {
            if (!neg)
                good = same && clog.n == 0;
            else
                good = p[0xBD] == (keep_ram[PLO + 0xBD] & 0xBF) && p[0] == (keep_ram[PLO] | 2) && clog.n == 0 && /* PS1-layout */
                       (keep_ram[REC + 0xAC] == 3 ? r[8] == keep_ram[REC + 8] && r[9] == 4 : r[8] == 1 && r[9] == 0); /* PS1-layout */
        } else if (s9 == 22) {
            if (!neg)
                good = same && clog.n == 0;
            else
                good = p[0xBD] == (keep_ram[PLO + 0xBD] & 0xBF) && p[0] == (keep_ram[PLO] | 2) && clog.n == 2 && clog.c[0].kind == FTG_DA8C && clog.c[0].v[0] == 0x238 && /* PS1-layout */
                       clog.c[1].kind == K_31824 && clog.c[1].v[0] == REC && r[9] == 22; /* PS1-layout */
        }
        if (!good) {
            fprintf(stderr, "%s (%s, seed %u): by construction: a field is wrong (state %u)\n", fn, what, seed, s9);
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

void functest_st12_Stg_intro_step(void) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    u8 old_scr[PS1_SCRATCH_SIZE];
    unsigned i, f, seen[NFLAW + 1] = {0};
    u32 k;

    FT_CHECK(old_ram != NULL);
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(old_scr, g_scratch, PS1_SCRATCH_SIZE);
    for (k = 0; k < PS1_RAM_SIZE; k++)
        pat_ram[k] = (u8)((k * 2654435761u) >> 24);
    for (i = 0; i < 1600; i++) {
        char name[32];

        snprintf(name, sizeof name, "case %u", i);
        FT_CHECK(run_case(name, "st12 Stg_intro_step", st12__Stg_intro_step, 0x7000u + i * 7u, i, seen));
        FT_CHECK(run_case(name, "st03 Stg_intro_step", st03__Stg_intro_step, 0x9000u + i * 11u, i, NULL));
        FT_CHECK(run_case(name, "st10 Stg_intro_step", st10__Stg_intro_step, 0xB000u + i * 13u, i, NULL));
        FT_CHECK(run_case(name, "st1b Stg_intro_step", st1b__Stg_intro_step, 0xD000u + i * 17u, i, NULL));
    }
    for (f = 1; f <= NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "st12 Stg_intro_step: the model-only control %u differs from the asm on %u cases\n", f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, old_scr, PS1_SCRATCH_SIZE);
    free(old_ram);
}

/* st13 Stg_intro_step (inherited FAKEMATCH) has its own registry row: the same cases, run on their own. */
/* A fixture must return the hooks its caller supplied, including non-NULL hooks. */
static long long intro_gen_sentinel(int kind, long long a, long long b, long long c) {
    (void)kind; (void)a; (void)b; (void)c; FT_CHECK(0); return 0;
}
static void intro_free_sentinel(u8 *rec) { (void)rec; FT_CHECK(0); }
static void intro_camera_sentinel(void) { FT_CHECK(0); }

void functest_st13_Stg_intro_step(void) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    u8 old_scr[PS1_SCRATCH_SIZE];
    FtGenHook *old_gen = ft_gen_hook;
    FtFree *old_free = ft_hook_Pool_defer_class20_free;
    FtVoidHook *old_camera = ft_hook_camera_end_restore;
    unsigned i;
    u32 k;

    FT_CHECK(old_ram != NULL);
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(old_scr, g_scratch, PS1_SCRATCH_SIZE);
    for (k = 0; k < PS1_RAM_SIZE; k++)
        pat_ram[k] = (u8)((k * 2654435761u) >> 24);
    ft_gen_hook = intro_gen_sentinel;
    ft_hook_Pool_defer_class20_free = intro_free_sentinel;
    ft_hook_camera_end_restore = intro_camera_sentinel;
    for (i = 0; i < 1600; i++) {
        char name[32];

        snprintf(name, sizeof name, "case %u", i);
        FT_CHECK(run_case(name, "st13 Stg_intro_step", st13__Stg_intro_step, 0xF000u + i * 19u, i, NULL));
        FT_CHECK(ft_gen_hook == intro_gen_sentinel);
        FT_CHECK(ft_hook_Pool_defer_class20_free == intro_free_sentinel);
        FT_CHECK(ft_hook_camera_end_restore == intro_camera_sentinel);
    }
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, old_scr, PS1_SCRATCH_SIZE);
    FT_CHECK(memcmp(ps1ram, old_ram, PS1_RAM_SIZE) == 0);
    FT_CHECK(memcmp(g_scratch, old_scr, PS1_SCRATCH_SIZE) == 0);
    ft_gen_hook = old_gen;
    ft_hook_Pool_defer_class20_free = old_free;
    ft_hook_camera_end_restore = old_camera;
    free(old_ram);
}
