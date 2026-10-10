/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, flag masks and halfword values derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `func_800441CC` (src/main/game_80043F34.c): the per-step handler of the stage effect record that func_80043F70 sets up (the
 * play path's stop after m7-userpath21). The asm is func_800441CC.s of the matching build's split. With R the record (a0), P the player position D_800B51C4,
 * D_800B51C6, D_800B51C8 (halfwords), T the byte table D_80097DDC and F the word D_800B5338, the function
 *
 *   - calls the handler D_8008A214[R[9]] with R (a table of code addresses), then reads the rest of the record: v = T[(s8)R[0xD]] (a byte, zero-extended) and the kind
 *     k = (s8)R[0xE] (signed): any kind but 0 and 1 ends there;
 *   - kind 1: starts an effect with a = R + 0x38, b = (s16 at R + 0x3E) / 2 (rounded toward zero: the asm adds the sign bit, then shifts), c = 0, d = 0x4000, e = R[1], f = D_800986C0,
 *     g = v | 0x10000000, h = 0, i = 0x80 (func_800341BC);
 *   - kind 0, R[3] & 0x40 set: the same with d = 0xA000; R[3] != 6 (and 0x40 clear): d = 0xC000; R[3] == 6 and (s8)R[0xF] == 0: d = 0xC000 and g = 0x31000000;
 *   - kind 0, R[3] == 6, (s8)R[0xF] != 0: no effect; with dx = P[0] - s16(R+0x38), dy = P[2 bytes later] - s16(R+0x3A), dz = ... - s16(R+0x3C) and lim = the half as
 *     above, when lim * lim (32-bit, unsigned compare) >= dx * dx + dy * dy + dz * dz (32-bit) and the signed byte D_800B5224 is zero: F |= 0x10000000, then
 *     F = (F & ~0x00FFFFFF) | ((F & 0x00FFFFFF) + w) | 0x01000000 with w = 0x30 for (s8)R[0xF] == 2, 0x40 for 3, else 0x20 (the second statement reads F again).
 *
 * The callees are **recording doubles** (wraps.h: func_800341BC's own `ft_hook_func_800341BC`; the three handlers through a private R4 table, pc_r4_install): each logs
 * its arguments (a pointer as the RAM offset it points to) in call order, and a handler may store one scripted byte into the image (a handler that changes the record
 * is how the order "handler first, record fields read afterwards" is observed).
 *
 * Two independent expectations: (1) the literal rows `fx`: the expected call list as numbers and the expected stores (the word F; the handler's scripted byte), the
 * expected complete RAM image being the initial image plus exactly those stores, compared byte for byte with the C's result and with the model's (all 2 MiB; a stray
 * store in either is a difference, and `fi_control` applies one to both and the literal comparison must reject it); (2) `model()`, the asm in its access order (the
 * handler call first; the signed byte reads; the squares in 32 bits), run on the same start image before the C: the call list and the windows around the record and
 * the globals, for the literal rows and for 6,000 seeded random cases (the record at random words of RAM, also overlapping the globals it reads and writes: the
 * player position, F, D_800B5224). Named paths are counted and asserted. */
#include "functest.h"
#include "fullimg.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "r4.h"
#include "runtime.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

void func_800441CC(u8 *arg0);

#define TAB 0x8A214u  /* D_8008A214: the handler table (code addresses) */
#define BYT 0x97DDCu  /* D_80097DDC: the colour byte table */
#define PX 0xB51C4u   /* D_800B51C4, D_800B51C6, D_800B51C8: the player position */
#define F5224 0xB5224u
#define F5338 0xB5338u
#define AREA 0x986C0u /* D_800986C0 */
#define H_A (PS1_KSEG0_BASE | 0x12340U)
#define H_B (PS1_KSEG0_BASE | 0x12380U)
#define H_C (PS1_KSEG0_BASE | 0x123C0U)
#define K_H0 100 /* the handler of table index 0..2: K_H0 + index */
#define K_FX 1   /* the effect */
#define MAXCALL 4

typedef struct {
    int kind;
    long long v[9];
} Call;
typedef struct {
    u32 n;
    Call c[MAXCALL];
} Log;

typedef struct {
    u32 off; /* the byte stored after the handler's call: ps1ram[rec + off] = val (0: none) */
    u8 val;
} HSet;

static Log lg;
static HSet hset;
static u32 hrec_base; /* the record's offset, for the scripted store */

static u32 hoff(const u8 *p) {
    return (u32)(p - ps1ram);
}
static void log_call(int kind, const long long *v, int nv) {
    int i;

    FT_CHECK(lg.n < MAXCALL);
    if (lg.n >= MAXCALL)
        return;
    lg.c[lg.n].kind = kind;
    for (i = 0; i < 9; i++)
        lg.c[lg.n].v[i] = i < nv ? v[i] : 0;
    lg.n++;
}
static s32 h41bc(u8 *a, s32 b, s32 c, s32 d, s32 e, u8 *f, s32 g, s32 h, s32 i) {
    long long v[9];

    v[0] = hoff(a);
    v[1] = b;
    v[2] = c;
    v[3] = d;
    v[4] = e;
    v[5] = hoff(f);
    v[6] = g;
    v[7] = h;
    v[8] = i;
    log_call(K_FX, v, 9);
    return 0;
}
static void handler(int idx, u8 *rec) {
    long long v[1];

    v[0] = hoff(rec);
    log_call(K_H0 + idx, v, 1);
    if (hset.off != 0)
        ps1ram[hrec_base + hset.off] = hset.val;
}
static void h_a(u8 *r) {
    handler(0, r);
}
static void h_b(u8 *r) {
    handler(1, r);
}
static void h_c(u8 *r) {
    handler(2, r);
}
static const Ps1FnEntry r4_e[] = {{H_A, (void (*)(void))h_a}, {H_B, (void (*)(void))h_b}, {H_C, (void (*)(void))h_c}};
static const char *const r4_n[] = {"h_a", "h_b", "h_c"};
static const Ps1FnTable r4_t = {r4_e, r4_n, 3, NULL, 0};

static void install(void) {
    ft_hook_func_800341BC = h41bc;
    pc_r4_install(&r4_t);
}
static void uninstall(void) {
    ft_hook_func_800341BC = NULL;
    pc_r4_install(NULL);
}

static u32 rd32(const u8 *p) {
    u32 v;

    memcpy(&v, p, 4);
    return v;
}
static s32 rds16(const u8 *p) {
    s16 v;

    memcpy(&v, p, 2);
    return v;
}
static void wr32(u32 off, u32 v) {
    memcpy(ps1ram + off, &v, 4);
}
static void wr16(u32 off, s32 v) {
    s16 h = (s16)v;

    memcpy(ps1ram + off, &h, 2);
}

static u32 rng_state = 0x441CCu;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

typedef struct {
    unsigned n_cases, n_k0, n_k1, n_other, n_flag40, n_plain, n_f0, n_dist, n_taken, n_blocked_5224, n_far, n_f2, n_f3, n_fneg, n_wneg, n_hset, n_overlap, n_big;
} Counts;
static Counts ct;

/* func_800441CC.s: the asm in its order, on the image in ps1ram, with the same doubles */
static void model(u32 rec) {
    u8 *r = ps1ram + rec, *h;
    u32 tab, s0 = rec, v, fl, f;
    s32 kind, a3, e, b;
    u32 d_;
    long long l[9];
    u32 w;

    /* lbu v0, 9(s0); lw v0, D_8008A214(v0*4); jalr */
    tab = rd32(ps1ram + TAB + 4u * r[9]);
    h = NULL;
    if (tab == H_A)
        h_a(r);
    else if (tab == H_B)
        h_b(r);
    else if (tab == H_C)
        h_c(r);
    (void)h;
    /* lb v0, 0xD(s0); lb v1, 0xE(s0); lbu t1, D_80097DDC(v0) */
    v = ps1ram[BYT + (u32)(s32)(s8)ps1ram[s0 + 0xD]];
    kind = (s8)ps1ram[s0 + 0xE];
    if (kind == 1) {
        a3 = 0x4000;
        goto call;
    }
    if (kind >= 2 || kind != 0)
        return;
    fl = ps1ram[s0 + 3];
    if (fl & 0x40) {
        a3 = 0xA000;
        goto call;
    }
    if (fl != 6) {
        a3 = 0xC000;
        goto call;
    }
    if ((s8)ps1ram[s0 + 0xF] == 0) {
        /* ori a3, 0xC000; lhu v1, 0x3E; lbu t0, 1; sp14 = D_800986C0; v0 = 0x31000000 */
        d_ = 0xC000;
        w = 0x31000000;
        goto call2;
    }
    {
        s32 dx, dy, dz, lim, prod;
        u32 t0, a1, a0, sum, lim2;
        u32 fv;

        dx = rds16(ps1ram + PX) - rds16(ps1ram + s0 + 0x38);
        a1 = (u32)(dx * dx);
        dy = rds16(ps1ram + PX + 2) - rds16(ps1ram + s0 + 0x3A);
        a0 = (u32)(dy * dy);
        dz = rds16(ps1ram + PX + 4) - rds16(ps1ram + s0 + 0x3C);
        t0 = (u32)(dz * dz);
        {
            u32 hw = (u16)rds16(ps1ram + s0 + 0x3E);
            u32 sh = hw << 16;

            lim = (s32)((s32)sh >> 16) + (s32)(sh >> 31);
            lim >>= 1;
        }
        prod = lim * lim;
        lim2 = (u32)prod;
        sum = a1 + a0 + t0;
        if (lim2 < sum)
            return;
        if ((s8)ps1ram[F5224] != 0)
            return;
        fv = rd32(ps1ram + F5338) | 0x10000000u;
        wr32(F5338, fv);
        f = (u32)(s32)(s8)ps1ram[s0 + 0xF];
        if ((s32)f == 2)
            e = 0x30;
        else if ((s32)f < 3)
            e = 0x20;
        else if ((s32)f == 3)
            e = 0x40;
        else
            e = 0x20;
        {
            u32 x = rd32(ps1ram + F5338);

            wr32(F5338, (x & ~0x00FFFFFFu) | ((x & 0x00FFFFFFu) + (u32)e) | 0x01000000u);
        }
        return;
    }
call:
    d_ = (u32)a3;
    w = v | 0x10000000u;
call2:
    {
        u32 hw = (u16)rds16(ps1ram + s0 + 0x3E);
        u32 sh = hw << 16;

        b = (s32)((s32)sh >> 16) + (s32)(sh >> 31);
        b >>= 1;
    }
    e = ps1ram[s0 + 1];
    l[0] = s0 + 0x38;
    l[1] = b;
    l[2] = 0;
    l[3] = (s32)d_;
    l[4] = e;
    l[5] = AREA;
    l[6] = (s32)w;
    l[7] = 0;
    l[8] = 0x80;
    log_call(K_FX, l, 9);
}

/* the record's fields */
typedef struct {
    u8 f01, f03, f09, f0D, f0E, f0F;
    s16 x, y, z, w;
} Rf;

/* the starting image: the tables, the player, the flag bytes, the word F; the record's fields over a recognisable fill (0x5A: the unwritten bytes of the record stay) */
typedef struct {
    s16 px, py, pz;
    u8 f5224;
    u32 fw;
    u8 tab_byte[5]; /* D_80097DDB..D_80097DDF: the byte before the table, then T[0..3] */
    u8 handler;     /* the table entry index 0..2 of f09: which handler the table gives */
} Start;

static void set_start(u32 rec, const Rf *f, const Start *s) {
    u32 i;

    for (i = 0; i < 0x48; i++)
        ps1ram[rec + i] = 0x5A;
    ps1ram[rec + 1] = f->f01;
    ps1ram[rec + 3] = f->f03;
    ps1ram[rec + 9] = f->f09;
    ps1ram[rec + 0xD] = f->f0D;
    ps1ram[rec + 0xE] = f->f0E;
    ps1ram[rec + 0xF] = f->f0F;
    wr16(rec + 0x38, f->x);
    wr16(rec + 0x3A, f->y);
    wr16(rec + 0x3C, f->z);
    wr16(rec + 0x3E, f->w);
    wr16(PX, s->px);
    wr16(PX + 2, s->py);
    wr16(PX + 4, s->pz);
    ps1ram[F5224] = s->f5224;
    wr32(F5338, s->fw);
    for (i = 0; i < 5; i++)
        ps1ram[BYT - 1 + i] = s->tab_byte[i];
    for (i = 0; i < 8; i++)
        wr32(TAB + 4 * i, i < 3 ? (i == 0 ? H_A : i == 1 ? H_B : H_C) : PS1_KSEG0_BASE + 0x1000u * i);
}

static u8 img_start[PS1_RAM_SIZE], img_c[PS1_RAM_SIZE], img_m[PS1_RAM_SIZE], img_want[PS1_RAM_SIZE];
static Log log_c, log_m;
static unsigned fail_rows;

static int same_log(const Log *a, const Log *b) {
    u32 i;
    int k;

    if (a->n != b->n)
        return 0;
    for (i = 0; i < a->n; i++) {
        if (a->c[i].kind != b->c[i].kind)
            return 0;
        for (k = 0; k < 9; k++)
            if (a->c[i].v[k] != b->c[i].v[k])
                return 0;
    }
    return 1;
}

/* runs the model, then the C, from the start image (taken from ps1ram now); fills log_m / img_m and log_c / img_c */
static void run_both(u32 rec) {
    memcpy(img_start, ps1ram, PS1_RAM_SIZE);
    memset(&lg, 0, sizeof(lg));
    hrec_base = rec;
    model(rec);
    log_m = lg;
    memcpy(img_m, ps1ram, PS1_RAM_SIZE);
    memcpy(ps1ram, img_start, PS1_RAM_SIZE);
    memset(&lg, 0, sizeof(lg));
    func_800441CC(ps1ram + rec);
    log_c = lg;
    memcpy(img_c, ps1ram, PS1_RAM_SIZE);
    memcpy(ps1ram, img_start, PS1_RAM_SIZE);
}

/* a literal row: the expected calls (handler id 0..2; then the effect's b, d, g, or none) and stores */
typedef struct {
    const char *name;
    u32 rec;
    Rf f;
    Start s;
    HSet hs;
    int hid;         /* the handler the row's f09 selects (0..2): the first call, K_H0 + hid, with argument rec */
    int fx;          /* the effect is started */
    s32 b, d, g;     /* its arguments b, d, g (a = rec + 0x38, c = 0, e = f01, f = D_800986C0, h = 0, i = 0x80) */
    int new_fw;      /* F is stored: the value in nfw */
    u32 nfw;
} Row;

#define S0 {.px = 0, .py = 0, .pz = 0, .f5224 = 0, .fw = 0x00ABCDEF, .tab_byte = {0x5A, 0x01, 0x07, 0x80, 0x33}}
#define S_P(x, y, z) {.px = (x), .py = (y), .pz = (z), .f5224 = 0, .fw = 0x00ABCDEF, .tab_byte = {0x5A, 0x01, 0x07, 0x80, 0x33}}

static const Row rows[] = {
    /* the effect: kinds and flags (T = {1, 7, 0x80, 0x33}, f0D selects) */
    {.name = "kind 1: d 0x4000, g = T[1] | 0x10000000, b = 100 / 2", .rec = 0x00120000, .f = {.f01 = 0x23, .f03 = 0, .f09 = 0, .f0D = 1, .f0E = 1, .f0F = 0, .x = 5, .y = 6, .z = 7, .w = 100},
     .s = S0, .hid = 0, .fx = 1, .b = 50, .d = 0x4000, .g = 0x10000007},
    {.name = "kind 0 flag 0x40: d 0xA000 (f03 = 0x41, f09 selects handler 1)", .rec = 0x00120100, .f = {.f01 = 0x24, .f03 = 0x41, .f09 = 1, .f0D = 0, .f0E = 0, .f0F = 0, .x = 5, .y = 6, .z = 7, .w = 8},
     .s = S0, .hid = 1, .fx = 1, .b = 4, .d = 0xA000, .g = 0x10000001},
    {.name = "kind 0 flag 0x46 (0x40 wins over 6): d 0xA000, f0F nonzero does not matter", .rec = 0x00120200, .f = {.f01 = 0x25, .f03 = 0x46, .f09 = 2, .f0D = 2, .f0E = 0, .f0F = 3, .x = 1, .y = 2, .z = 3, .w = 9},
     .s = S0, .hid = 2, .fx = 1, .b = 4, .d = 0xA000, .g = 0x10000080},
    {.name = "kind 0 flags 5: d 0xC000, g = T[3] | 0x10000000", .rec = 0x00120300, .f = {.f01 = 0x26, .f03 = 5, .f09 = 0, .f0D = 3, .f0E = 0, .f0F = 0, .x = 1, .y = 2, .z = 3, .w = 10},
     .s = S0, .hid = 0, .fx = 1, .b = 5, .d = 0xC000, .g = 0x10000033},
    {.name = "kind 0 flags 7 (not 6): d 0xC000", .rec = 0x00120400, .f = {.f01 = 0x27, .f03 = 7, .f09 = 0, .f0D = 1, .f0E = 0, .f0F = 0, .x = 1, .y = 2, .z = 3, .w = 11},
     .s = S0, .hid = 0, .fx = 1, .b = 5, .d = 0xC000, .g = 0x10000007},
    {.name = "kind 0 flags 6, f0F 0: d 0xC000, g = 0x31000000", .rec = 0x00120500, .f = {.f01 = 0x28, .f03 = 6, .f09 = 0, .f0D = 1, .f0E = 0, .f0F = 0, .x = 1, .y = 2, .z = 3, .w = 12},
     .s = S0, .hid = 0, .fx = 1, .b = 6, .d = 0xC000, .g = 0x31000000},
    {.name = "f0D = -1 (0xFF): the byte before the table, 0x5A", .rec = 0x00120600, .f = {.f01 = 0x29, .f03 = 5, .f09 = 0, .f0D = 0xFF, .f0E = 1, .f0F = 0, .x = 1, .y = 2, .z = 3, .w = 12},
     .s = S0, .hid = 0, .fx = 1, .b = 6, .d = 0x4000, .g = 0x1000005A},
    {.name = "the byte table value 0x80 is zero-extended: g = 0x10000080", .rec = 0x00120700, .f = {.f01 = 0x2A, .f03 = 5, .f09 = 0, .f0D = 2, .f0E = 1, .f0F = 0, .x = 1, .y = 2, .z = 3, .w = 12},
     .s = S0, .hid = 0, .fx = 1, .b = 6, .d = 0x4000, .g = 0x10000080},
    /* the radius: the halfword halved rounding toward zero */
    {.name = "w = -11: b = -5 (not -6)", .rec = 0x00120800, .f = {.f01 = 0x2B, .f03 = 5, .f09 = 0, .f0D = 1, .f0E = 1, .f0F = 0, .x = 1, .y = 2, .z = 3, .w = -11},
     .s = S0, .hid = 0, .fx = 1, .b = -5, .d = 0x4000, .g = 0x10000007},
    {.name = "w = -32768: b = -16384", .rec = 0x00120900, .f = {.f01 = 0x2C, .f03 = 5, .f09 = 0, .f0D = 1, .f0E = 1, .f0F = 0, .x = 1, .y = 2, .z = 3, .w = -32768},
     .s = S0, .hid = 0, .fx = 1, .b = -16384, .d = 0x4000, .g = 0x10000007},
    {.name = "w = 32767: b = 16383", .rec = 0x00120A00, .f = {.f01 = 0x2D, .f03 = 5, .f09 = 0, .f0D = 1, .f0E = 1, .f0F = 0, .x = 1, .y = 2, .z = 3, .w = 32767},
     .s = S0, .hid = 0, .fx = 1, .b = 16383, .d = 0x4000, .g = 0x10000007},
    /* other kinds: only the handler */
    {.name = "kind 2: only the handler", .rec = 0x00120B00, .f = {.f01 = 1, .f03 = 5, .f09 = 0, .f0D = 1, .f0E = 2, .f0F = 0, .x = 1, .y = 2, .z = 3, .w = 12}, .s = S0, .hid = 0},
    {.name = "kind -1 (0xFF): only the handler", .rec = 0x00120C00, .f = {.f01 = 1, .f03 = 5, .f09 = 0, .f0D = 1, .f0E = 0xFF, .f0F = 0, .x = 1, .y = 2, .z = 3, .w = 12}, .s = S0, .hid = 0},
    {.name = "kind 0x80 (-128): only the handler", .rec = 0x00120D00, .f = {.f01 = 1, .f03 = 5, .f09 = 0, .f0D = 1, .f0E = 0x80, .f0F = 0, .x = 1, .y = 2, .z = 3, .w = 12}, .s = S0, .hid = 0},
    {.name = "kind 0x81: only the handler", .rec = 0x00120E00, .f = {.f01 = 1, .f03 = 5, .f09 = 0, .f0D = 1, .f0E = 0x81, .f0F = 0, .x = 1, .y = 2, .z = 3, .w = 12}, .s = S0, .hid = 0},
    /* the proximity branch: flags 6, f0F != 0: lim = w / 2, the squared distance in 32 bits, unsigned compare */
    {.name = "distance 5 = lim 5 (dx 3, dy 4): taken, f0F 1: w = 0x20", .rec = 0x00121000, .f = {.f01 = 1, .f03 = 6, .f09 = 0, .f0D = 1, .f0E = 0, .f0F = 1, .x = 3, .y = 4, .z = 0, .w = 10},
     .s = S_P(0, 0, 0), .hid = 0, .new_fw = 1, .nfw = 0x11ABCE0F},
    {.name = "distance squared 26 > lim squared 25: not taken", .rec = 0x00121100, .f = {.f01 = 1, .f03 = 6, .f09 = 0, .f0D = 1, .f0E = 0, .f0F = 1, .x = 1, .y = 5, .z = 0, .w = 10},
     .s = S_P(0, 0, 0), .hid = 0},
    {.name = "the player at (-3, -4, 0): dx 3 dy 4 taken", .rec = 0x00121200, .f = {.f01 = 1, .f03 = 6, .f09 = 0, .f0D = 1, .f0E = 0, .f0F = 1, .x = 0, .y = 0, .z = 0, .w = 10},
     .s = S_P(-3, -4, 0), .hid = 0, .new_fw = 1, .nfw = 0x11ABCE0F},
    {.name = "dz counts: (0, 0, 5) vs z 0, lim 5: taken; z distance 6: not", .rec = 0x00121300, .f = {.f01 = 1, .f03 = 6, .f09 = 0, .f0D = 1, .f0E = 0, .f0F = 1, .x = 0, .y = 0, .z = 0, .w = 10},
     .s = S_P(0, 0, 5), .hid = 0, .new_fw = 1, .nfw = 0x11ABCE0F},
    {.name = "dz = 6, lim 5: not taken", .rec = 0x00121400, .f = {.f01 = 1, .f03 = 6, .f09 = 0, .f0D = 1, .f0E = 0, .f0F = 1, .x = 0, .y = 0, .z = 0, .w = 10},
     .s = S_P(0, 0, 6), .hid = 0},
    {.name = "dy counts: (0, 6, 0): not taken", .rec = 0x00121500, .f = {.f01 = 1, .f03 = 6, .f09 = 0, .f0D = 1, .f0E = 0, .f0F = 1, .x = 0, .y = 0, .z = 0, .w = 10},
     .s = S_P(0, 6, 0), .hid = 0},
    {.name = "w = -11, lim = -5 (25): distance squared 30: not taken (an arithmetic shift would make 36 and take it)", .rec = 0x00121600,
     .f = {.f01 = 1, .f03 = 6, .f09 = 0, .f0D = 1, .f0E = 0, .f0F = 1, .x = 5, .y = 2, .z = 1, .w = -11}, .s = S_P(0, 0, 0), .hid = 0},
    {.name = "w = -11, distance squared 25: taken", .rec = 0x00121700, .f = {.f01 = 1, .f03 = 6, .f09 = 0, .f0D = 1, .f0E = 0, .f0F = 1, .x = 5, .y = 0, .z = 0, .w = -11},
     .s = S_P(0, 0, 0), .hid = 0, .new_fw = 1, .nfw = 0x11ABCE0F},
    {.name = "w = 1: lim 0: only distance 0 is taken (player at the position)", .rec = 0x00121800, .f = {.f01 = 1, .f03 = 6, .f09 = 0, .f0D = 1, .f0E = 0, .f0F = 1, .x = 7, .y = -8, .z = 9, .w = 1},
     .s = S_P(7, -8, 9), .hid = 0, .new_fw = 1, .nfw = 0x11ABCE0F},
    {.name = "w = 1, player one unit away: not taken", .rec = 0x00121900, .f = {.f01 = 1, .f03 = 6, .f09 = 0, .f0D = 1, .f0E = 0, .f0F = 1, .x = 7, .y = -8, .z = 9, .w = 1},
     .s = S_P(8, -8, 9), .hid = 0},
    {.name = "dx = 65535 squared wraps in 32 bits (0xFFFE0001): not taken against lim 0", .rec = 0x00121A00,
     .f = {.f01 = 1, .f03 = 6, .f09 = 0, .f0D = 1, .f0E = 0, .f0F = 1, .x = -32768, .y = 0, .z = 0, .w = 0}, .s = S_P(32767, 0, 0), .hid = 0},
    {.name = "lim 16383 squared 0x0FFF8001 against a distance squared 0x0FFF8002: not taken (the sum of three 32-bit squares)", .rec = 0x00121B00,
     .f = {.f01 = 1, .f03 = 6, .f09 = 0, .f0D = 1, .f0E = 0, .f0F = 1, .x = 0, .y = 0, .z = 0, .w = 32767}, .s = S_P(16383, 1, 1), .hid = 0},
    {.name = "D_800B5224 nonzero blocks it", .rec = 0x00121C00, .f = {.f01 = 1, .f03 = 6, .f09 = 0, .f0D = 1, .f0E = 0, .f0F = 1, .x = 3, .y = 4, .z = 0, .w = 10},
     .s = {.px = 0, .py = 0, .pz = 0, .f5224 = 1, .fw = 0x00ABCDEF, .tab_byte = {0x5A, 1, 7, 0x80, 0x33}}, .hid = 0},
    {.name = "D_800B5224 = 0x80 (negative byte) blocks it too", .rec = 0x00121D00, .f = {.f01 = 1, .f03 = 6, .f09 = 0, .f0D = 1, .f0E = 0, .f0F = 1, .x = 3, .y = 4, .z = 0, .w = 10},
     .s = {.px = 0, .py = 0, .pz = 0, .f5224 = 0x80, .fw = 0x00ABCDEF, .tab_byte = {0x5A, 1, 7, 0x80, 0x33}}, .hid = 0},
    /* the amount by f0F */
    {.name = "f0F 2: + 0x30", .rec = 0x00121E00, .f = {.f01 = 1, .f03 = 6, .f09 = 0, .f0D = 1, .f0E = 0, .f0F = 2, .x = 0, .y = 0, .z = 0, .w = 10}, .s = S_P(0, 0, 0), .hid = 0,
     .new_fw = 1, .nfw = 0x11ABCE1F},
    {.name = "f0F 3: + 0x40", .rec = 0x00121F00, .f = {.f01 = 1, .f03 = 6, .f09 = 0, .f0D = 1, .f0E = 0, .f0F = 3, .x = 0, .y = 0, .z = 0, .w = 10}, .s = S_P(0, 0, 0), .hid = 0,
     .new_fw = 1, .nfw = 0x11ABCE2F},
    {.name = "f0F 4: + 0x20", .rec = 0x00122000, .f = {.f01 = 1, .f03 = 6, .f09 = 0, .f0D = 1, .f0E = 0, .f0F = 4, .x = 0, .y = 0, .z = 0, .w = 10}, .s = S_P(0, 0, 0), .hid = 0,
     .new_fw = 1, .nfw = 0x11ABCE0F},
    {.name = "f0F -1: + 0x20 (a signed byte, below 3)", .rec = 0x00122100, .f = {.f01 = 1, .f03 = 6, .f09 = 0, .f0D = 1, .f0E = 0, .f0F = 0xFF, .x = 0, .y = 0, .z = 0, .w = 10},
     .s = S_P(0, 0, 0), .hid = 0, .new_fw = 1, .nfw = 0x11ABCE0F},
    {.name = "f0F 0x7F: + 0x20", .rec = 0x00122200, .f = {.f01 = 1, .f03 = 6, .f09 = 0, .f0D = 1, .f0E = 0, .f0F = 0x7F, .x = 0, .y = 0, .z = 0, .w = 10}, .s = S_P(0, 0, 0), .hid = 0,
     .new_fw = 1, .nfw = 0x11ABCE0F},
    {.name = "f0F 1: + 0x20", .rec = 0x00122300, .f = {.f01 = 1, .f03 = 6, .f09 = 0, .f0D = 1, .f0E = 0, .f0F = 1, .x = 0, .y = 0, .z = 0, .w = 10}, .s = S_P(0, 0, 0), .hid = 0,
     .new_fw = 1, .nfw = 0x11ABCE0F},
    {.name = "the top byte of F: 0x07 stays (0x07 | 0x10 | 0x01 = 0x17)", .rec = 0x00122400,
     .f = {.f01 = 1, .f03 = 6, .f09 = 0, .f0D = 1, .f0E = 0, .f0F = 1, .x = 0, .y = 0, .z = 0, .w = 10},
     .s = {.px = 0, .py = 0, .pz = 0, .f5224 = 0, .fw = 0x07000010, .tab_byte = {0x5A, 1, 7, 0x80, 0x33}}, .hid = 0, .new_fw = 1, .nfw = 0x17000030},
    {.name = "the low sum carries into the top byte: 0x00FFFFF0 + 0x30 = 0x01000020, ORed: 0x11000020", .rec = 0x00122500,
     .f = {.f01 = 1, .f03 = 6, .f09 = 0, .f0D = 1, .f0E = 0, .f0F = 2, .x = 0, .y = 0, .z = 0, .w = 10},
     .s = {.px = 0, .py = 0, .pz = 0, .f5224 = 0, .fw = 0x00FFFFF0, .tab_byte = {0x5A, 1, 7, 0x80, 0x33}}, .hid = 0, .new_fw = 1, .nfw = 0x11000020},
    /* the handler runs first and may change the record */
    {.name = "the handler sets the kind to 1 (record starts as kind 0 flags 5): d 0x4000", .rec = 0x00122600,
     .f = {.f01 = 0x31, .f03 = 5, .f09 = 0, .f0D = 1, .f0E = 0, .f0F = 0, .x = 1, .y = 2, .z = 3, .w = 20}, .s = S0, .hs = {0xE, 1}, .hid = 0, .fx = 1, .b = 10, .d = 0x4000,
     .g = 0x10000007},
    {.name = "the handler sets the kind to 2: no effect (record starts as kind 1)", .rec = 0x00122700,
     .f = {.f01 = 0x31, .f03 = 5, .f09 = 0, .f0D = 1, .f0E = 1, .f0F = 0, .x = 1, .y = 2, .z = 3, .w = 20}, .s = S0, .hs = {0xE, 2}, .hid = 0},
    {.name = "the handler sets the flags to 0x40: d 0xA000", .rec = 0x00122800,
     .f = {.f01 = 0x31, .f03 = 5, .f09 = 1, .f0D = 1, .f0E = 0, .f0F = 0, .x = 1, .y = 2, .z = 3, .w = 20}, .s = S0, .hs = {3, 0x40}, .hid = 1, .fx = 1, .b = 10, .d = 0xA000,
     .g = 0x10000007},
    {.name = "the handler changes the colour index f0D to 2: g = 0x10000080", .rec = 0x00122900,
     .f = {.f01 = 0x31, .f03 = 5, .f09 = 2, .f0D = 1, .f0E = 1, .f0F = 0, .x = 1, .y = 2, .z = 3, .w = 20}, .s = S0, .hs = {0xD, 2}, .hid = 2, .fx = 1, .b = 10, .d = 0x4000,
     .g = 0x10000080},
    {.name = "the handler sets f0F to 0 (record starts at 1): the fixed word 0x31000000", .rec = 0x00122A00,
     .f = {.f01 = 0x31, .f03 = 6, .f09 = 0, .f0D = 1, .f0E = 0, .f0F = 1, .x = 1, .y = 2, .z = 3, .w = 20}, .s = S0, .hs = {0xF, 0}, .hid = 0, .fx = 1, .b = 10, .d = 0xC000,
     .g = 0x31000000},
    {.name = "the handler moves the position (x = 3 y = 4 -> inside): taken", .rec = 0x00122B00,
     .f = {.f01 = 1, .f03 = 6, .f09 = 0, .f0D = 1, .f0E = 0, .f0F = 1, .x = 100, .y = 4, .z = 0, .w = 10}, .s = S_P(0, 0, 0), .hs = {0x38, 3}, .hid = 0, .new_fw = 1, .nfw = 0x11ABCE0F},
};

static void check_row(const Row *w) {
    u32 rec = w->rec;
    u32 k;
    int ok;

    hset = w->hs;
    set_start(rec, &w->f, &w->s);
    run_both(rec);
    /* the literal expectation: the call list ... */
    {
        Log want;
        long long fx[9];

        memset(&want, 0, sizeof(want));
        want.n = 0;
        want.c[want.n].kind = K_H0 + w->hid;
        want.c[want.n].v[0] = rec;
        want.n++;
        if (w->fx) {
            fx[0] = rec + 0x38;
            fx[1] = w->b;
            fx[2] = 0;
            fx[3] = w->d;
            fx[4] = w->f.f01;
            fx[5] = AREA;
            fx[6] = (s32)w->g;
            fx[7] = 0;
            fx[8] = 0x80;
            want.c[want.n].kind = K_FX;
            for (k = 0; k < 9; k++)
                want.c[want.n].v[k] = fx[k];
            want.n++;
        }
        ok = same_log(&want, &log_c) && same_log(&want, &log_m);
        if (!ok) {
            fprintf(stderr, "func_800441CC row \"%s\": call list differs from the literal one (C %u calls, model %u, want %u)\n", w->name, log_c.n, log_m.n, want.n);
            fail_rows++;
        }
        FT_CHECK(ok);
    }
    /* ... and the literal image: the start image plus the handler's byte and the new word F */
    memcpy(img_want, img_start, PS1_RAM_SIZE);
    if (w->hs.off != 0)
        img_want[rec + w->hs.off] = w->hs.val;
    if (w->new_fw)
        memcpy(img_want + F5338, &w->nfw, 4);
    ok = !fi_cmp(w->name, "the C", img_want, img_c, 0, PS1_RAM_SIZE) && !fi_cmp(w->name, "the model", img_want, img_m, 0, PS1_RAM_SIZE);
    if (!ok)
        fail_rows++;
    FT_CHECK(ok);
    /* the collateral-store control on the record's window (the same stray store in both results is rejected by the literal comparison) */
    FT_CHECK(fi_control(img_want + rec, img_c + rec, img_m + rec, 0x48));
}

static s32 rnd_s16_edge(void) {
    static const s16 e[] = {0, 1, -1, 2, -2, 5, -5, 10, -11, 100, 32767, -32768, 32766, -32767, 16383, -16384, 181, -181};
    u32 r = rng() % 5;

    if (r < 2)
        return (s32)(rng() % 41) - 20;
    if (r == 2)
        return e[rng() % (sizeof(e) / sizeof(e[0]))];
    return (s16)(rng() & 0xFFFF);
}

static void run_case(void) {
    Rf f;
    Start s;
    u32 rec, i;
    int ov = (int)(rng() % 12);

    f.f01 = (u8)rng();
    f.f09 = (u8)(rng() % 3);
    f.f0D = (u8)(rng() % 3 == 0 ? 0xFF : rng() % 5);
    f.f0E = (u8)(rng() % 2 ? rng() % 2 : rng() % 4 == 0 ? 0xFF : rng());
    {
        u32 r = rng() % 6;

        f.f03 = (u8)(r < 3 ? 6 : r == 3 ? (rng() | 0x40) : r == 4 ? rng() : (rng() % 8));
    }
    f.f0F = (u8)(rng() % 4 == 0 ? 0 : rng() % 6 == 0 ? 0xFF : rng() % 5);
    f.x = (s16)rnd_s16_edge();
    f.y = (s16)rnd_s16_edge();
    f.z = (s16)rnd_s16_edge();
    f.w = (s16)(rng() % 3 == 0 ? rnd_s16_edge() : (s32)(rng() % 60) - 8);
    s.px = (s16)(rng() % 3 == 0 ? f.x + (s32)(rng() % 9) - 4 : rnd_s16_edge());
    s.py = (s16)(rng() % 3 == 0 ? f.y + (s32)(rng() % 9) - 4 : rnd_s16_edge());
    s.pz = (s16)(rng() % 3 == 0 ? f.z + (s32)(rng() % 9) - 4 : rnd_s16_edge());
    s.f5224 = (u8)(rng() % 4 == 0 ? rng() : 0);
    s.fw = (u32)rng();
    for (i = 0; i < 5; i++)
        s.tab_byte[i] = (u8)rng();
    s.handler = 0;
    if (rng() % 3 == 0) { /* the proximity branch: kind 0, flags 6, f0F != 0, D_800B5224 zero */
        f.f0E = 0;
        f.f03 = 6;
        f.f0F = (u8)(1 + rng() % 4);
        if (f.f0F == 4)
            f.f0F = 0xFF;
        s.f5224 = (u8)(rng() % 5 == 0 ? rng() : 0);
    }
    /* near-boundary distances half of the time: put the player at the lim distance along one axis */
    if (rng() % 2 == 0) {
        s32 lim = f.w / 2;
        s32 ax = (s32)(rng() % 3);
        s32 d = lim + (s32)(rng() % 5) - 2;

        if (d < -32768)
            d = -32768;
        if (d > 32767)
            d = 32767;
        if (lim < 0)
            d = -d;
        if (rng() % 4 != 0) {
            s.px = f.x;
            s.py = f.y;
            s.pz = f.z;
        }
        if (ax == 0)
            s.px = (s16)(f.x + (s16)d);
        else if (ax == 1)
            s.py = (s16)(f.y + (s16)d);
        else
            s.pz = (s16)(f.z + (s16)d);
    }
    rec = 0x00100000u + (rng() % 0xB0000u) * 4u / 4u;
    rec &= ~3u;
    /* the overlapping placements: the record's bytes over the player position, F or D_800B5224 */
    if (ov == 0)
        rec = PX - 0x38 + (rng() % 6) * 4;
    else if (ov == 1)
        rec = F5338 - 0x38 - (rng() % 4) * 4;
    else if (ov == 2)
        rec = F5224 - 0x3C + (rng() % 4) * 4;
    else if (ov == 3)
        rec = BYT - 0x30;
    if (ov <= 3)
        ct.n_overlap++;
    hset.off = 0;
    hset.val = 0;
    if (rng() % 3 == 0) {
        static const u8 offs[] = {0x01, 0x03, 0x0D, 0x0E, 0x0F, 0x38, 0x3A, 0x3C, 0x3E, 0x3F};
        hset.off = offs[rng() % sizeof(offs)];
        hset.val = (u8)(rng() % 4 == 0 ? rng() : rng() % 8);
        ct.n_hset++;
    }
    set_start(rec, &f, &s);
    {
        char what[40];
        int ok;
        const char *d;
        s8 k;

        run_both(rec);
        d = NULL;
        ok = same_log(&log_c, &log_m);
        if (!ok) {
            fprintf(stderr, "func_800441CC random case %u: call list differs (C %u calls, model %u)\n", ct.n_cases, log_c.n, log_m.n);
        }
        FT_CHECK(ok);
        ok = memcmp(img_c, img_m, PS1_RAM_SIZE) == 0;
        if (!ok) {
            snprintf(what, sizeof(what), "random case %u", ct.n_cases);
            d = what;
            (void)fi_cmp(d, "the C", img_m, img_c, 0, PS1_RAM_SIZE);
        }
        FT_CHECK(ok);
        (void)k;
    }
    ct.n_cases++;
    {
        /* the model's own path, as the call list and the word F say it */
        u32 recv = rec;
        s8 kind = (s8)ps1ram[recv + 0xE];
        (void)kind;
    }
    /* counters from the start image's record (read back from img_start) */
    {
        const u8 *r = img_start + rec;
        s8 kind;
        u8 fl;

        /* the handler may change the fields before they are read: count by the model's call list instead */
        (void)r;
        (void)kind;
        (void)fl;
        ct.n_k0 += log_m.n >= 1 && log_m.n == 2 && log_m.c[1].v[3] != 0x4000;
        ct.n_k1 += log_m.n == 2 && log_m.c[1].v[3] == 0x4000;
        ct.n_flag40 += log_m.n == 2 && log_m.c[1].v[3] == 0xA000;
        ct.n_plain += log_m.n == 2 && log_m.c[1].v[3] == 0xC000 && log_m.c[1].v[6] != 0x31000000;
        ct.n_f0 += log_m.n == 2 && log_m.c[1].v[6] == 0x31000000;
        ct.n_other += log_m.n == 1 && memcmp(img_m + F5338, img_start + F5338, 4) == 0;
        ct.n_taken += log_m.n == 1 && memcmp(img_m + F5338, img_start + F5338, 4) != 0;
        ct.n_wneg += (s16)(img_start[rec + 0x3E] | (img_start[rec + 0x3F] << 8)) < 0;
    }
}

void functest_func_800441CC(void) {
    static u8 saved[PS1_RAM_SIZE];
    u32 i;

    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    install();
    for (i = 0; i < sizeof(rows) / sizeof(rows[0]); i++)
        check_row(&rows[i]);
    FT_CHECK(fail_rows == 0);
    memcpy(ps1ram, saved, PS1_RAM_SIZE);
    for (i = 0; i < 6000; i++) {
        run_case();
        memcpy(ps1ram, saved, PS1_RAM_SIZE);
    }
    FT_CHECK(ct.n_k1 > 300 && ct.n_flag40 > 100 && ct.n_plain > 200 && ct.n_f0 > 100);
    FT_CHECK(ct.n_taken > 150 && ct.n_other > 2000 && ct.n_wneg > 1000 && ct.n_hset > 1500 && ct.n_overlap > 1000);
    uninstall();
    memcpy(ps1ram, saved, PS1_RAM_SIZE);
}
