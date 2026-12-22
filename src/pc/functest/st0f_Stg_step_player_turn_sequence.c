/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of symbols, record offsets and synthetic values. */
/* Equivalence test of the FUNCTIONAL / FAKEMATCH `Stg_step_player_turn_sequence` of the st0f overlay (src/ovl/st0f/area_spawns_and_near_actors.c; the C symbol of the PC build is
 * st0f__Stg_step_player_turn_sequence; m7-demfunc1). The expectation comes from the original asm (Stg_step_player_turn_sequence.s of the matching build's
 * split, 0x1B4 bytes, jump table jtbl_80100004), read instruction by instruction; P = Player_work, phase = byte +9 (lbu, 5 and above: none):
 *
 *   0: St0f_init_turn_sequence_actor(rec); byte +9 = (read again) + 1.   1: Stg_talk_npc_wait_select(rec) != 0: byte +9 = (read again) + 1.
 *   2: v = Bearing_step_yaw(rec + 0x14, P + 0x14, (s16) +0x56, (s16) +0x64); halfword +0x56 = ((read again, lhu) + v) & 0xFFF; (v << 16) == 0 and
 *      Camera_is_blending() == 0: d = Stg_select_city_hall_turn_dialogue(), Player_post_request(PS1 address of rec + 0x14, 3, 0, d), Actor_anim_select_yaw_pose(rec, 8, 0), byte +0xA =
 *      0, byte +9 = (read again) + 1.   3: (s8) D_800987B0[0] == 0: Camera_move_end_scene_restore(), byte +9 = (read again) + 1.
 *   4: v = Bearing_step_toward_angle((s16) halfword +0x348, (s16) +0x56, (s16) +0x64); +0x56 as in 2; (v << 16) == 0 and Camera_is_blending() == 0: byte P+0xBD &= 0xBF,
 *      byte P+0 |= 2, byte +9 = 1.   Then always Hit_queue_test(rec, 1, -1, 0).
 *
 * Every callee is a recording double (wraps.h: the overlay's three through FUNCTEST_OVL_DOUBLES, FTG_ST0F_3C28 / 3CD8 / 3E08; Bearing_step_toward_angle FTG_TURN1D5C,
 * Actor_anim_select_yaw_pose FTG_22A8, Player_post_request FTG_63BC8, Hit_queue_test FTG_51B68 through the generic hook; Bearing_step_yaw, Camera_is_blending and the camera through their
 * own hooks) logged with its arguments and a snapshot of the record's first 0x60 bytes and the player's first 0xC0; the scripted ones return scripted values
 * and each may rewrite byte +9 and halfword +0x56 (so both must be read again after a call). Two independent expectations: literal rows (by hand) and
 * `model()`, the asm in its order over an image of ps1ram, for a seeded sweep; model-only controls (`g_wrong` 1..16) must each be rejected. ps1ram and the
 * scratchpad are restored at the end and checked byte for byte. */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

void st0f__Stg_step_player_turn_sequence(StgRec *rec);

#define PLY 0x000B51B0u /* Player_work: Player_work */
#define REQ 0x000987B0u /* D_800987B0: the request record */
#define REC_A 0x001C0000u
#define RSNAP 0x60u
#define PSNAP 0xC0u

enum { K_TURN = 1, K_BUSY, K_CAM };

static u8 base[PS1_RAM_SIZE], expect[PS1_RAM_SIZE], saved[PS1_RAM_SIZE];
static u8 sbase[PS1_SCRATCH_SIZE], ssaved[PS1_SCRATCH_SIZE];
static unsigned g_wrong;

typedef struct {
    int kind;
    long long a, b, c, d;
    u8 rsnap[RSNAP], psnap[PSNAP];
} Call;
typedef struct {
    int n;
    Call e[8];
} Log;
static Log clog, mlog;
static Log *cur_log;
static u8 *cur_img;
static u32 cur_rec;

/* the doubles' script: return values, and per call number a rewrite of byte +9 and halfword +0x56 */
static s32 s_wait, s_turn, s_dlg, s_busy;
static u32 s_poke; /* bit n: call n rewrites */
static u8 s_f09[8];
static u16 s_f56[8];

static u16 rd16(const u8 *p) {
    u16 v;
    memcpy(&v, p, 2);
    return v;
}
static void wr16(u8 *p, u16 v) {
    memcpy(p, &v, 2);
}
static void wr32(u8 *p, u32 v) {
    memcpy(p, &v, 4);
}

static void log_call(int kind, long long a, long long b, long long c, long long d) {
    Log *l = cur_log;
    int n = l->n;

    if (n < 8) {
        l->e[n].kind = kind;
        l->e[n].a = a;
        l->e[n].b = b;
        l->e[n].c = c;
        l->e[n].d = d;
        memcpy(l->e[n].rsnap, cur_img + cur_rec, RSNAP);
        memcpy(l->e[n].psnap, cur_img + PLY, PSNAP);
        if ((s_poke >> n) & 1) {
            cur_img[cur_rec + 9] = s_f09[n];
            wr16(cur_img + cur_rec + 0x56, s_f56[n]);
        }
    }
    l->n++;
}
static long long ret_of(int kind) {
    if (kind == FTG_ST0F_3CD8)
        return s_wait;
    if (kind == FTG_ST0F_3E08)
        return s_dlg;
    if (kind == FTG_TURN1D5C || kind == K_TURN)
        return s_turn;
    if (kind == K_BUSY)
        return s_busy;
    return 0;
}
static long long off_of(long long p) {
    return (long long)((u8 *)(intptr_t)p - ps1ram);
}
static long long h_gen(int kind, long long a, long long b, long long c) {
    switch (kind) {
    case FTG_ST0F_3C28:
    case FTG_ST0F_3CD8:
    case FTG_22A8:
    case FTG_51B68:
        a = off_of(a);
        break;
    default:
        break;
    }
    log_call(kind, a, b, c, 0);
    return ret_of(kind);
}
static s32 h_turn(SVECTOR *a, SVECTOR *b, s16 base_ang, s32 lim) {
    log_call(K_TURN, (u8 *)a - ps1ram, (u8 *)b - ps1ram, base_ang, lim);
    return s_turn;
}
static u32 h_busy(void) {
    log_call(K_BUSY, 0, 0, 0, 0);
    return (u32)s_busy;
}
static void h_cam(void) {
    log_call(K_CAM, 0, 0, 0, 0);
}

static void step_angle(u8 *r, s32 v) {
    /* PS1-layout: record bytes at the asm's offsets (+0x56) */
    wr16(r + 0x56, (u16)((rd16(r + 0x56) + (u32)v) & (g_wrong == 4 ? 0x7FF : 0xFFF)));
}

/* the asm over `img` for the record at `rec` */
static void model(u8 *img, u32 rec) {
    /* PS1-layout: record and window bytes at the asm's offsets (r[9]) */
    u8 *r = img + rec, *p = img + PLY;
    u32 phase = r[9];
    u8 f09_0 = r[9];
    s32 v;

    /* PS1-layout: record bytes at the asm's offsets (+0x14, +0x56, +0x64) */
    cur_img = img;
    cur_rec = rec;
    cur_log = &mlog;
#define BUMP() (r[9] = (u8)((g_wrong == 16 ? f09_0 : r[9]) + 1))
    switch (phase) {
    /* PS1-layout: record bytes at the asm's offsets (+0x14, +0x56, +0x64) */
    case 0:
        log_call(FTG_ST0F_3C28, rec, 0, 0, 0);
        if (g_wrong != 1)
            BUMP();
        break;
    case 1:
        log_call(FTG_ST0F_3CD8, rec, 0, 0, 0);
        if ((s_wait != 0) != (g_wrong == 2))
            BUMP();
        break;
    case 2:
        log_call(K_TURN, rec + 0x14, PLY + (g_wrong == 3 ? 0x18 : 0x14), (s16)rd16(r + 0x56), (s16)rd16(r + 0x64));
        v = s_turn;
        step_angle(r, v);
        if ((g_wrong == 5 ? (u32)v : ((u32)v << 16)) != 0)
            break;
        if (g_wrong != 6) {
            log_call(K_BUSY, 0, 0, 0, 0);
            if (s_busy != 0)
                break;
        }
        /* PS1-layout: record bytes at the asm's offsets (+0x14, +0xA) */
        log_call(FTG_ST0F_3E08, 0, 0, 0, 0);
        log_call(FTG_63BC8, (s32)(PS1_KSEG0_BASE + rec + 0x14), g_wrong == 7 ? 2 : 3, (long long)((unsigned long long)(u32)s_dlg << 32), 0);
        log_call(FTG_22A8, rec, g_wrong == 8 ? 9 : 8, 0, 0);
        if (g_wrong != 9)
            r[0xA] = 0;
        BUMP();
        break;
    case 3:
        if ((s8)img[REQ + (g_wrong == 10 ? 1 : 0)] == 0) {
            log_call(K_CAM, 0, 0, 0, 0);
            BUMP();
        }
        /* PS1-layout: record bytes at the asm's offsets (+0x56, +0x64, +0xBD) */
        break;
    case 4:
        log_call(FTG_TURN1D5C, (s16)rd16(r + (g_wrong == 11 ? 0x34A : 0x348)), (s16)rd16(r + 0x56), (s16)rd16(r + 0x64), 0);
        v = s_turn;
        step_angle(r, v);
        if (((u32)v << 16) != 0)
            break;
        log_call(K_BUSY, 0, 0, 0, 0);
        if (s_busy != 0)
            break;
        p[0xBD] &= g_wrong == 12 ? 0x7F : 0xBF;
        p[0] |= g_wrong == 13 ? 4 : 2;
        r[9] = g_wrong == 14 ? 2 : 1;
        break;
    default:
        break;
    }
#undef BUMP
    log_call(FTG_51B68, rec, g_wrong == 15 ? 2 : 1, (long long)(u32)-1, 0);
}

static void fill(u32 seed) {
    u32 k, x = seed * 2654435761u + 17;

    for (k = 0; k < PS1_RAM_SIZE; k += 4) {
        x = x * 1664525u + 1013904223u;
        wr32(base + k, x);
    }
    for (k = 0; k < PS1_SCRATCH_SIZE; k += 4) {
        x = x * 1664525u + 1013904223u;
        wr32(sbase + k, x);
    }
}

static void run_c(u32 rec) {
    memcpy(ps1ram, base, PS1_RAM_SIZE);
    memcpy(g_scratch, sbase, PS1_SCRATCH_SIZE);
    clog.n = 0;
    cur_log = &clog;
    cur_img = ps1ram;
    cur_rec = rec;
    ft_gen_hook = h_gen;
    ft_hook_Bearing_step_yaw = h_turn;
    ft_hook_Camera_is_blending = h_busy;
    ft_hook_camera_end_restore = h_cam;
    st0f__Stg_step_player_turn_sequence((StgRec *)(ps1ram + rec));
    ft_gen_hook = NULL;
    ft_hook_Bearing_step_yaw = NULL;
    ft_hook_Camera_is_blending = NULL;
    ft_hook_camera_end_restore = NULL;
}
static int same_call(const Call *a, const Call *b) {
    return a->kind == b->kind && a->a == b->a && a->b == b->b && a->c == b->c && a->d == b->d && memcmp(a->rsnap, b->rsnap, RSNAP) == 0 &&
           memcmp(a->psnap, b->psnap, PSNAP) == 0;
}
static int same_log(void) {
    int k;

    if (clog.n != mlog.n)
        return 0;
    for (k = 0; k < clog.n && k < 8; k++)
        if (!same_call(&clog.e[k], &mlog.e[k]))
            return 0;
    return 1;
}
static int run_case(u32 rec) {
    run_c(rec);
    memcpy(expect, base, PS1_RAM_SIZE);
    mlog.n = 0;
    model(expect, rec);
    return memcmp(ps1ram, expect, PS1_RAM_SIZE) == 0 && memcmp(g_scratch, sbase, PS1_SCRATCH_SIZE) == 0 && same_log();
}
static void report(const char *what, u32 rec) {
    u32 k;

    if (!same_log()) {
        fprintf(stderr, "st0f Stg_step_player_turn_sequence(%s, phase %u): the call logs differ (%d calls, the model %d)\n", what, base[rec + 9], clog.n, mlog.n);
        for (k = 0; k < (u32)clog.n && k < (u32)mlog.n && k < 8; k++)
            if (!same_call(&clog.e[k], &mlog.e[k]))
                fprintf(stderr, "  call %u: kind %d (%llx %llx %llx) vs %d (%llx %llx %llx)\n", k, clog.e[k].kind, clog.e[k].a, clog.e[k].b, clog.e[k].c, mlog.e[k].kind,
                        mlog.e[k].a, mlog.e[k].b, mlog.e[k].c);
    }
    for (k = 0; k < PS1_RAM_SIZE; k++)
        if (ps1ram[k] != expect[k]) {
            fprintf(stderr, "st0f Stg_step_player_turn_sequence(%s, phase %u): RAM byte 0x%X: got 0x%02X want 0x%02X\n", what, base[rec + 9], (unsigned)k, ps1ram[k],
                    expect[k]);
            return;
        }
}

static u32 rng_state;
static u32 rnd(void) { /* xorshift32 */
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static u32 gen_case(u32 k) {
    u32 x = rnd(), rec = REC_A + 4 * (x & 0x3FFF), y = rnd();
    int i;

    fill(100 + k);
    base[rec + 9] = (x >> 14) % 8 < 7 ? (u8)((x >> 17) % 6) : (u8)(x >> 20);
    s_wait = (y & 1) ? 0 : (s32)rnd();
    s_turn = (y & 2) ? (s32)(rnd() & 0xFFFF0000u) : (s32)rnd();
    s_dlg = (s32)rnd();
    s_busy = (y & 4) ? 0 : (s32)(rnd() | 1);
    base[REQ] = (y & 8) ? 0 : (u8)(rnd() | 1);
    s_poke = (y >> 8) & 0xFF;
    for (i = 0; i < 8; i++) {
        u32 z = rnd();

        s_f09[i] = (u8)z;
        s_f56[i] = (u16)(z >> 8);
    }
    return rec;
}

void functest_st0f_Stg_step_player_turn_sequence(void) {
    unsigned k, w, bad = 0, seen[6] = {0};

    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    memcpy(ssaved, g_scratch, PS1_SCRATCH_SIZE);

    /* 1. literal rows */
    {
        u32 rec = REC_A + 0x1000;
        int ok;

        /* phase 2, turn 0x30000 (low half 0), not busy, dialogue 0x77: f56 0xFF0 + 0x30000 -> 0xFF0, the three calls, state 0, phase 3 */
        fill(1);
        base[rec + 9] = 2;
        base[rec + 0xA] = 5;
        wr16(base + rec + 0x56, 0xFF0);
        wr16(base + rec + 0x64, 0x80);
        s_turn = 0x30000;
        s_busy = 0;
        s_dlg = 0x77;
        s_poke = 0;
        run_c(rec);
        memcpy(expect, base, PS1_RAM_SIZE);
        expect[rec + 0xA] = 0;
        expect[rec + 9] = 3;
        ok = memcmp(ps1ram, expect, PS1_RAM_SIZE) == 0 && clog.n == 6 && clog.e[0].kind == K_TURN && clog.e[0].a == (long long)(rec + 0x14) &&
             clog.e[0].b == (long long)(PLY + 0x14) && clog.e[0].c == 0xFF0 && clog.e[0].d == 0x80 && clog.e[1].kind == K_BUSY && clog.e[2].kind == FTG_ST0F_3E08 &&
             clog.e[3].kind == FTG_63BC8 && clog.e[3].a == (s32)(PS1_KSEG0_BASE + rec + 0x14) && clog.e[3].b == 3 && clog.e[3].c == (0x77ll << 32) &&
             clog.e[4].kind == FTG_22A8 && clog.e[4].a == (long long)rec && clog.e[4].b == 8 && clog.e[4].c == 0 && clog.e[5].kind == FTG_51B68 &&
             clog.e[5].b == 1 && clog.e[5].c == 0xFFFFFFFFll;
        if (!ok)
            report("row 2", rec);
        FT_CHECK(ok);

        /* phase 4, turn 0, not busy: f56 unchanged, P+0xBD bit 6 cleared, P+0 bit 1 set, phase 1 */
        fill(2);
        base[rec + 9] = 4;
        base[PLY + 0xBD] = 0xFF;
        base[PLY] = 0x00;
        wr16(base + rec + 0x348, 0x8123);
        wr16(base + rec + 0x56, 0x123);
        s_turn = 0;
        s_busy = 0;
        run_c(rec);
        memcpy(expect, base, PS1_RAM_SIZE);
        expect[PLY + 0xBD] = 0xBF;
        expect[PLY] = 0x02;
        expect[rec + 9] = 1;
        ok = memcmp(ps1ram, expect, PS1_RAM_SIZE) == 0 && clog.n == 3 && clog.e[0].kind == FTG_TURN1D5C && clog.e[0].a == (s16)0x8123 && clog.e[0].b == 0x123 &&
             clog.e[1].kind == K_BUSY && clog.e[2].kind == FTG_51B68;
        if (!ok)
            report("row 4", rec);
        FT_CHECK(ok);

        /* phase 3 with D_800987B0[0] == 0: the camera, phase 4 */
        fill(3);
        base[rec + 9] = 3;
        base[REQ] = 0;
        run_c(rec);
        memcpy(expect, base, PS1_RAM_SIZE);
        expect[rec + 9] = 4;
        ok = memcmp(ps1ram, expect, PS1_RAM_SIZE) == 0 && clog.n == 2 && clog.e[0].kind == K_CAM && clog.e[1].kind == FTG_51B68;
        if (!ok)
            report("row 3", rec);
        FT_CHECK(ok);
    }

    /* 2. the seeded sweep against the model */
    rng_state = 0x3A90u;
    for (k = 0; k < 6000; k++) {
        u32 rec = gen_case(k);

        seen[base[rec + 9] < 5 ? base[rec + 9] : 5]++;
        if (!run_case(rec)) {
            report("sweep", rec);
            bad++;
        }
    }
    FT_CHECK(bad == 0);
    for (k = 0; k < 6; k++)
        FT_CHECK(seen[k] > 300);

    /* 3. the model-only controls (the first 1,000 sweep cases) */
    for (w = 1; w <= 16; w++) {
        unsigned rejected = 0;

        rng_state = 0x3A90u;
        for (k = 0; k < 1000; k++) {
            u32 rec = gen_case(k);

            g_wrong = w;
            if (!run_case(rec))
                rejected++;
            g_wrong = 0;
        }
        if (rejected == 0)
            fprintf(stderr, "st0f Stg_step_player_turn_sequence: the wrong model %u is not rejected\n", w);
        FT_CHECK(rejected > 0);
    }

    memcpy(ps1ram, saved, PS1_RAM_SIZE);
    memcpy(g_scratch, ssaved, PS1_SCRATCH_SIZE);
    FT_CHECK(memcmp(ps1ram, saved, PS1_RAM_SIZE) == 0 && memcmp(g_scratch, ssaved, PS1_SCRATCH_SIZE) == 0);
}
