/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, table placements and expected values derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `Stage_effect_pickup_test` (src/main/game_80043F34.c, 296 bytes, the pick-up test of a stage effect record, m7-userpath41). The asm is func_80046A0C.s of the matching
 * build's split, in the order of its accesses (rec = the argument, k = the byte rec+3, a = the byte rec+0xA):
 *
 *   - r = the UNSIGNED halfword at Pickup_reach + k*8 + a*2; lim = 2r + 0x64 (words);
 *   - x: (s16)Player_work_pos - (s16)rec[0x38] + r + 0x32 > lim (unsigned compare): return;
 *   - z: (s16)D_800B51C8 - (s16)rec[0x3C] + r + 0x32 > lim (unsigned): return;
 *   - y: (s16)D_800B51C6 - (s16)rec[0x3A] + r > 2r + 0x96 (unsigned): return;
 *   - rec[8] = 5 (before the call);
 *   - k == 0: Game_zenny_add(the unsigned halfword at Pickup_amounts + row*16 + a*2, 0, 0); else Player_change_life(the unsigned halfword at Pickup_life_amounts + row*16 + a*2, 0);
 *     row = the SIGNED byte Game_stage_mode.
 *
 * Game_zenny_add and Player_change_life are asm in another object: recording doubles here (the generic hook ft_gen_hook, kinds FTG_43294 and FTG_43340; wraps.c). The hook saves the whole RAM and
 * scratchpad (model run) or compares with it (C run), so that a store after the call, or a missing store before it, is seen.
 *
 * Expectations: (1) the literal rows `rows`: the whole RAM and scratchpad after the call = the entry image plus the row's one store (rec[8] = 5 when the box test passes), the call log literal, the
 * far-store controls rejected; (2) `model()` against the C on seeded random cases (both kinds, reaches from 0 to 0xFFFF, positions on and next to every boundary of the three compares, negative
 * coordinates, rows from -128 to 127): images, call logs and the images at the call equal; (3) the flawed models F_* (each reads or tests the way a careless reading of the asm would), each differing
 * from the C on at least three runs. */
#include "chain.h"
#include "fullmem.h"

#include "gamehelpers.h"
#include "memmap.h"
#include "wraps.h"

#define OFF_REACH 0x00097EECu /* Pickup_reach */
#define OFF_TAB0 0x0008A678u  /* Pickup_amounts */
#define OFF_TAB1 0x0008A680u  /* Pickup_life_amounts */
#define OFF_ROW 0x000C1B6Bu   /* Game_stage_mode (a byte) */
#define OFF_PX 0x000B51C4u    /* Player_work_pos */
#define OFF_PY 0x000B51C6u
#define OFF_PZ 0x000B51C8u
#define ROW_REC 0x00130000u

enum {
    F_NONE,
    F_X_SIGNED,     /* the x compare signed */
    F_Z_SIGNED,     /* the z compare signed */
    F_Y_SIGNED,     /* the y compare signed */
    F_Y_LIM_64,     /* y limit 2r + 0x64 */
    F_X_NO_32,      /* x without the + 0x32 */
    F_Z_NO_32,      /* z without the + 0x32 */
    F_Y_ADD_32,     /* y with + 0x32 */
    F_REACH_SIGNED, /* the reach loaded signed */
    F_REACH_K4,     /* kind stride 4 */
    F_REACH_A1,     /* entry stride 1 */
    F_LIM_R,        /* limit r + 0x64 */
    F_STATE_4,      /* rec[8] = 4 */
    F_STATE_NONE,   /* rec[8] not stored */
    F_KIND_INV,     /* kind 0 and the others swapped */
    F_ROW_UNSIGNED, /* the row byte unsigned */
    F_ROW_STRIDE8,  /* row stride 8 */
    F_TAB_SWAP,     /* the two tables swapped */
    F_AMT_SIGNED,   /* the amount loaded signed */
    F_MODE_1,       /* mode 1 */
    F_Z_FROM_Y,     /* the z compare against rec+0x3A */
    F_AMT_A1,       /* the amount entry stride 1 */
    F_NFLAW
};
static int flaw;
#define FL(n) (flaw == (n))

typedef struct {
    u32 rec;                 /* RAM offset */
    u32 k, a;                /* rec[3], rec[0xA] */
    u32 reach;               /* the halfword of the reach table */
    s16 pos[3];              /* rec+0x38, +0x3A, +0x3C (x, y, z) */
    s16 pl[3];               /* the player x, y, z */
    s32 row;                 /* Game_stage_mode */
    u32 amt0, amt1;          /* the amount halfwords of the two tables for this row and entry */
} Case;

typedef struct {
    unsigned n;
    int kind[2];
    s32 a[2], b[2], c[2];
} Log;

static Log lg;
static Case cur;
static int snapmode; /* 0 none, 1 save the image at the call, 2 compare with it */
static unsigned entry_bad, n_entry_checks;
static FmImg im_base, im_entry, im_c, im_m, im_want, im_call, im_now, saved;
static unsigned fx_fail, rej[F_NFLAW], flawruns[F_NFLAW], n_far, n_far_ok, n_cases, n_bad;
static unsigned st_pass, st_k0, st_kn, st_big, st_neg_row;

static u32 rd16(u32 off) {
    u16 v;

    memcpy(&v, ps1ram + off, 2);
    return v;
}
static void w16(u32 off, u32 v) {
    u16 h = (u16)v;

    memcpy(ps1ram + off, &h, 2);
}

static long long hook(int kind, long long a, long long b, long long c) {
    if (lg.n < 2) {
        lg.kind[lg.n] = kind;
        lg.a[lg.n] = (s32)a;
        lg.b[lg.n] = (s32)b;
        lg.c[lg.n] = (s32)c;
    }
    lg.n++;
    if (snapmode == 1) {
        fm_save(&im_call);
    } else if (snapmode == 2) {
        fm_save(&im_now);
        n_entry_checks++;
        if (!fm_equal(&im_now, &im_call)) {
            if (entry_bad == 0)
                (void)fm_cmp("Stage_effect_pickup_test", "the image at the call", &im_call, &im_now);
            entry_bad++;
        }
    }
    return 0;
}

/* the model: the asm in its order of access, on the RAM image */
static void model(void) {
    u32 rec = cur.rec, k = ps1ram[rec + 3], a = ps1ram[rec + 0xA];
    u32 rr = rd16(OFF_REACH + (FL(F_REACH_K4) ? k * 4 : k * 8) + (FL(F_REACH_A1) ? a : a * 2));
    s32 sr, row;
    u32 lim, x, y, z, amt;
    s32 dx, dy, dz;

    if (FL(F_REACH_SIGNED))
        rr = (u32)(s32)(s16)rr;
    sr = (s32)rr;
    lim = (u32)(2 * sr + 0x64);
    if (FL(F_LIM_R))
        lim = (u32)(sr + 0x64);
    dx = (s32)(s16)rd16(OFF_PX) - (s32)(s16)rd16(rec + 0x38);
    x = (u32)(dx + sr + (FL(F_X_NO_32) ? 0 : 0x32));
    if (FL(F_X_SIGNED) ? (s32)x > (s32)lim : x > lim)
        return;
    dz = (s32)(s16)rd16(OFF_PZ) - (s32)(s16)rd16(rec + (FL(F_Z_FROM_Y) ? 0x3A : 0x3C));
    z = (u32)(dz + sr + (FL(F_Z_NO_32) ? 0 : 0x32));
    if (FL(F_Z_SIGNED) ? (s32)z > (s32)lim : z > lim)
        return;
    dy = (s32)(s16)rd16(OFF_PY) - (s32)(s16)rd16(rec + 0x3A);
    y = (u32)(dy + sr + (FL(F_Y_ADD_32) ? 0x32 : 0));
    {
        u32 ylim = (u32)(2 * sr + (FL(F_Y_LIM_64) ? 0x64 : 0x96));

        if (FL(F_Y_SIGNED) ? (s32)y > (s32)ylim : y > ylim)
            return;
    }
    if (!FL(F_STATE_NONE))
        ps1ram[rec + 8] = FL(F_STATE_4) ? 4 : 5;
    row = FL(F_ROW_UNSIGNED) ? (s32)ps1ram[OFF_ROW] : (s32)(s8)ps1ram[OFF_ROW];
    {
        int zero_kind = FL(F_KIND_INV) ? k != 0 : k == 0;
        u32 tab = (zero_kind != FL(F_TAB_SWAP)) ? OFF_TAB0 : OFF_TAB1;

        amt = rd16(tab + (u32)(row * (FL(F_ROW_STRIDE8) ? 8 : 16)) + (FL(F_AMT_A1) ? a : a * 2));
        if (FL(F_AMT_SIGNED))
            amt = (u32)(s32)(s16)amt;
        if (zero_kind)
            (void)hook(FTG_43294, (long long)(s32)amt, FL(F_MODE_1) ? 1 : 0, 0);
        else
            (void)hook(FTG_43340, (long long)(s32)amt, FL(F_MODE_1) ? 1 : 0, 0);
    }
}

static void setup(const Case *c) {
    fm_load(&im_base);
    cur = *c;
    ps1ram[c->rec + 3] = (u8)c->k;
    ps1ram[c->rec + 0xA] = (u8)c->a;
    w16(OFF_REACH + c->k * 8 + c->a * 2, c->reach);
    w16(c->rec + 0x38, (u16)c->pos[0]);
    w16(c->rec + 0x3A, (u16)c->pos[1]);
    w16(c->rec + 0x3C, (u16)c->pos[2]);
    w16(OFF_PX, (u16)c->pl[0]);
    w16(OFF_PY, (u16)c->pl[1]);
    w16(OFF_PZ, (u16)c->pl[2]);
    ps1ram[OFF_ROW] = (u8)c->row;
    w16(OFF_TAB0 + (u32)(c->row * 16) + c->a * 2, c->amt0);
    w16(OFF_TAB1 + (u32)(c->row * 16) + c->a * 2, c->amt1);
}

static int same_log(const Log *a, const Log *b) {
    return memcmp(a, b, sizeof(Log)) == 0;
}

typedef struct {
    const char *name;
    Case c;
    int passes;     /* the box test passes: rec[8] = 5 and one call */
    Log want;
} Row;

#define ROWC(k, a, reach, px, py, pz, ox, oy, oz, row, a0, a1) {ROW_REC, k, a, reach, {ox, oy, oz}, {px, py, pz}, row, a0, a1}
#define NOCALL {0}
#define K0(amt) {1, {FTG_43294}, {amt}, {0}, {0}}
#define KN(amt) {1, {FTG_43340}, {amt}, {0}, {0}}

/* every row: r is the reach, the box is (x, z): |d| <= r + 0x32 on the unsigned scale, (y): -r <= dy <= r + 0x96 */
static const Row rows[] = {
    {"kind 0, player on the record: Game_zenny_add with the amount of table 0", ROWC(0, 0, 0x10, 100, 200, 300, 100, 200, 300, 3, 0x1234, 0x4321), 1, K0(0x1234)},
    {"kind 1, entry 2, row -2: Player_change_life with the amount of table 1", ROWC(1, 2, 0x10, 100, 200, 300, 100, 200, 300, -2, 0x1234, 0x4321), 1, KN(0x4321)},
    {"x on the limit (dx = r + 0x32 = 0x42)", ROWC(0, 0, 0x10, 0x142, 200, 300, 0x100, 200, 300, 0, 0x111, 0x222), 1, K0(0x111)},
    {"x one over the limit (0x43)", ROWC(0, 0, 0x10, 0x143, 200, 300, 0x100, 200, 300, 0, 0x111, 0x222), 0, NOCALL},
    {"x on the lower limit (dx = -(r + 0x32))", ROWC(0, 0, 0x10, 0x100 - 0x42, 200, 300, 0x100, 200, 300, 0, 0x111, 0x222), 1, K0(0x111)},
    {"x one under the lower limit (wraps as unsigned)", ROWC(0, 0, 0x10, 0x100 - 0x43, 200, 300, 0x100, 200, 300, 0, 0x111, 0x222), 0, NOCALL},
    {"z on the limit (dz = 0x42)", ROWC(0, 0, 0x10, 100, 200, 0x142, 100, 200, 0x100, 0, 0x111, 0x222), 1, K0(0x111)},
    {"z one over the limit", ROWC(0, 0, 0x10, 100, 200, 0x143, 100, 200, 0x100, 0, 0x111, 0x222), 0, NOCALL},
    {"z one under the lower limit", ROWC(0, 0, 0x10, 100, 200, 0x100 - 0x43, 100, 200, 0x100, 0, 0x111, 0x222), 0, NOCALL},
    {"y on the upper limit (dy = r + 0x96 = 0xA6)", ROWC(0, 0, 0x10, 100, 0x100 + 0xA6, 300, 100, 0x100, 300, 0, 0x111, 0x222), 1, K0(0x111)},
    {"y one over the upper limit", ROWC(0, 0, 0x10, 100, 0x100 + 0xA7, 300, 100, 0x100, 300, 0, 0x111, 0x222), 0, NOCALL},
    {"y on the lower limit (dy = -r)", ROWC(0, 0, 0x10, 100, 0x100 - 0x10, 300, 100, 0x100, 300, 0, 0x111, 0x222), 1, K0(0x111)},
    {"y one under the lower limit", ROWC(0, 0, 0x10, 100, 0x100 - 0x11, 300, 100, 0x100, 300, 0, 0x111, 0x222), 0, NOCALL},
    {"negative coordinates inside", ROWC(0, 0, 0x100, -100, -200, -300, 50, 20, -310, 0, 0x555, 0x666), 1, K0(0x555)},
    {"the reach 0xFFFF is unsigned (a signed -1 would reject)", ROWC(1, 0, 0xFFFF, 1000, 0, 0, 0, 0, 0, 0, 0x777, 0x888), 1, KN(0x888)},
    {"the amount 0xFFFF is unsigned", ROWC(0, 0, 0x10, 0, 0, 0, 0, 0, 0, 0, 0xFFFF, 0xFFFE), 1, K0(0xFFFF)},
    {"row 127", ROWC(1, 3, 0x10, 0, 0, 0, 0, 0, 0, 127, 0x1111, 0x2222), 1, KN(0x2222)},
    {"row -128 (the signed byte)", ROWC(1, 3, 0x10, 0, 0, 0, 0, 0, 0, -128, 0x1111, 0x2222), 1, KN(0x2222)},
};

static void put8(FmImg *im, u32 off, u8 v) {
    im->ram[off] = v;
}

static int row_run(const Row *r, unsigned idx) {
    Case c = r->c;
    int ok;
    Log log_m;

    setup(&c);
    fm_save(&im_entry);
    memset(&lg, 0, sizeof(lg));
    entry_bad = 0;
    snapmode = 1;
    model();
    snapmode = 0;
    fm_save(&im_m);
    log_m = lg;
    fm_load(&im_entry);
    memset(&lg, 0, sizeof(lg));
    ft_gen_hook = hook;
    snapmode = 2;
    Stage_effect_pickup_test(ps1ram + c.rec);
    snapmode = 0;
    ft_gen_hook = NULL;
    fm_save(&im_c);
    fm_copy(&im_want, &im_entry);
    if (r->passes)
        put8(&im_want, c.rec + 8, 5);
    ok = !fm_cmp(r->name, "the C", &im_want, &im_c) && !fm_cmp(r->name, "the model", &im_want, &im_m);
    ok = ok && same_log(&lg, &r->want) && same_log(&log_m, &r->want) && entry_bad == 0;
    if (!ok) {
        fx_fail++;
        fprintf(stderr, "Stage_effect_pickup_test: row %u (%s) failed (calls %u: kind %d amount %d)\n", idx + 1, r->name, lg.n, lg.kind[0], lg.a[0]);
    }
    FT_CHECK(ok);
    n_far_ok += (unsigned)fm_far_controls(&im_want, &im_c, &im_m, &n_far);
    return ok;
}

/* ---- the random cases ---- */
static s16 s16r(void) {
    switch (rng() % 4) {
    case 0:
        return (s16)(rng() % 64);
    case 1:
        return (s16)(rng() & 0xFFFF);
    case 2:
        return (s16)(-(s32)(rng() % 3000));
    default:
        return (s16)(rng() % 3000);
    }
}

/* the player's coordinate for a target v of the unsigned sum (d + r + off): d = v - r - off; the coordinate pos + d when it fits a halfword, else a random one */
static s16 aim(s16 pos, u32 v, u32 r, u32 off) {
    s32 d = (s32)(v - r - off);
    s32 p = (s32)pos + d;

    return (p >= -32768 && p <= 32767) ? (s16)p : s16r();
}

static void gen_case(Case *c) {
    u32 r, lim, v;
    unsigned sel;

    memset(c, 0, sizeof(*c));
    do {
        c->rec = 0x2000u + (rng() % (0x1E0000u / 4)) * 4;
    } while ((c->rec + 0x80 > OFF_REACH - 0x40 && c->rec < OFF_REACH + 0xA40) || (c->rec + 0x80 > OFF_TAB0 - 0x900 && c->rec < OFF_TAB1 + 0xC00) || (c->rec + 0x80 > OFF_PX - 0x40 && c->rec < OFF_PX + 0x40) ||
             (c->rec + 0x80 > (OFF_ROW & ~3u) - 0x40 && c->rec < (OFF_ROW & ~3u) + 0x40));
    c->k = rng() % 4 == 0 ? (rng() % 2 ? 0 : rng() % 256) : rng() % 8;
    c->a = rng() % 4 == 0 ? rng() % 256 : rng() % 8;
    switch (rng() % 5) {
    case 0:
        r = 0;
        break;
    case 1:
    case 2:
        r = rng() % 0x100;
        break;
    case 3:
        r = rng() % 0x8000;
        break;
    default:
        r = 0x8000 + rng() % 0x8000;
        break;
    }
    c->reach = r;
    c->row = rng() % 3 == 0 ? (rng() % 2 ? -128 : 127) : (s32)(rng() % 256) - 128;
    c->amt0 = rng() % 5 == 0 ? 0x8000 + rng() % 0x8000 : rng() & 0xFFFF;
    c->amt1 = rng() & 0xFFFF;
    c->pos[0] = s16r();
    c->pos[1] = s16r();
    c->pos[2] = s16r();
    lim = 2 * r + 0x64;
    /* x, z: the target of (d + r + 0x32) inside [0, lim], on or next to a boundary, or far out */
    sel = rng() % 8;
    v = sel < 4 ? rng() % (lim + 1) : sel == 4 ? 0 : sel == 5 ? lim : sel == 6 ? lim + 1 : (u32)-1;
    c->pl[0] = aim(c->pos[0], v, r, 0x32);
    sel = rng() % 8;
    v = sel < 4 ? rng() % (lim + 1) : sel == 4 ? 0 : sel == 5 ? lim : sel == 6 ? lim + 1 : (u32)-1;
    c->pl[2] = aim(c->pos[2], v, r, 0x32);
    /* y: the target of (d + r) inside [0, 2r + 0x96] */
    lim = 2 * r + 0x96;
    sel = rng() % 8;
    v = sel < 4 ? rng() % (lim + 1) : sel == 4 ? 0 : sel == 5 ? lim : sel == 6 ? lim + 1 : (u32)-1;
    c->pl[1] = aim(c->pos[1], v, r, 0);
    /* a share of the cases is inside all three: re-aim the x and z targets */
    if (rng() % 2) {
        c->pl[0] = aim(c->pos[0], rng() % (2 * r + 0x65), r, 0x32);
        c->pl[2] = aim(c->pos[2], rng() % (2 * r + 0x65), r, 0x32);
        c->pl[1] = aim(c->pos[1], rng() % (2 * r + 0x97), r, 0);
    }
}

static void run_case(void) {
    Case c;
    Log log_m;
    int ok, f;

    gen_case(&c);
    setup(&c);
    /* neighbours of the used table entries, so that a wrong stride or a wrong table reads other data */
    fm_save(&im_entry);
    memset(&lg, 0, sizeof(lg));
    snapmode = 1;
    model();
    snapmode = 0;
    log_m = lg;
    fm_save(&im_m);
    fm_load(&im_entry);
    memset(&lg, 0, sizeof(lg));
    ft_gen_hook = hook;
    snapmode = 2;
    Stage_effect_pickup_test(ps1ram + c.rec);
    snapmode = 0;
    ft_gen_hook = NULL;
    fm_save(&im_c);
    ok = fm_equal(&im_c, &im_m) && same_log(&lg, &log_m) && lg.n <= 1;
    if (!ok) {
        fprintf(stderr, "Stage_effect_pickup_test: random case %u (k %u a %u reach 0x%X row %d): the C and the model differ (calls %u/%u)\n", n_cases, c.k, c.a, c.reach, c.row, lg.n, log_m.n);
        (void)fm_cmp("random case", "the C", &im_m, &im_c);
        n_bad++;
    }
    FT_CHECK(ok);
    st_pass += log_m.n;
    st_k0 += log_m.n && c.k == 0;
    st_kn += log_m.n && c.k != 0;
    st_big += c.reach >= 0x8000;
    st_neg_row += c.row < 0;
    if (n_cases % 8 == 0) {
        fm_copy(&im_want, &im_m);
        n_far_ok += (unsigned)fm_far_controls(&im_want, &im_c, &im_m, &n_far);
    }
    for (f = F_NONE + 1; f < F_NFLAW; f++) {
        Log log_f;
        int diff;

        fm_load(&im_entry);
        memset(&lg, 0, sizeof(lg));
        flaw = f;
        snapmode = 0;
        model();
        flaw = F_NONE;
        log_f = lg;
        diff = !same_log(&log_f, &log_m) || memcmp(ps1ram + c.rec, im_c.ram + c.rec, 0x80) != 0;
        flawruns[f]++;
        rej[f] += diff;
    }
    n_cases++;
}

void functest_Stage_effect_pickup_test(void) {
    unsigned i, nrows = (unsigned)(sizeof(rows) / sizeof(rows[0]));
    int f;

    fm_save(&saved);
    fm_pattern();
    fm_save(&im_base);
    for (i = 0; i < nrows; i++)
        row_run(&rows[i], i);
    FT_CHECK(fx_fail == 0);
    FT_CHECK(n_far == 2 * nrows && n_far_ok == n_far);
    ch_seed(0x46A0Cu);
    for (i = 0; i < 4000; i++)
        run_case();
    if (getenv("FT_COUNTS") != NULL)
        fprintf(stderr, "80046A0C counts: cases %u passes %u kind0 %u kindN %u big %u negrow %u entry checks %u\n", n_cases, st_pass, st_k0, st_kn, st_big, st_neg_row, n_entry_checks);
    FT_CHECK(n_bad == 0 && entry_bad == 0);
    FT_CHECK(st_k0 > 300 && st_kn > 300 && st_big > 300 && st_neg_row > 300);
    FT_CHECK(n_far > 100 && n_far_ok == n_far);
    for (f = F_NONE + 1; f < F_NFLAW; f++) {
        if (rej[f] < 3)
            fprintf(stderr, "Stage_effect_pickup_test: the flawed model %d was rejected only %u times in %u runs\n", f, rej[f], flawruns[f]);
        FT_CHECK(rej[f] >= 3);
    }
    printf("Stage_effect_pickup_test: %u rows + %u cases; %u far-store controls; flawed models rejected:", nrows, n_cases, n_far);
    for (f = F_NONE + 1; f < F_NFLAW; f++)
        printf(" %u/%u", rej[f], flawruns[f]);
    printf("\n");
    fm_load(&saved);
}
