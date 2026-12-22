/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of symbols, record offsets and synthetic values. */
/* Equivalence test of the FUNCTIONAL / FAKEMATCH `Title_init_object_tables` (was `func_80101330`) of the st05 overlay (src/ovl/st05/title_intro_raid_scenes.c; the C symbol of the PC build is st05__Title_init_object_tables;
 * m7-demfunc1): the title object's set-up. The expectation comes from the original asm (func_80101330.s of the matching build's split, 0xB0 bytes), read
 * instruction by instruction:
 *
 *   Camera_init_scene_motion(0, 0, 0); Sce_flag_test(0x641) (byte 0xC8 of Sce_flag, mask 0x40); set: word D_800BC7F0 = &St05_flag_641_set_camera_commands, then word +0xA4 = &St05_flag_641_set_scene_cues (in the
 *   j's delay slot); clear: D_800BC7F0 = &St05_flag_641_clear_camera_commands, +0xA4 = &St05_flag_641_clear_scene_cues; then v0 = word St05_kind9_scene_actor_record, word +0x24 = v0, v1 = word St05_paprika_record (loaded after that
 *   store), byte +0xB = 0, byte +0xA = 0, word +0xC = 0, byte +0xA = 1, word +0x28 = v1.
 *
 * Camera_init_scene_motion is a recording double (wraps.h: the generic hook `ft_gen_hook`, FTG_E6C0; test doubles of pc_functest only): one log record per call (its three
 * arguments, and a snapshot at the call of D_800BC7F0 and of the record's +0x24/+0xA4 words, so a call made later than the stores is seen); Sce_flag_test is
 * the production C. Two independent expectations: literal rows (the words written out) and `model()`, the asm in its order over an image of ps1ram, for a seeded
 * sweep that includes records lying over the globals: +0x24 on St05_paprika_record (the load must come after the store), +0xA4 on D_800BC7F0 (the record's store is the
 * later one), +0x28 on St05_kind9_scene_actor_record and +0xC on D_800BC7F0. Model-only controls (`g_wrong` 1..11) must each be rejected. ps1ram and the scratchpad are restored at
 * the end and checked byte for byte. */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

void st05__Title_init_object_tables(StgRec *obj);

#define FLAGS 0x000BE378u   /* Sce_flag */
#define G_7F0 0x000BC7F0u   /* D_800BC7F0: the text table pointer */
#define G_088 0x00138088u   /* St05_kind9_scene_actor_record */
#define G_08C 0x0013808Cu   /* St05_paprika_record */
#define T_4DC (PS1_KSEG0_BASE + 0x0012E4DCu)  /* &St05_flag_641_set_camera_commands (flag set) */
#define T_740 (PS1_KSEG0_BASE + 0x0012E740u)  /* &St05_flag_641_set_scene_cues (flag set) */
#define T_60C (PS1_KSEG0_BASE + 0x0012E60Cu)  /* &St05_flag_641_clear_camera_commands (flag clear) */
#define T_790 (PS1_KSEG0_BASE + 0x0012E790u)  /* &St05_flag_641_clear_scene_cues (flag clear) */
#define REC_A 0x001F0000u   /* a record clear of every global */

static u8 base[PS1_RAM_SIZE], expect[PS1_RAM_SIZE], saved[PS1_RAM_SIZE];
static u8 sbase[PS1_SCRATCH_SIZE], ssaved[PS1_SCRATCH_SIZE];
static unsigned g_wrong; /* the model-only control: 0 = the faithful model */

typedef struct {
    int n;
    struct {
        int kind;
        long long a, b, c;
        u32 w7f0, w24, wa4;
    } e[4];
} Log;
static Log clog, mlog;
static u8 *cur_img; /* the image the double snapshots */
static u32 cur_rec;

static u32 rd32(const u8 *p) {
    u32 v;
    memcpy(&v, p, 4);
    return v;
}
static void wr32(u8 *p, u32 v) {
    memcpy(p, &v, 4);
}

static void log_call(Log *l, int kind, long long a, long long b, long long c) {
    if (l->n < 4) {
        l->e[l->n].kind = kind;
        l->e[l->n].a = a;
        l->e[l->n].b = b;
        l->e[l->n].c = c;
        l->e[l->n].w7f0 = rd32(cur_img + G_7F0);
        l->e[l->n].w24 = rd32(cur_img + cur_rec + 0x24);
        l->e[l->n].wa4 = rd32(cur_img + cur_rec + 0xA4);
    }
    l->n++;
}
static int same_log(void) {
    int k;

    if (clog.n != mlog.n)
        return 0;
    for (k = 0; k < clog.n && k < 4; k++)
        if (clog.e[k].kind != mlog.e[k].kind || clog.e[k].a != mlog.e[k].a || clog.e[k].b != mlog.e[k].b || clog.e[k].c != mlog.e[k].c ||
            clog.e[k].w7f0 != mlog.e[k].w7f0 || clog.e[k].w24 != mlog.e[k].w24 || clog.e[k].wa4 != mlog.e[k].wa4)
            return 0;
    return 1;
}
static long long gen(int kind, long long a, long long b, long long c) {
    log_call(&clog, kind, a, b, c);
    return 0;
}

/* the asm over `img` for the record at `rec` */
static void model(u8 *img, u32 rec) {
    u32 v0, v1 = 0;
    int set;

    cur_img = img;
    cur_rec = rec;
    if (g_wrong != 1 && g_wrong != 11)
        log_call(&mlog, FTG_E6C0, 0, 0, g_wrong == 2 ? 1 : 0);
    set = (img[FLAGS + (g_wrong == 3 ? 0x640u : 0x641u) / 8] & (0x80u >> ((g_wrong == 3 ? 0x640u : 0x641u) & 7))) != 0;
    if (g_wrong == 4)
        set = !set;
    if (g_wrong == 5) {
        wr32(img + rec + 0xA4, set ? T_740 : T_790);
        wr32(img + G_7F0, set ? T_4DC : T_60C);
    } else {
        wr32(img + G_7F0, set ? T_4DC : T_60C);
        wr32(img + rec + 0xA4, set ? T_740 : T_790);
    }
    v0 = rd32(img + G_088);
    if (g_wrong == 6)
        v1 = rd32(img + G_08C);
    wr32(img + rec + 0x24, v0);
    if (g_wrong != 6)
        v1 = rd32(img + G_08C);
    if (g_wrong == 10)
        v1 = v0;
    if (g_wrong != 8)
        img[rec + 0xB] = 0;
    img[rec + 0xA] = 0;
    if (g_wrong == 9)
        img[rec + 0xC] = 0;
    else
        wr32(img + rec + 0xC, 0);
    img[rec + 0xA] = g_wrong == 7 ? 0 : 1;
    wr32(img + rec + 0x28, v1);
    if (g_wrong == 11)
        log_call(&mlog, FTG_E6C0, 0, 0, 0);
}

static void fill(u32 seed) {
    u32 k, x = seed * 2654435761u + 11;

    for (k = 0; k < PS1_RAM_SIZE; k += 4) {
        x = x * 1664525u + 1013904223u;
        wr32(base + k, x);
    }
    for (k = 0; k < PS1_SCRATCH_SIZE; k += 4) {
        x = x * 1664525u + 1013904223u;
        wr32(sbase + k, x);
    }
}
static void setflag(u8 *img, int on) {
    if (on)
        img[FLAGS + 0xC8] |= 0x40;
    else
        img[FLAGS + 0xC8] &= (u8)~0x40;
}

/* the C on base (log in clog), the model on expect (log in mlog); whether they agree */
static int run_case(u32 rec) {
    memcpy(ps1ram, base, PS1_RAM_SIZE);
    memcpy(g_scratch, sbase, PS1_SCRATCH_SIZE);
    clog.n = 0;
    cur_img = ps1ram;
    cur_rec = rec;
    ft_gen_hook = gen;
    st05__Title_init_object_tables((StgRec *)(ps1ram + rec));
    ft_gen_hook = NULL;
    memcpy(expect, base, PS1_RAM_SIZE);
    mlog.n = 0;
    model(expect, rec);
    return memcmp(ps1ram, expect, PS1_RAM_SIZE) == 0 && memcmp(g_scratch, sbase, PS1_SCRATCH_SIZE) == 0 && same_log();
}

static void report(const char *what) {
    u32 k;

    if (clog.n != mlog.n)
        fprintf(stderr, "st05 Title_init_object_tables(%s): %d calls, the model %d\n", what, clog.n, mlog.n);
    for (k = 0; k < PS1_RAM_SIZE; k++)
        if (ps1ram[k] != expect[k]) {
            fprintf(stderr, "st05 Title_init_object_tables(%s): RAM byte 0x%X: got 0x%02X want 0x%02X\n", what, (unsigned)k, ps1ram[k], expect[k]);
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

/* the records over the globals: +0x24 on St05_paprika_record, +0xA4 on D_800BC7F0, +0x28 on St05_kind9_scene_actor_record, +0xC on D_800BC7F0 */
static const u32 OVER[] = {G_08C - 0x24, G_7F0 - 0xA4, G_088 - 0x28, G_7F0 - 0xC};

void functest_st05_Title_init_object_tables(void) {
    unsigned k, w, bad = 0, nover = 0;
    memset(&clog, 0, sizeof clog);
    memset(&mlog, 0, sizeof mlog);

    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    memcpy(ssaved, g_scratch, PS1_SCRATCH_SIZE);

    /* 1. literal rows: the flag set and clear, a record clear of the globals; then the record whose +0x24 lies on St05_paprika_record (so +0x28 gets the word
     * just stored there, St05_kind9_scene_actor_record's) and the record whose +0xA4 lies on D_800BC7F0 (the record's word wins) */
    for (k = 0; k < 4; k++) {
        u32 rec = k < 2 ? REC_A : OVER[k - 2];
        int on = k != 1;
        int ok;

        fill(k + 1);
        setflag(base, on);
        wr32(base + G_088, 0x11223344u);
        wr32(base + G_08C, 0x55667788u);
        memcpy(ps1ram, base, PS1_RAM_SIZE);
        memcpy(g_scratch, sbase, PS1_SCRATCH_SIZE);
        clog.n = 0;
        cur_img = ps1ram;
        cur_rec = rec;
        ft_gen_hook = gen;
        st05__Title_init_object_tables((StgRec *)(ps1ram + rec));
        ft_gen_hook = NULL;
        memcpy(expect, base, PS1_RAM_SIZE);
        wr32(expect + G_7F0, on ? T_4DC : T_60C);
        wr32(expect + rec + 0xA4, on ? T_740 : T_790);
        wr32(expect + rec + 0x24, 0x11223344u);
        wr32(expect + rec + 0x28, k == 2 ? 0x11223344u : 0x55667788u);
        expect[rec + 0xA] = 1;
        expect[rec + 0xB] = 0;
        wr32(expect + rec + 0xC, 0);
        ok = memcmp(ps1ram, expect, PS1_RAM_SIZE) == 0 && clog.n == 1 && clog.e[0].kind == FTG_E6C0 && clog.e[0].a == 0 && clog.e[0].b == 0 &&
             clog.e[0].c == 0 && clog.e[0].w7f0 == rd32(base + G_7F0);
        if (!ok)
            report("row");
        FT_CHECK(ok);
        FT_CHECK(run_case(rec));
    }

    /* 2. the seeded sweep against the model */
    rng_state = 0x0101330Du;
    for (k = 0; k < 3000; k++) {
        u32 x = rnd();
        u32 rec = (x & 3) == 0 ? OVER[(x >> 2) & 3] : REC_A + 4 * ((x >> 4) & 0xFFF);

        if ((x & 3) == 0)
            nover++;
        fill(100 + k);
        setflag(base, (x >> 20) & 1);
        if (!run_case(rec)) {
            report("sweep");
            bad++;
        }
    }
    FT_CHECK(bad == 0 && nover > 500);

    /* 3. the model-only controls (the first 300 sweep cases) */
    for (w = 1; w <= 11; w++) {
        unsigned rejected = 0;

        rng_state = 0x0101330Du;
        for (k = 0; k < 300; k++) {
            u32 x = rnd();
            u32 rec = (x & 3) == 0 ? OVER[(x >> 2) & 3] : REC_A + 4 * ((x >> 4) & 0xFFF);

            fill(100 + k);
            setflag(base, (x >> 20) & 1);
            g_wrong = w;
            if (!run_case(rec))
                rejected++;
            g_wrong = 0;
        }
        if (rejected == 0)
            fprintf(stderr, "st05 Title_init_object_tables: the wrong model %u is not rejected\n", w);
        FT_CHECK(rejected > 0);
    }

    memcpy(ps1ram, saved, PS1_RAM_SIZE);
    memcpy(g_scratch, ssaved, PS1_SCRATCH_SIZE);
    FT_CHECK(memcmp(ps1ram, saved, PS1_RAM_SIZE) == 0 && memcmp(g_scratch, ssaved, PS1_SCRATCH_SIZE) == 0);
}
