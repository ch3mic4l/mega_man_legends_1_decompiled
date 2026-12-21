/* DATA-OK: test fixtures, not game data. The hex literals are record offsets and values derived by hand from the asm. */
/* Equivalence test of the MATCHING `Stg_timed_retreat_step` of the st10 overlay (src/ovl/st10/npcs_and_shooters.c; the C symbol of the PC build is st10__Stg_timed_retreat_step) and of its
 * identical-asm twins with C: `func_801072D0` of st0c (st0c__Stg_timed_retreat_step) and `func_80105C0C` of st11 (st11__Stg_timed_retreat_step) (m7-stageasm15 r1). 212 bytes of asm, s0 = rec:
 *   if the halfword +0x32E == 0: byte +9 = 1; byte +0x336 = 0; byte +0x33B = 0; return.
 *   else: t = (s8)byte +0x330. t == 0: Sound_queue_command_at(0xDB, &rec->pos (+0x14)), t = 0x30; else t -= 1. byte +0x330 = t (stored before Position_add_rotated_offset runs).
 *   Position_add_rotated_offset(&pos (+0x14), &fix (+0x1C), (s16)+0x56 + 0x800, (s16)+0x44, 0, 0).
 *   if (Contact_move_actor(rec) & 0x3000) == 0: v = Record_height_probe(rec); halfword +0x16 = v; word +0x20 = v << 16.
 *   halfword +0x32E (= s1 + 0x46, s1 = rec + 0x2E8) = +0x32E - 1. Return.
 *
 * Expectations. (1) `model()`: the asm above in its order on an image of ps1ram, the callees as **recording doubles** (wraps.h: ft_hook_Sound_queue_command_at, ft_hook_Position_add_rotated_offset,
 * ft_hook_Contact_move_actor, ft_hook_Record_height_probe; test doubles of pc_functest only): one log record per call (callee, arguments with pointers as RAM offsets, a snapshot of the record at
 * the call). The C's call log and the whole of ps1ram afterwards equal the model's. (2) By construction (independent of the model): the fields each path leaves. Model-only controls
 * (each must differ from the asm model on at least three cases): sound 0xDC; reload 0x2F; the timer test `<= 0`; the halfword +0x32E tested as a byte; the mask 0x1000; the +0x20 store
 * without the shift; angle without +0x800; idle path clearing +0x33A instead of +0x33B; idle path setting +9 to 0; the timer not counted down; the counter counted down by 2; +0x44 sent as
 * the angle. */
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

void st10__Stg_timed_retreat_step(StgRec *rec);
void st0c__Stg_timed_retreat_step(StgRec *rec);
void st11__Stg_timed_retreat_step(StgRec *rec);

#define REC 0x001F0000u
#define SZ_R 0x340u
#define NFLAW 12
#define MAXCALL 5
#define K_SND 1
#define K_MOVE 2
#define K_PROBE 3
#define K_ANG 4

typedef struct {
    int kind;
    long long v[6];
    u8 rec[SZ_R];
} Call;
typedef struct {
    int n;
    Call c[MAXCALL];
} Log;

static Log mlog, clog;
static Log *curlog;
static u8 img[PS1_RAM_SIZE], keep_ram[PS1_RAM_SIZE], alt[PS1_RAM_SIZE];
static u8 keep_scr[PS1_SCRATCH_SIZE];
static s32 ret_probe, ret_ang;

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

static void event(Log *l, const u8 *ram, int kind, long long a, long long b, long long c, long long d, long long e, long long f) {
    Call *k;

    if (l->n < MAXCALL) {
        k = &l->c[l->n];
        memset(k, 0, sizeof *k);
        k->kind = kind;
        k->v[0] = a; k->v[1] = b; k->v[2] = c; k->v[3] = d; k->v[4] = e; k->v[5] = f;
        memcpy(k->rec, ram + REC, SZ_R);
    }
    l->n++;
}

static void h_snd(s16 id, void *pos) { event(curlog, ps1ram, K_SND, id, hoff(pos), 0, 0, 0, 0); }
static void h_move(s16 *pos, s32 *fix, s32 ang, s32 a, s32 b, s32 c) { event(curlog, ps1ram, K_MOVE, hoff(pos), hoff(fix), ang, a, b, c); }
static s32 h_probe(u8 *rec) { event(curlog, ps1ram, K_PROBE, hoff(rec), 0, 0, 0, 0, 0); return ret_probe; }
static s32 h_ang(u8 *rec) { event(curlog, ps1ram, K_ANG, hoff(rec), 0, 0, 0, 0, 0); return ret_ang; }

/* the asm, on the image `ram`, with the model-only control `flaw` */
static void model(u8 *ram, Log *l, int flaw) {
    u8 *r = ram + REC;
    s32 t, v;
    /* PS1-layout: rec +0x32E */
    u32 cnt = rd16(r + 0x32E);

    l->n = 0;
    if (flaw == 4)
        cnt &= 0xFF;
    if (cnt == 0) {
        r[9] = (u8)(flaw == 9 ? 0 : 1); /* PS1-layout */
        r[0x336] = 0; /* PS1-layout */
        r[flaw == 8 ? 0x33A : 0x33B] = 0; /* PS1-layout */
        return;
    }
    t = (s8)r[0x330]; /* PS1-layout */
    if (flaw == 3 ? t <= 0 : t == 0) {
        event(l, ram, K_SND, flaw == 1 ? 0xDC : 0xDB, REC + 0x14, 0, 0, 0, 0);
        t = flaw == 2 ? 0x2F : 0x30;
    } else if (flaw != 10) {
        t = t - 1;
    }
    r[0x330] = (u8)t; /* PS1-layout */
    {
        /* PS1-layout: rec +0x56, +0x44 */
        s32 a56 = (s16)rd16(r + 0x56), a44 = (s16)rd16(r + 0x44);

        event(l, ram, K_MOVE, REC + 0x14, REC + 0x1C, flaw == 7 ? a56 : flaw == 12 ? a44 : a56 + 0x800, a44, 0, 0);
    }
    event(l, ram, K_PROBE, REC, 0, 0, 0, 0, 0);
    if (((u32)ret_probe & (flaw == 5 ? 0x1000u : 0x3000u)) == 0) {
        event(l, ram, K_ANG, REC, 0, 0, 0, 0, 0);
        v = ret_ang;
        wr16(r + 0x16, (u32)v); /* PS1-layout */
        wr32(r + 0x20, flaw == 6 ? (u32)v : (u32)v << 16); /* PS1-layout */
    }
    /* PS1-layout: rec +0x32E */
    wr16(r + 0x32E, rd16(r + 0x32E) - (flaw == 11 ? 2u : 1u)); /* PS1-layout */
}

typedef void StepFn(StgRec *);

static int run_case(const char *what, const char *fn, StepFn *step, u32 seed, unsigned t, unsigned seen[NFLAW + 1]) {
    u32 k, s = seed * 2654435761u + 977u;
    int ok = 1;
    unsigned f;
    static const u16 cnt[] = {0, 1, 2, 0x100, 0x8000, 0xFFFF, 5, 0x101};
    static const u8 tm[] = {0, 1, 0x30, 0x80, 0xFF, 0x7F, 5, 0};
    static const u32 pr[] = {0, 0x1000, 0x2000, 0x3000, 0x4000, 0x8000, 0xFFFF0000u, 0xFFFFCFFFu, 0};
    static const u32 an[] = {0, 1, 0x7FFF, 0x8000, 0xFFFF, 0x12345, 0xFFFFFFF0u, 0x10000, 1u << 31};

    memcpy(ps1ram, keep_ram, PS1_RAM_SIZE);
    for (k = 0; k < SZ_R; k++) {
        s = s * 1664525u + 1013904223u;
        ps1ram[REC + k] = (u8)(s >> 16);
    }
    s = s * 1664525u + 1013904223u;
    wr16(ps1ram + REC + 0x32E, cnt[(s >> 20) % (sizeof cnt / sizeof cnt[0])]);
    s = s * 1664525u + 1013904223u;
    ps1ram[REC + 0x330] = tm[(s >> 20) % sizeof tm];
    s = s * 1664525u + 1013904223u;
    ret_probe = (s32)pr[(s >> 20) % (sizeof pr / sizeof pr[0])];
    s = s * 1664525u + 1013904223u;
    ret_ang = (s32)an[(s >> 20) % (sizeof an / sizeof an[0])];
    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);

    memcpy(img, keep_ram, PS1_RAM_SIZE);
    curlog = &mlog;
    model(img, &mlog, 0);

    clog.n = 0;
    curlog = &clog;
    ft_hook_Sound_queue_command_at = h_snd;
    ft_hook_Position_add_rotated_offset = h_move;
    ft_hook_Contact_move_actor = h_probe;
    ft_hook_Record_height_probe = h_ang;
    step((StgRec *)(ps1ram + REC));
    ft_hook_Sound_queue_command_at = NULL;
    ft_hook_Position_add_rotated_offset = NULL;
    ft_hook_Contact_move_actor = NULL;
    ft_hook_Record_height_probe = NULL;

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
    {
        const u8 *r = ps1ram + REC, *o = keep_ram + REC;
        /* PS1-layout: rec +0x32E */
        u32 c0 = rd16(o + 0x32E);
        int good = 1;

        if (c0 == 0) {
            good = r[9] == 1 && r[0x336] == 0 && r[0x33B] == 0 && clog.n == 0 && /* PS1-layout */
                   /* PS1-layout: rec +0, +10, +0x337, +0x33C */
                   memcmp(r, o, 9) == 0 && memcmp(r + 10, o + 10, 0x336 - 10) == 0 && memcmp(r + 0x337, o + 0x337, 4) == 0 && memcmp(r + 0x33C, o + 0x33C, SZ_R - 0x33C) == 0; /* PS1-layout */
        } else {
            int snd = (s8)o[0x330] == 0; /* PS1-layout */
            int ang = ((u32)ret_probe & 0x3000u) == 0;
            int calls = 2 + snd + ang;

            good = rd16(r + 0x32E) == ((c0 - 1) & 0xFFFF) && r[0x330] == (u8)(snd ? 0x30 : o[0x330] - 1) && clog.n == calls && /* PS1-layout */
                   /* PS1-layout: rec +0x56 */
                   clog.c[snd].kind == K_MOVE && clog.c[snd].v[2] == (s16)rd16(o + 0x56) + 0x800 &&
                   (!snd || (clog.c[0].kind == K_SND && clog.c[0].v[0] == 0xDB && clog.c[0].v[1] == REC + 0x14)) &&
                   (!ang || (rd16(r + 0x16) == ((u32)ret_ang & 0xFFFF) && rd32(r + 0x20) == (u32)ret_ang << 16)) && /* PS1-layout */
                   (ang || (rd16(r + 0x16) == rd16(o + 0x16) && rd32(r + 0x20) == rd32(o + 0x20))) && r[9] == o[9]; /* PS1-layout */
        }
        if (!good) {
            fprintf(stderr, "%s (%s, seed %u): by construction: a field is wrong (count 0x%X)\n", fn, what, seed, c0);
            ok = 0;
        }
    }

    if (seen)
        for (f = 1; f <= NFLAW; f++) {
            static Log al;

            memcpy(alt, keep_ram, PS1_RAM_SIZE);
            curlog = &al;
            model(alt, &al, f);
            if (memcmp(alt, img, PS1_RAM_SIZE) != 0 || al.n != mlog.n || memcmp(al.c, mlog.c, sizeof(Call) * (size_t)(mlog.n < MAXCALL ? mlog.n : MAXCALL)) != 0)
                seen[f]++;
        }
    (void)t;
    return ok;
}

void functest_st10_Stg_timed_retreat_step(void) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    u8 old_scr[PS1_SCRATCH_SIZE];
    unsigned i, f, seen[NFLAW + 1] = {0};
    u32 k;

    FT_CHECK(old_ram != NULL);
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(old_scr, g_scratch, PS1_SCRATCH_SIZE);
    for (k = 0; k < PS1_RAM_SIZE; k++)
        keep_ram[k] = (u8)((k * 2654435761u) >> 24);
    for (i = 0; i < 800; i++) {
        char name[32];

        snprintf(name, sizeof name, "case %u", i);
        FT_CHECK(run_case(name, "st10 Stg_timed_retreat_step", st10__Stg_timed_retreat_step, 0x7000u + i * 7u, i, seen));
        FT_CHECK(run_case(name, "st0c Stg_timed_retreat_step", st0c__Stg_timed_retreat_step, 0x9000u + i * 11u, i, NULL));
        FT_CHECK(run_case(name, "st11 Stg_timed_retreat_step", st11__Stg_timed_retreat_step, 0xB000u + i * 13u, i, NULL));
    }
    for (f = 1; f <= NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "st10 Stg_timed_retreat_step: the model-only control %u differs from the asm on %u cases\n", f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    FT_CHECK(ft_hook_Sound_queue_command_at == NULL && ft_hook_Position_add_rotated_offset == NULL);
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, old_scr, PS1_SCRATCH_SIZE);
    free(old_ram);
}
