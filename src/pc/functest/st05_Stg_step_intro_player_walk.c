/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, bounds and the request word, written from the asm's description (no bytes read from the disc or the EXE). */
/* Equivalence test of `Stg_step_intro_player_walk` of the st05 overlay (src/ovl/st05/title_intro_raid_scenes.c, MATCHING since m7-swfix15; the C symbol of the PC build is st05__Stg_step_intro_player_walk; m7-card-t9zt): the step of the
 * intro sequence's record R after Stg_step_intro_scene_phase's hand-over (`st` the byte +0xA, f05 the byte +5, f0B the byte +0xB, `cnt` the word +0x10) and P the player record (Player_work).
 * The expectation comes from the original asm (at 0x8010301C), read instruction by instruction:
 *
 *   first of all the halfword D_800C0F96 := 0; then by `st` (a byte above 6 does nothing more):
 *     0: cnt == 0x3C: next;
 *     1: ang = the halfword P+0x56 & 0xFFF; ang < 0x400: SAVE(x = 0x400, ry = 0x400) and next; else D_800C0F96 := the halfword P+0x128;
 *     2: D_800C0F96 := 0 (the asm stores it again); cnt == 0x82: next;
 *     3: the signed halfword P+0x14 < -0x1C0: SAVE(x = -0x1C0, ry = 0x400) and next; else D_800C0F96 := the halfword P+0x124;
 *     4: ang > 0x800 (the asm: slti 0x801 false): SAVE(x = -0x1C0, ry = 0x800) and next; else D_800C0F96 := the halfword P+0x12A;
 *     5: the byte P+9 := P+9 + 1, then next;
 *     6: the byte P+9 == 0 and f0B == 5: fBD (P+0xBD) := (fBD & 0xDF) | 0x40 (the store is in the delay slot of the call, so the callee sees it), Cd_enqueue_4_id(0x20000006), f05 := f05 + 1.
 *   next: st := st + 1 (the byte is loaded again).
 *   SAVE(x, ry): the halfwords P+0x438 := x, +0x43A := -1, +0x43C := 0x1900, +0x442 := ry, +0x440 := 0, +0x444 := 0; fBD := fBD | 0x10; then the words P+0x428, +0x42C, +0x430 :=
 *     the halfwords +0x438, +0x43A, +0x43C each loaded again as a signed halfword and shifted left 16.
 *
 * The one callee, Cd_enqueue_4_id, is a **recording double** (wraps.h: the generic hook, FTG_ENQ4ID; a test double of pc_functest only): one log entry per call (the argument and the
 * state of P+0xBD and R+5 at the call, so the order of the stores against the call is pinned). Two layers: literal rows (the stores and the call written by hand from the table above)
 * and a grid plus a seeded sweep, both against `model()` (the asm's steps on a copy of the whole RAM, so any stray byte is a difference): model == literal == C is required of each row,
 * the C against the model of each sweep case. Controls: each flawed model (bounds off by one, the wrong constants, swapped pad masks, a skipped or wrong store, the wrong request word, a missing
 * test) must be rejected by at least one case. Not distinguishable by any case: the second `D_800C0F96 := 0` of state 2 (the first store of the function already did it; the C leaves it out). */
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

void st05__Stg_step_intro_player_walk(StgRec *obj);

#define R 0x00180000u    /* the record's place in RAM */
#define R2 0x001F0000u   /* a second place, at the top of the RAM */
#define P 0x000B51B0u    /* the player record (Player_work) */
#define PAD 0x000C0F96u  /* D_800C0F96 */

static u8 base[PS1_RAM_SIZE], want[PS1_RAM_SIZE];

static u32 get(const u8 *img, u32 off, u32 len) {
    u32 v = 0, k;

    for (k = 0; k < len; k++) {
        v |= (u32)img[off + k] << (8 * k);
    }
    return v;
}
static void put(u8 *img, u32 off, u32 len, u32 v) {
    u32 k;

    for (k = 0; k < len; k++) {
        img[off + k] = (u8)(v >> (8 * k));
    }
}

typedef struct {
    int n;
    u32 arg, fbd, f05;
} Log;
static Log got;
static u32 cur_r;

static long long hook(int kind, long long a, long long b, long long c) {
    (void)b;
    (void)c;
    if (kind == FTG_ENQ4ID) {
        if (got.n == 0) {
            got.arg = (u32)a;
            got.fbd = ps1ram[P + 0xBD];
            got.f05 = ps1ram[cur_r + 5];
        }
        got.n++;
    }
    return 0;
}

typedef enum {
    F_NONE,
    F_CNT3C,      /* state 0 waits for 0x3B */
    F_CNT82,      /* state 2 waits for 0x81 */
    F_ANG_LE,     /* state 1: ang <= 0x400 */
    F_ANG_NOMASK, /* state 1: the heading not masked to 12 bits */
    F_X1,         /* state 1 saves x = 0x401 */
    F_POSX,       /* state 3: pos.x < -0x1BF */
    F_POSX_UNS,   /* state 3: pos.x compared unsigned */
    F_S3_X,       /* state 3 saves x = -0x1C1 */
    F_S4_GE,      /* state 4: ang >= 0x800 */
    F_S4_RY,      /* state 4 saves ry = 0x400 */
    F_PAD_SWAP,   /* the pad masks of states 1 and 3 swapped */
    F_PAD_S4,     /* state 4 takes +0x128 */
    F_FIX_NOSHIFT,/* the fixed-point words not shifted */
    F_FIX_SHIFT8, /* shifted by 8 */
    F_BD_NO,      /* SAVE leaves fBD */
    F_RX_KEEP,    /* SAVE leaves the halfword +0x440 */
    F_RZ_KEEP,    /* SAVE leaves the halfword +0x444 */
    F_Y_Z0,       /* SAVE stores z = 0x1900 at the y halfword (the halfwords swapped) */
    F_NEXT_NO,    /* state 5 does not advance the state */
    F_S5_F09,     /* state 5 leaves P+9 */
    F_S6_F09,     /* state 6 without the P+9 test */
    F_S6_F0B,     /* state 6 waits for f0B == 4 */
    F_S6_BD,      /* state 6 clears bit 6 instead of setting it */
    F_S6_BD_LATE, /* state 6 stores fBD after the call */
    F_S6_ARG,     /* the request word 0x20000005 */
    F_S6_F05,     /* state 6 leaves f05 */
    F_PAD_ZERO,   /* the first store of D_800C0F96 left out */
    F_DEFAULT,    /* a state above 6 runs state 6's body */
    F_STRAY,      /* a stray byte */
    F_NFLAW
} Flaw;
static const char *const FLAW_NAME[F_NFLAW] = {"none", "state 0 at 0x3B", "state 2 at 0x81", "state 1 ang <= 0x400", "state 1 heading not masked", "state 1 x = 0x401", "state 3 pos.x < -0x1BF",
                                               "state 3 unsigned compare", "state 3 x = -0x1C1", "state 4 ang >= 0x800", "state 4 ry = 0x400", "pad masks of 1 and 3 swapped",
                                               "state 4 takes +0x128", "fixed words not shifted", "fixed words shifted by 8", "SAVE leaves fBD", "SAVE leaves +0x440", "SAVE leaves +0x444",
                                               "SAVE y and z swapped", "state 5 does not advance", "state 5 leaves P+9", "state 6 without the P+9 test", "state 6 at f0B == 4",
                                               "state 6 clears bit 6", "state 6 stores fBD late", "request word 0x20000005", "state 6 leaves f05", "first pad store left out",
                                               "state above 6 runs state 6", "stray store"};

static u8 rc(u32 r, u32 off, const u8 *img) {
    return img[r + off];
}

static void save(u8 *img, Flaw f, s32 x, s32 ry) {
    s32 y = -1, z = 0x1900, k;

    if (f == F_Y_Z0) {
        y = 0x1900;
        z = -1;
    }
    put(img, P + 0x438, 2, (u32)x);
    put(img, P + 0x43A, 2, (u32)y);
    put(img, P + 0x43C, 2, (u32)z);
    put(img, P + 0x442, 2, (u32)ry);
    if (f != F_RX_KEEP) {
        put(img, P + 0x440, 2, 0);
    }
    if (f != F_RZ_KEEP) {
        put(img, P + 0x444, 2, 0);
    }
    if (f != F_BD_NO) {
        img[P + 0xBD] |= 0x10;
    }
    for (k = 0; k < 3; k++) {
        s32 h = (s16)get(img, P + 0x438 + 2 * k, 2);

        put(img, P + 0x428 + 4 * k, 4, f == F_FIX_NOSHIFT ? (u32)h : f == F_FIX_SHIFT8 ? (u32)h << 8 : (u32)h << 16);
    }
}

/* the asm over `img` (the whole RAM) with the record at `r`, logging the call */
static void model(u8 *img, u32 r, Flaw f, Log *lg) {
    u32 st = rc(r, 0xA, img), ang = get(img, P + 0x56, 2);
    s32 px = (s16)get(img, P + 0x14, 2);
    int next = 0;

    lg->n = 0;
    if (f != F_PAD_ZERO) {
        put(img, PAD, 2, 0);
    }
    switch (st) {
    case 0:
        next = get(img, r + 0x10, 4) == (f == F_CNT3C ? 0x3Bu : 0x3Cu);
        break;
    case 1:
        if (f == F_ANG_NOMASK ? (ang < 0x400) : f == F_ANG_LE ? ((ang & 0xFFF) <= 0x400) : ((ang & 0xFFF) < 0x400)) {
            save(img, f, f == F_X1 ? 0x401 : 0x400, 0x400);
            next = 1;
        } else {
            put(img, PAD, 2, get(img, P + (f == F_PAD_SWAP ? 0x124u : 0x128u), 2));
        }
        break;
    case 2:
        put(img, PAD, 2, 0);
        next = get(img, r + 0x10, 4) == (f == F_CNT82 ? 0x81u : 0x82u);
        break;
    case 3:
        if (f == F_POSX ? px < -0x1BF : f == F_POSX_UNS ? (u32)px < (u32)-0x1C0 : px < -0x1C0) {
            save(img, f, f == F_S3_X ? -0x1C1 : -0x1C0, 0x400);
            next = 1;
        } else {
            put(img, PAD, 2, get(img, P + (f == F_PAD_SWAP ? 0x128u : 0x124u), 2));
        }
        break;
    case 4:
        if (f == F_S4_GE ? (ang & 0xFFF) >= 0x800 : (ang & 0xFFF) > 0x800) {
            save(img, f, -0x1C0, f == F_S4_RY ? 0x400 : 0x800);
            next = 1;
        } else {
            put(img, PAD, 2, get(img, P + (f == F_PAD_S4 ? 0x128u : 0x12Au), 2));
        }
        break;
    case 5:
        if (f != F_S5_F09) {
            img[P + 9]++;
        }
        next = f != F_NEXT_NO;
        break;
    default:
        if (st != 6 && f != F_DEFAULT) {
            break;
        }
        /* fallthrough */
    case 6:
        if ((f == F_S6_F09 || img[P + 9] == 0) && img[r + 0xB] == (f == F_S6_F0B ? 4 : 5)) {
            u32 fbd = img[P + 0xBD];

            if (f == F_S6_BD) {
                fbd = (fbd & 0xBF) | 0x20;
            } else {
                fbd = (fbd & 0xDF) | 0x40;
            }
            if (f != F_S6_BD_LATE) {
                img[P + 0xBD] = (u8)fbd;
            }
            lg->n = 1;
            lg->arg = f == F_S6_ARG ? 0x20000005u : 0x20000006u;
            lg->fbd = img[P + 0xBD];
            lg->f05 = img[r + 5];
            if (f == F_S6_BD_LATE) {
                img[P + 0xBD] = (u8)fbd;
            }
            if (f != F_S6_F05) {
                img[r + 5]++;
            }
        }
        break;
    }
    if (next) {
        img[r + 0xA] = (u8)(img[r + 0xA] + 1);
    }
    if (f == F_STRAY) {
        img[0x1F0010] ^= 1; /* PS1-layout */
    }
}

static int same_log(const Log *a, const Log *b) {
    return a->n == b->n && (a->n == 0 || (a->arg == b->arg && a->fbd == b->fbd && a->f05 == b->f05));
}

static u32 rng_state = 0x1C301u;
static u32 rng(void) { /* xorshift32, a fixed seed */
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static void fill_image(u32 seed) {
    u32 k, x = seed * 2654435761u + 1;

    for (k = 0; k < PS1_RAM_SIZE; k += 4) {
        x = x * 1664525u + 1013904223u;
        put(base, k, 4, x);
    }
}

typedef struct {
    u32 r, st, cnt, ang, px, p9, f0b;
    u32 pad124, pad128, pad12a, fbd, f05;
} Setup;

static void apply(const Setup *s) {
    put(base, s->r + 0xA, 1, s->st);
    put(base, s->r + 0x10, 4, s->cnt);
    put(base, s->r + 0xB, 1, s->f0b);
    put(base, s->r + 5, 1, s->f05);
    put(base, P + 0x56, 2, s->ang);
    put(base, P + 0x14, 2, s->px);
    put(base, P + 9, 1, s->p9);
    put(base, P + 0x124, 2, s->pad124);
    put(base, P + 0x128, 2, s->pad128);
    put(base, P + 0x12A, 2, s->pad12a);
    put(base, P + 0xBD, 1, s->fbd);
}

static int rejected[F_NFLAW];
static int ncases, ncalls, nnext;

/* the C on the whole image against the model (no flaw); the flawed models against the C's log and image */
static int one_case(const char *what, const Setup *s) {
    static Log want_log, flaw_log;
    int ok, f;

    apply(s);
    memcpy(ps1ram, base, PS1_RAM_SIZE);
    memset(&got, 0, sizeof got);
    cur_r = s->r;
    ft_gen_hook = hook;
    st05__Stg_step_intro_player_walk((StgRec *)(ps1ram + s->r));
    ft_gen_hook = NULL;
    memcpy(want, base, PS1_RAM_SIZE);
    model(want, s->r, F_NONE, &want_log);
    ok = memcmp(ps1ram, want, PS1_RAM_SIZE) == 0 && same_log(&got, &want_log);
    if (!ok) {
        u32 k;

        fprintf(stderr, "st05 Stg_step_intro_player_walk(%s): st %u cnt 0x%X ang 0x%X px %d p9 %u f0b %u: calls %d arg 0x%X fbd 0x%X f05 %u (want %d 0x%X 0x%X %u)\n", what, s->st, s->cnt, s->ang, (s32)(s16)s->px, s->p9,
                s->f0b, got.n, got.arg, got.fbd, got.f05, want_log.n, want_log.arg, want_log.fbd, want_log.f05);
        for (k = 0; k < PS1_RAM_SIZE; k++) {
            if (ps1ram[k] != want[k]) {
                fprintf(stderr, "  RAM byte 0x%X: got 0x%02X want 0x%02X\n", (unsigned)k, ps1ram[k], want[k]);
                break;
            }
        }
    }
    ncases++;
    ncalls += want_log.n;
    nnext += want[s->r + 0xA] != base[s->r + 0xA];
    for (f = F_NONE + 1; f < F_NFLAW; f++) {
        memcpy(want, base, PS1_RAM_SIZE);
        model(want, s->r, (Flaw)f, &flaw_log);
        if (memcmp(ps1ram, want, PS1_RAM_SIZE) != 0 || !same_log(&got, &flaw_log)) {
            rejected[f]++;
        }
    }
    return ok;
}

static Setup mk(u32 r, u32 st) {
    Setup s;

    memset(&s, 0, sizeof s);
    s.r = r;
    s.st = st;
    s.cnt = 7;
    s.ang = 0x1234;
    s.px = 0;
    s.p9 = 3;
    s.f0b = 1;
    s.pad124 = 0x1111;
    s.pad128 = 0x2222;
    s.pad12a = 0x4444;
    s.fbd = 0x81;
    s.f05 = 4;
    return s;
}

void functest_st05_Stg_step_intro_player_walk(void) {
    static u8 saved[PS1_RAM_SIZE];
    static const u32 CNTS[] = {0, 0x3B, 0x3C, 0x3D, 0x81, 0x82, 0x83, 0x1000, 0x1003C, 0x10082};
    static const u32 ANGS[] = {0, 0x3FF, 0x400, 0x401, 0x7FF, 0x800, 0x801, 0xFFF, 0x1400, 0x1800, 0x1801, 0xF3FF, 0xF400, 0xF801, 0x8000};
    static const u32 PXS[] = {0, 0xFE40, 0xFE3F, 0xFE41, 0x7FFF, 0x8000, 0xFFFF, 0xFE00, 0x01C0};
    static const u32 FBDS[] = {0, 0x10, 0x20, 0x40, 0x60, 0xBF, 0xFF, 0x9F};
    u32 a, b, c, r, st, k;
    Setup s;
    static const u32 RS[] = {R, R2};

    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    memset(rejected, 0, sizeof rejected);
    ncases = ncalls = nnext = 0;

    /* 1. literal rows, the expected stores as numbers */
    fill_image(1);
    /* state 1, heading 0x3FF: the position saved (0x400, -1, 0x1900, ry 0x400), fBD | 0x10, the words 0x04000000, 0xFFFF0000, 0x19000000, the state 2 */
    s = mk(R, 1);
    s.ang = 0xF3FF;
    apply(&s);
    memcpy(ps1ram, base, PS1_RAM_SIZE);
    memset(&got, 0, sizeof got);
    ft_gen_hook = hook;
    st05__Stg_step_intro_player_walk((StgRec *)(ps1ram + R));
    ft_gen_hook = NULL;
    FT_CHECK(got.n == 0);
    FT_CHECK(get(ps1ram, P + 0x438, 2) == 0x400 && get(ps1ram, P + 0x43A, 2) == 0xFFFF && get(ps1ram, P + 0x43C, 2) == 0x1900 && get(ps1ram, P + 0x442, 2) == 0x400);
    FT_CHECK(get(ps1ram, P + 0x440, 2) == 0 && get(ps1ram, P + 0x444, 2) == 0 && ps1ram[P + 0xBD] == 0x91);
    FT_CHECK(get(ps1ram, P + 0x428, 4) == 0x04000000u && get(ps1ram, P + 0x42C, 4) == 0xFFFF0000u && get(ps1ram, P + 0x430, 4) == 0x19000000u);
    FT_CHECK(ps1ram[R + 0xA] == 2 && get(ps1ram, PAD, 2) == 0);
    memcpy(want, base, PS1_RAM_SIZE);
    put(want, P + 0x438, 2, 0x400);
    put(want, P + 0x43A, 2, 0xFFFF);
    put(want, P + 0x43C, 2, 0x1900);
    put(want, P + 0x442, 2, 0x400);
    put(want, P + 0x440, 2, 0);
    put(want, P + 0x444, 2, 0);
    put(want, P + 0xBD, 1, 0x91);
    put(want, P + 0x428, 4, 0x04000000u);
    put(want, P + 0x42C, 4, 0xFFFF0000u);
    put(want, P + 0x430, 4, 0x19000000u);
    put(want, R + 0xA, 1, 2);
    put(want, PAD, 2, 0);
    FT_CHECK(memcmp(ps1ram, want, PS1_RAM_SIZE) == 0);
    FT_CHECK(one_case("literal 1", &s));
    /* state 3, x = -0x1C1: the position saved (-0x1C0, -1, 0x1900, ry 0x400), the words 0xFE400000, ..., state 4 */
    s = mk(R, 3);
    s.px = 0xFE3F;
    apply(&s);
    memcpy(ps1ram, base, PS1_RAM_SIZE);
    st05__Stg_step_intro_player_walk((StgRec *)(ps1ram + R));
    FT_CHECK(get(ps1ram, P + 0x438, 2) == 0xFE40 && get(ps1ram, P + 0x442, 2) == 0x400 && get(ps1ram, P + 0x428, 4) == 0xFE400000u && ps1ram[R + 0xA] == 4);
    FT_CHECK(one_case("literal 3", &s));
    /* state 4, heading 0x801: ry 0x800, state 5; heading 0x800: the pad takes the halfword +0x12A (0x4444) and the state stays */
    s = mk(R, 4);
    s.ang = 0x801;
    apply(&s);
    memcpy(ps1ram, base, PS1_RAM_SIZE);
    st05__Stg_step_intro_player_walk((StgRec *)(ps1ram + R));
    FT_CHECK(get(ps1ram, P + 0x442, 2) == 0x800 && get(ps1ram, P + 0x438, 2) == 0xFE40 && ps1ram[R + 0xA] == 5);
    FT_CHECK(one_case("literal 4", &s));
    s.ang = 0x800;
    apply(&s);
    memcpy(ps1ram, base, PS1_RAM_SIZE);
    st05__Stg_step_intro_player_walk((StgRec *)(ps1ram + R));
    FT_CHECK(get(ps1ram, PAD, 2) == 0x4444 && ps1ram[R + 0xA] == 4);
    FT_CHECK(one_case("literal 4 wait", &s));
    /* state 5: P+9 + 1 and the state 6; state 6 with P+9 = 0 and f0B = 5: fBD = 0x41 from 0x81 ... (0x81 & 0xDF) | 0x40 = 0xC1, the request 0x20000006 seen with fBD 0xC1 and f05 still 4, then f05 = 5 */
    s = mk(R, 5);
    FT_CHECK(one_case("literal 5", &s));
    s = mk(R, 6);
    s.p9 = 0;
    s.f0b = 5;
    apply(&s);
    memcpy(ps1ram, base, PS1_RAM_SIZE);
    memset(&got, 0, sizeof got);
    cur_r = R;
    ft_gen_hook = hook;
    st05__Stg_step_intro_player_walk((StgRec *)(ps1ram + R));
    ft_gen_hook = NULL;
    FT_CHECK(got.n == 1 && got.arg == 0x20000006u && got.fbd == 0xC1 && got.f05 == 4);
    FT_CHECK(ps1ram[P + 0xBD] == 0xC1 && ps1ram[R + 5] == 5 && ps1ram[R + 0xA] == 6);
    FT_CHECK(one_case("literal 6", &s));

    /* 2. the grid: every state with the counts, headings and positions around the bounds, both record places */
    for (r = 0; r < 2; r++) {
        fill_image(3 + r);
        for (st = 0; st <= 8; st++) {
            for (a = 0; a < sizeof CNTS / sizeof CNTS[0]; a++) {
                for (b = 0; b < sizeof ANGS / sizeof ANGS[0]; b++) {
                    for (c = 0; c < sizeof PXS / sizeof PXS[0]; c++) {
                        s = mk(RS[r], st);
                        s.cnt = CNTS[a];
                        s.ang = ANGS[b];
                        s.px = PXS[c];
                        s.p9 = (a + b) % 3;
                        s.f0b = (b % 2) ? 5 : 4 + (c % 3);
                        s.fbd = FBDS[(a + b + c) % 8];
                        FT_CHECK(one_case("grid", &s));
                    }
                }
            }
        }
    }
    /* state 6 around its two tests: P+9 and f0B each at 0, 1, 4, 5, 6, and every fBD */
    fill_image(9);
    for (a = 0; a < 5; a++) {
        static const u32 V[] = {0, 1, 4, 5, 6};

        for (b = 0; b < 5; b++) {
            for (c = 0; c < 8; c++) {
                s = mk(R, 6);
                s.p9 = V[a];
                s.f0b = V[b];
                s.fbd = FBDS[c];
                s.f05 = 250 + c;
                FT_CHECK(one_case("state 6", &s));
            }
        }
    }

    /* 3. a seeded random sweep */
    for (k = 0; k < 4000; k++) {
        u32 x = rng();

        if (k % 500 == 0) {
            fill_image(100 + k);
        }
        s = mk(((x >> 8) & 1) ? R : R2, x % 9);
        s.cnt = (x & 0x10000u) ? CNTS[rng() % (sizeof CNTS / sizeof CNTS[0])] : rng();
        s.ang = (x & 0x20000u) ? ANGS[rng() % (sizeof ANGS / sizeof ANGS[0])] : (rng() & 0xFFFF);
        s.px = (x & 0x40000u) ? PXS[rng() % (sizeof PXS / sizeof PXS[0])] : (rng() & 0xFFFF);
        s.p9 = (x & 0x80000u) ? 0 : (rng() & 0xFF);
        s.f0b = (x & 0x100000u) ? 5 : (rng() & 0xFF);
        s.pad124 = rng() & 0xFFFF;
        s.pad128 = rng() & 0xFFFF;
        s.pad12a = rng() & 0xFFFF;
        s.fbd = rng() & 0xFF;
        s.f05 = rng() & 0xFF;
        FT_CHECK(one_case("random", &s));
    }

    /* 4. every flawed model must be rejected at least once (the pad-store flaw of state 2 is not a flaw: see the header) */
    for (a = F_NONE + 1; a < F_NFLAW; a++) {
        if (rejected[a] == 0) {
            fprintf(stderr, "st05 Stg_step_intro_player_walk: the flawed model \"%s\" was never rejected\n", FLAW_NAME[a]);
        }
        FT_CHECK(rejected[a] > 0);
    }
    FT_CHECK(ncalls > 50 && nnext > 500);
    memcpy(ps1ram, saved, PS1_RAM_SIZE);
    fprintf(stderr, "Stg_step_intro_player_walk: %d cases (the call in %d, a state advance in %d)\n", ncases, ncalls, nnext);
}
