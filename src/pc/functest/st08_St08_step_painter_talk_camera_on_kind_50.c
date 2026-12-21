/* DATA-OK: test fixtures, not game data. The hex literals are record offsets and values derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `St08_step_painter_talk_camera_on_kind_50` of the st08 overlay (src/ovl/st08/walkers_and_painter.c; the C symbol of the PC build is st08__St08_step_painter_talk_camera_on_kind_50), 464 bytes. A per-frame state
 * machine on the byte at +0xA of its record (s0), with the player record s1 = Player_work. The asm, in order:
 *   0: t = St08_find_actor_kind_50() (the first of the 16 pool slots of 0x3C0 bytes at D_8009F108 whose byte +0 is not 0 and byte +2 is 0x50; the slot after the last when none); the words
 *      (s16 t+0x14) + 0x20, (s16 t+0x16) - 0x79, (s16 t+0x18) + 0x18 on the stack; Camera_move_start_scene_hold(words, 0x107, (s16 t+0x56) - 0x800, 0x12); byte s1[0] &= 0xFD;
 *      byte +0 &= 0xFD; byte +0xA += 1 (read again after the call).
 *   1: if Camera_is_blending() == 0: Player_post_request(rec + 0x14, 1, 0, 0x14); byte +0xA += 1.
 *   2: if (s8)D_800987B0[0] == 0: Camera_move_end_scene_restore(); byte s1[0] |= 2; byte +0 |= 2; byte +0xA += 1.
 *   3: if Camera_is_blending() == 0: D_800B526D &= 0xBF; byte +0x35A = 0;
 *      byte +0x358 = St08_painter_animation_ids[0]; byte +0x359 = St08_painter_animation_counts[2 * byte +0x35A]; Actor_anim_select_yaw_pose(rec, byte +0x358, 0)
 *      (the byte +0x359 is stored in the delay slot, before the callee runs); byte +0xA = 0; byte +9 -= 1.
 *   every other state: nothing.
 *
 * Expectations. (1) `model()`: the asm above in its order on an image of ps1ram, the callees as **recording doubles** (wraps.h: the generic hook `ft_gen_hook` for Actor_anim_select_yaw_pose and
 * Player_post_request, `ft_hook_camera_hold` and `ft_hook_camera_end_restore`; test doubles of pc_functest only): one log record per call (callee, arguments with pointers as RAM offsets, the three
 * words of the camera target read through the pointer, a snapshot of the record and the player at the call). St08_find_actor_kind_50 and Camera_is_blending run for real (the pool in ps1ram; the byte
 * Camera_blend_ticks: Camera_is_blending answers 0 when it is negative). The C's call log, and the whole of ps1ram and the scratchpad afterwards, must equal the model's. (2) By construction (independent
 * of the model): the fields each state leaves. Model-only controls (each must differ from the asm model on at least three cases): the offsets 0x21, -0x78, 0x19 of the camera target; its yaw
 * -0x801, distance 0x108, pitch 0x13; its y read unsigned; the pool search without the byte +2 test, taking the last match instead of the first; state 0 masking 0xFB of the player, not
 * clearing the record's bit, not stepping; state 1 with its test inverted, its second argument 2, not stepping; state 2 with its test inverted, setting 4 in the player, not setting the
 * record's bit; state 3 not clearing the 0x40 bit, reading the table at 1E, not decrementing the byte +9, leaving the state 1; state 4 stepping. */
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

void st08__St08_step_painter_talk_camera_on_kind_50(StgRec *rec);

#define REC 0x001F0000u
#define SZ_R 0x400u /* the record bytes the function touches lie below +0x35B */
#define PLO 0x000B51B0u /* Player_work */
#define SZ_P 0x100u /* the player bytes the function touches lie below +0xC0 */
#define A_3962 0x000A3962u /* Camera_blend_ticks: Camera_is_blending's byte */
#define A_87B0 0x000987B0u /* D_800987B0 */
#define A_526D 0x000B526Du /* D_800B526D */
#define A_3B1C 0x00113B1Cu /* St08_painter_animation_ids */
#define A_3B1D 0x00113B1Du /* St08_painter_animation_counts */
#define POOL 0x0009F108u /* D_8009F108 */
#define SLOT 0x3C0u
#define NSLOT 16u
#define NFLAW 23
#define MAXCALL 3
#define K_HOLD 190 /* the log kind of Camera_move_start_scene_hold (own hook) */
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

static u32 rd16(const u8 *p) { u16 h; memcpy(&h, p, 2); return h; }

static u32 hoff(const void *p) {
    const u8 *b = (const u8 *)p;

    if (b == NULL)
        return 0;
    return (b >= ps1ram && b < ps1ram + PS1_RAM_SIZE) ? (u32)(b - ps1ram) : 0xFFFFFFFFu;
}

static long long pk(u32 lo, u32 hi) {
    uint64_t h = hi;

    return (long long)((uint64_t)lo | (h << 32));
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
    else
        event(kind, (u32)a & 0x1FFFFFFFu, b, c);
    return 0;
}
static void hookhold(s32 *w, s32 dist, s32 yaw, s32 pitch) {
    event(K_HOLD, pk((u32)w[0], (u32)w[1]), pk((u32)w[2], (u32)dist), pk((u32)yaw, (u32)pitch));
}
static void hookcam(void) { event(K_CAMEND, 0, 0, 0); }

/* the pool slot St08_find_actor_kind_50 answers, as an offset in ps1ram; flaw 20: the byte +2 not tested, 21: the last match */
static u32 find(const u8 *im, unsigned flaw) {
    u32 i, o = POOL, last = 0xFFFFFFFFu;

    for (i = 0; i < NSLOT; i++, o += SLOT) {
        int m = flaw == 20 ? im[o] != 0 : (im[o] != 0 && im[o + 2] == 0x50);

        if (m) {
            if (flaw != 21)
                return o;
            last = o;
        }
    }
    return last != 0xFFFFFFFFu ? last : o;
}

/* the asm on the image `im`; flaw 0 is the asm, 1.. the model-only controls */
static void model(u8 *im, Log *l, unsigned flaw) {
    u8 *r = im + REC, *p = im + PLO;
    int neg = (s8)im[A_3962] < 0; /* Camera_is_blending answers 0 */
    u32 t;
    s32 x, y, z, yaw;

    l->n = 0;
    curlog = l;
    cur_ram = im;
    switch (r[0xA]) { /* PS1-layout: every offset of r and p is that of the asm above */
    case 0:
        t = find(im, flaw);
        x = (s16)rd16(im + t + 0x14) + (flaw == 1 ? 0x21 : 0x20);
        y = (flaw == 23 ? (s32)rd16(im + t + 0x16) : (s16)rd16(im + t + 0x16)) - (flaw == 2 ? 0x78 : 0x79);
        z = (s16)rd16(im + t + 0x18) + (flaw == 3 ? 0x19 : 0x18);
        yaw = (s16)rd16(im + t + 0x56) - (flaw == 4 ? 0x801 : 0x800);
        event(K_HOLD, pk((u32)x, (u32)y), pk((u32)z, flaw == 5 ? 0x108 : 0x107), pk((u32)yaw, flaw == 6 ? 0x13 : 0x12));
        p[0] = (u8)(p[0] & (flaw == 7 ? 0xFB : 0xFD)); /* PS1-layout */
        if (flaw != 8)
            r[0] = (u8)(r[0] & 0xFD); /* PS1-layout */
        if (flaw != 9)
            r[0xA] = (u8)(r[0xA] + 1); /* PS1-layout */
        break;
    case 1:
        if (flaw == 10 ? !neg : neg) {
            event(FTG_63BC8, REC + 0x14, flaw == 11 ? 2 : 1, pk(0, 0x14));
            if (flaw != 12)
                r[0xA] = (u8)(r[0xA] + 1); /* PS1-layout */
        }
        break;
    case 2:
        if (flaw == 13 ? (s8)im[A_87B0] != 0 : (s8)im[A_87B0] == 0) {
            event(K_CAMEND, 0, 0, 0);
            p[0] = (u8)(p[0] | (flaw == 14 ? 4 : 2)); /* PS1-layout */
            if (flaw != 15)
                r[0] = (u8)(r[0] | 2); /* PS1-layout */
            r[0xA] = (u8)(r[0xA] + 1); /* PS1-layout */
        }
        break;
    case 3:
        if (neg) {
            if (flaw != 16)
                im[A_526D] = (u8)(im[A_526D] & 0xBF);
            r[0x35A] = 0; /* PS1-layout */
            r[0x358] = im[A_3B1C]; /* PS1-layout */
            r[0x359] = im[A_3B1D + (flaw == 17 ? 1u : 0u) + r[0x35A] * 2u]; /* PS1-layout */
            event(FTG_22A8, REC, r[0x358], 0); /* PS1-layout */
            r[0xA] = flaw == 19 ? 1 : 0; /* PS1-layout */
            if (flaw != 18)
                r[9] = (u8)(r[9] - 1); /* PS1-layout */
        }
        break;
    case 4:
        if (flaw == 22)
            r[0xA] = 5; /* PS1-layout */
        break;
    default:
        break;
    }
}

typedef void StepFn(StgRec *);

static int run_case(const char *what, const char *fn, StepFn *step, u32 seed, unsigned t, unsigned seen[NFLAW + 1]) {
    u32 k, i, s = seed * 2654435761u + 977u;
    int ok = 1;
    unsigned f;
    u8 *r, *p;
    static const u8 st[] = {0, 1, 2, 3, 0, 1, 2, 3, 4, 5, 0xFF, 0, 1, 2, 3, 0x80};
    static const u8 gate[] = {0x00, 0x7F, 0x80, 0xFF, 0x01, 0xC0};
    static const u8 g87[] = {0, 0, 1, 0x80, 0xFF, 0x7F};
    static const u8 f2v[] = {0x50, 0x50, 0x4F, 0xD0, 0x50, 0x00};

    memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
    for (k = 0; k < SZ_R; k++) {
        s = s * 1664525u + 1013904223u;
        ps1ram[REC + k] = (u8)(s >> 16);
    }
    for (k = 0; k < SZ_P; k++) {
        s = s * 1664525u + 1013904223u;
        ps1ram[PLO + k] = (u8)(s >> 16);
    }
    for (i = 0; i < NSLOT; i++) {
        u32 o = POOL + i * SLOT;

        for (k = 0; k < 0x60; k++) {
            s = s * 1664525u + 1013904223u;
            ps1ram[o + k] = (u8)(s >> 16);
        }
        s = s * 1664525u + 1013904223u;
        if ((s >> 20) % 3 == 0)
            ps1ram[o] = 0;
        s = s * 1664525u + 1013904223u;
        ps1ram[o + 2] = (t % 6 == 0) ? 0x4F : f2v[(s >> 20) % sizeof f2v];
    }
    ps1ram[REC + 0xA] = st[t % sizeof st];
    s = s * 1664525u + 1013904223u;
    ps1ram[A_3962] = gate[(s >> 20) % sizeof gate];
    s = s * 1664525u + 1013904223u;
    ps1ram[A_87B0] = g87[(s >> 20) % sizeof g87];
    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);

    memcpy(img, keep_ram, PS1_RAM_SIZE);
    model(img, &mlog, 0);

    clog.n = 0;
    curlog = &clog;
    cur_ram = ps1ram;
    ft_gen_hook = gen;
    ft_hook_camera_hold = hookhold;
    ft_hook_camera_end_restore = hookcam;
    step((StgRec *)(ps1ram + REC));
    ft_gen_hook = NULL;
    ft_hook_camera_hold = NULL;
    ft_hook_camera_end_restore = NULL;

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
        u32 s0 = keep_ram[REC + 0xA];
        int neg = (s8)keep_ram[A_3962] < 0;
        int same = memcmp(ps1ram, keep_ram, PS1_RAM_SIZE) == 0;
        int good = 1;

        if (s0 > 3) {
            good = same && clog.n == 0;
        } else if (s0 == 0) {
            u32 q = find(keep_ram, 0);

            good = clog.n == 1 && clog.c[0].kind == K_HOLD && r[0xA] == 1 && r[0] == (keep_ram[REC] & 0xFD) && p[0] == (keep_ram[PLO] & 0xFD) && /* PS1-layout */
                   (u32)clog.c[0].v[0] == (u32)((s16)rd16(keep_ram + q + 0x14) + 0x20) && (u32)clog.c[0].v[1] == (u32)((s16)rd16(keep_ram + q + 0x18) + 0x18) &&
                   (u32)(clog.c[0].v[0] >> 32) == (u32)((s16)rd16(keep_ram + q + 0x16) - 0x79) && (u32)(clog.c[0].v[2]) == (u32)((s16)rd16(keep_ram + q + 0x56) - 0x800) &&
                   (u32)(clog.c[0].v[1] >> 32) == 0x107 && (u32)(clog.c[0].v[2] >> 32) == 0x12;
        } else if (s0 == 1) {
            good = neg ? (clog.n == 1 && clog.c[0].kind == FTG_63BC8 && clog.c[0].v[0] == REC + 0x14 && clog.c[0].v[1] == 1 && r[0xA] == 2) : (same && clog.n == 0); /* PS1-layout */
        } else if (s0 == 2) {
            if ((s8)keep_ram[A_87B0] != 0)
                good = same && clog.n == 0;
            else
                good = clog.n == 1 && clog.c[0].kind == K_CAMEND && r[0xA] == 3 && r[0] == (keep_ram[REC] | 2) && p[0] == (keep_ram[PLO] | 2); /* PS1-layout */
        } else {
            if (!neg)
                good = same && clog.n == 0;
            else
                good = clog.n == 1 && clog.c[0].kind == FTG_22A8 && clog.c[0].v[0] == REC && clog.c[0].v[1] == keep_ram[A_3B1C] && clog.c[0].v[2] == 0 && /* PS1-layout */
                       ps1ram[A_526D] == (keep_ram[A_526D] & 0xBF) && r[0x35A] == 0 && r[0x358] == keep_ram[A_3B1C] && r[0x359] == keep_ram[A_3B1D] && r[0xA] == 0 && /* PS1-layout */
                       r[9] == (u8)(keep_ram[REC + 9] - 1); /* PS1-layout */
        }
        if (!good) {
            fprintf(stderr, "%s (%s, seed %u): by construction: a field is wrong (state %u)\n", fn, what, seed, s0);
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

void functest_st08_St08_step_painter_talk_camera_on_kind_50(void) {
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
        FT_CHECK(run_case(name, "st08 St08_step_painter_talk_camera_on_kind_50", st08__St08_step_painter_talk_camera_on_kind_50, 0x7000u + i * 7u, i, seen));
    }
    for (f = 1; f <= NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "st08 St08_step_painter_talk_camera_on_kind_50: the model-only control %u differs from the asm on %u cases\n", f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, old_scr, PS1_SCRATCH_SIZE);
    free(old_ram);
}
