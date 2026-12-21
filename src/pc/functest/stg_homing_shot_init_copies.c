/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of symbols, record offsets and synthetic values. */
/* Equivalence test of the FUNCTIONAL / FAKEMATCH copies of `Stg_homing_shot_init` in st10, st17 and st19 (src/ovl/st10/walker_and_shots.c,
 * src/ovl/st17/point_actors_shots.c, src/ovl/st19/proximity_actor_shots.c; C symbols <unit>__Stg_homing_shot_init; m7-demfunc1). Their asm is the same (tools/families.py)
 * apart from the descriptor rows (B: 0x2C bytes per f03, st10 D_80114748, st17 St17_homing_shot_kinds, st19 St19_homing_shot_kinds) and the handler table (B + 0x134). The
 * expectation comes from st10's asm (Stg_homing_shot_init.s of the matching build's split, 0x3A8 bytes), read instruction by instruction; row = B + f03 * 0x2C:
 *
 *   words +0xBC/+0xC0/+0xC4/+0xC8 = 0; byte +0 |= 6; word +0x78 = &row[0x10]; ApplyMatrix(rec + 0x8C, {0, 0, -0x1000}, out); VectorNormal(out, dir);
 *   sv = (dir.vx, dir.vy, dir.vz) as halfwords; the 8 bytes of sv to +0xCC (the fourth halfword is stack residue on the PS1; the PC build writes 0 there,
 *   PS1_RESIDUE, include/ps1ptr.h: the test checks that); halfword +0x6E = row[2] (lhu); m = (s16) row[2]: +0x44/+0x46/+0x48 = (sv.x/y/z * m) >> 4; m = (s16)
 *   row[4]: +0x4C/+0x4E/+0x50 likewise; byte +2 = row[0], then Table_lookup_entry_stage(rec, &row[1]); after it, from the halfwords of pos (+0x14/+0x16/+0x18): +0xAC/
 *   +0xAE/+0xB0 = them, +0x1C/+0x20/+0x24 = (s16) each << 16, byte +2 = 0; then the 16 bytes +0x1C.. to +0x34, the 8 bytes of pos to +0x2C, to +0xD4, +0xD4 to
 *   +0xDC, +0xDC to +0xE4, +0xE4 to +0xEC; word +0xB4 = 0x808080; byte +8 += 1; byte +0xB = row[0x20]; Stg_homing_shot_add_near_entry(rec) (its own C, run
 *   for real: Nearobj_append_single(rec + 0x14, row[0x1F], 0, 0x8000, byte +1, rec + 0xC4, row[0x21] | 0x040A0000, 0, 0x80), then word +0xC4 = 0); last the handler
 *   (B + 0x134)[row[0x1C]] with the record (row and f03 read again after each call).
 *
 * The callees are recording doubles: ApplyMatrix and VectorNormal (wraps.h hooks: scripted results), Table_lookup_entry_stage (the generic hook, FTG_F9C4), Nearobj_append_single
 * (its own hook) and the handler (four stand-ins through a private R4 table, by the low two bits of the index, each logging the record's PS1
 * address it is given and snapshotting through it). Every call is logged with its arguments and a
 * snapshot of the record's first 0x100 bytes; the Nearobj_append_single double stores a word through its sixth argument as the real one does (so +0xC4 = 0 must
 * come after it); the Table_lookup_entry_stage and Nearobj_append_single doubles may rewrite pos and f03 (so both must be read again after them). Two
 * independent expectations: literal rows (by hand) and `model()`, the asm in its order over an image of ps1ram, for a seeded sweep; model-only controls
 * (`g_wrong` 1..18; 18 hands the handler the next record) must each be rejected. ps1ram and the scratchpad are restored at the end and checked
 * byte for byte. */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "r4.h"
#include "runtime.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

void st10__Stg_homing_shot_init(StgRec *obj);
void st17__Stg_homing_shot_init(StgRec *obj);
void st19__Stg_homing_shot_init(StgRec *obj);

#define REC_A 0x001C0000u /* the records */
#define SNAP 0x100u
#define KSEG0(off) (PS1_KSEG0_BASE + (off))
#define HADDR(k) (PS1_KSEG0_BASE + 0x11000u + 0x40u * (k)) /* the stand-ins' PS1 addresses in the private R4 table */

enum { K_APPLY = 1, K_NORMAL, K_F9C4, K_41BC, K_H0 }; /* K_H0 + 0..3: the stand-ins */

typedef void InitFn(StgRec *obj);

static u8 base[PS1_RAM_SIZE], expect[PS1_RAM_SIZE], saved[PS1_RAM_SIZE];
static u8 sbase[PS1_SCRATCH_SIZE], ssaved[PS1_SCRATCH_SIZE];
static unsigned g_wrong;
static u32 g_rows; /* the copy's descriptor rows */

typedef struct {
    int kind;
    long long a[9];
    u8 snap[SNAP];
} Call;
typedef struct {
    int n;
    Call e[6];
} Log;
static Log clog, mlog;
static Log *cur_log;
static u8 *cur_img;
static u32 cur_rec;

/* the doubles' script */
static s32 s_out[3], s_dir[3];
static int f_poke, n_poke; /* Table_lookup_entry_stage / Nearobj_append_single rewrite pos and f03 */
static u32 f_pos[2], n_pos[2];
static u8 f_f03, n_f03;

static u32 rd32(const u8 *p) {
    u32 v;
    memcpy(&v, p, 4);
    return v;
}
static void wr32(u8 *p, u32 v) {
    memcpy(p, &v, 4);
}
static u16 rd16(const u8 *p) {
    u16 v;
    memcpy(&v, p, 2);
    return v;
}
static void wr16(u8 *p, u16 v) {
    memcpy(p, &v, 2);
}

/* a call snapshots the record at `r` (NULL: no record, the snapshot stays zero) */
static Call *log_call_at(int kind, const u8 *r) {
    Log *l = cur_log;
    Call *c = l->n < 6 ? &l->e[l->n] : NULL;

    if (c != NULL) {
        memset(c, 0, sizeof(*c));
        c->kind = kind;
        if (r != NULL)
            memcpy(c->snap, r, SNAP);
    }
    l->n++;
    return c;
}
static Call *log_call(int kind) {
    return log_call_at(kind, cur_img + cur_rec);
}
static void set_args(Call *c, int n, const long long *v) {
    int k;

    if (c != NULL)
        for (k = 0; k < n; k++)
            c->a[k] = v[k];
}

/* the doubles' effects, shared by the hooks (on ps1ram) and the model (on its image) */
static void apply_effect(u32 m, s32 vx, s32 vy, s32 vz, s32 *out) {
    long long v[4] = {m, vx, vy, vz};

    set_args(log_call(K_APPLY), 4, v);
    out[0] = s_out[0];
    out[1] = s_out[1];
    out[2] = s_out[2];
}
static void normal_effect(const s32 *in, s32 *out) {
    long long v[3] = {in[0], in[1], in[2]};

    set_args(log_call(K_NORMAL), 3, v);
    out[0] = s_dir[0];
    out[1] = s_dir[1];
    out[2] = s_dir[2];
}
static void poke(u8 *img, int on, const u32 *pos, u8 f03) {
    if (on) {
        wr32(img + cur_rec + 0x14, pos[0]);
        wr32(img + cur_rec + 0x18, pos[1]);
        img[cur_rec + 3] = f03;
    }
}
static void f9c4_effect(u8 *img, u32 a, u32 b) {
    long long v[2] = {a, b};

    set_args(log_call(K_F9C4), 2, v);
    poke(img, f_poke, f_pos, f_f03);
}
static void e41bc_effect(u8 *img, const long long *v) {
    set_args(log_call(K_41BC), 9, v);
    wr32(img + (u32)v[5], 0x5EED0000u | (u32)v[1]); /* the real one stores through its sixth argument (rec + 0xC4) */
    poke(img, n_poke, n_pos, n_f03);
}

static VECTOR *h_apply(MATRIX *m, SVECTOR *v, VECTOR *out) {
    s32 o[3];

    apply_effect((u32)((u8 *)m - ps1ram), v->vx, v->vy, v->vz, o);
    out->vx = o[0];
    out->vy = o[1];
    out->vz = o[2];
    return out;
}
static s32 h_normal(VECTOR *in, VECTOR *out) {
    s32 i[3] = {in->vx, in->vy, in->vz}, o[3];

    normal_effect(i, o);
    out->vx = o[0];
    out->vy = o[1];
    out->vz = o[2];
    return 0x1000;
}
static long long h_gen(int kind, long long a, long long b, long long c) {
    (void)c;
    if (kind == FTG_F9C4)
        f9c4_effect(ps1ram, (u32)((u8 *)(intptr_t)a - ps1ram), (u32)((u8 *)(intptr_t)b - ps1ram));
    else
        set_args(log_call(-kind), 0, NULL); /* any other call is logged as an unexpected one */
    return 0;
}
static s32 h_41bc(u8 *a, s32 b, s32 c, s32 d, s32 e, u8 *f, s32 g, s32 h, s32 i) {
    long long v[9] = {a - ps1ram, b, c, d, e, f - ps1ram, g, h, i};

    e41bc_effect(ps1ram, v);
    return 0;
}
/* the handler stand-in k, given the record at the PS1 address `addr` (rule C1; 0 for NULL): it logs that address and snapshots the record through it, so
 * a call with NULL or another record differs from the expectation */
static void stand_in(u8 *img, u32 addr, int k) {
    u32 off = addr - PS1_KSEG0_BASE;
    Call *c = log_call_at(K_H0 + k, addr >= PS1_KSEG0_BASE && off <= PS1_RAM_SIZE - SNAP ? img + off : NULL);

    if (c != NULL)
        c->a[0] = addr;
}
static void h0(void *r) {
    stand_in(ps1ram, PS1_A(r), 0);
}
static void h1(void *r) {
    stand_in(ps1ram, PS1_A(r), 1);
}
static void h2(void *r) {
    stand_in(ps1ram, PS1_A(r), 2);
}
static void h3(void *r) {
    stand_in(ps1ram, PS1_A(r), 3);
}
static const Ps1FnEntry r4_e[] = {{HADDR(0), (void (*)(void))h0}, {HADDR(1), (void (*)(void))h1}, {HADDR(2), (void (*)(void))h2}, {HADDR(3), (void (*)(void))h3}};
static const char *const r4_n[] = {"h0", "h1", "h2", "h3"};
static const Ps1FnTable r4_t = {r4_e, r4_n, 4, NULL, 0};

static void copy8(u8 *r, u32 dst, u32 src) {
    u8 t[8];

    memcpy(t, r + src, 8);
    memcpy(r + dst, t, 8);
}

/* the asm over `img` for the record at `rec` */
static void model(u8 *img, u32 rec) {
    u8 *r = img + rec, *row;
    s32 out[3], dir[3];
    s16 sv[3];
    s32 m;
    int k;

    cur_img = img;
    cur_rec = rec;
    cur_log = &mlog;
    row = img + g_rows + r[3] * 0x2C;
    wr32(r + 0xBC, 0);
    wr32(r + 0xC0, 0);
    wr32(r + 0xC4, 0);
    wr32(r + 0xC8, 0);
    r[0] |= g_wrong == 1 ? 2 : 6;
    wr32(r + 0x78, KSEG0(g_rows + r[3] * 0x2C + (g_wrong == 2 ? 0 : 0x10)));
    apply_effect(rec + 0x8C, 0, 0, g_wrong == 3 ? 0x1000 : -0x1000, out);
    normal_effect(out, dir);
    for (k = 0; k < 3; k++)
        sv[k] = (s16)dir[k];
    for (k = 0; k < 3; k++)
        wr16(r + 0xCC + 2 * k, (u16)sv[k]);
    wr16(r + 0xD2, 0); /* the PC's PS1_RESIDUE */
    wr16(r + 0x6E, rd16(row + (g_wrong == 4 ? 4 : 2)));
    m = g_wrong == 5 ? (s32)rd16(row + 2) : (s32)(s16)rd16(row + 2);
    for (k = 0; k < 3; k++)
        wr16(r + 0x44 + 2 * k, (u16)((sv[k] * m) >> (g_wrong == 6 ? 3 : 4)));
    m = (s16)rd16(row + (g_wrong == 7 ? 2 : 4));
    for (k = 0; k < 3; k++)
        wr16(r + 0x4C + 2 * k, (u16)((sv[k] * m) >> 4));
    if (g_wrong != 8)
        r[2] = row[0];
    f9c4_effect(img, rec, g_rows + r[3] * 0x2C + (g_wrong == 9 ? 0 : 1));
    if (g_wrong == 8)
        r[2] = row[0];
    {
        u16 x = rd16(r + 0x14), y = rd16(r + 0x16), z = rd16(r + 0x18);

        wr16(r + 0xAC, x);
        wr16(r + 0xAE, y);
        wr16(r + 0xB0, z);
        wr32(r + 0x1C, (u32)(s32)(s16)(g_wrong == 10 ? y : x) << 16);
        wr32(r + 0x20, (u32)(s32)(s16)y << 16);
        wr32(r + 0x24, (u32)(s32)(s16)z << 16);
        if (g_wrong != 11)
            r[2] = 0;
    }
    {
        u8 t[16];

        memcpy(t, r + 0x1C, 16);
        memcpy(r + 0x34, t, 16);
    }
    copy8(r, 0x2C, 0x14);
    copy8(r, 0xD4, 0x14);
    copy8(r, 0xDC, 0xD4);
    copy8(r, 0xE4, 0xDC);
    copy8(r, 0xEC, 0xE4);
    wr32(r + 0xB4, g_wrong == 12 ? 0x808081 : 0x808080);
    if (g_wrong != 13)
        r[8] = (u8)(r[8] + 1);
    row = img + g_rows + r[3] * 0x2C;
    r[0xB] = row[g_wrong == 14 ? 0x1F : 0x20];
    {
        long long v[9] = {rec + 0x14, row[0x1F], 0, 0x8000, r[1], rec + 0xC4, (long long)(s32)(row[0x21] | 0x040A0000), 0, 0x80};

        e41bc_effect(img, v);
        if (g_wrong != 15)
            wr32(r + 0xC4, 0);
    }
    row = img + g_rows + (g_wrong == 16 ? r[3] ^ 1 : r[3]) * 0x2C;
    {
        u32 fn = rd32(img + g_rows + 0x134 + 4 * row[g_wrong == 17 ? 0x1D : 0x1C]);

        for (k = 0; k < 4; k++)
            if (fn == HADDR(k))
                stand_in(img, KSEG0(g_wrong == 18 ? rec + 0x100 : rec), k);
    }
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
    for (k = 0; k < 256; k++)
        wr32(base + g_rows + 0x134 + 4 * k, HADDR(k & 3));
}

static void run_c(InitFn *fn, u32 rec) {
    memcpy(ps1ram, base, PS1_RAM_SIZE);
    memcpy(g_scratch, sbase, PS1_SCRATCH_SIZE);
    clog.n = 0;
    cur_log = &clog;
    cur_img = ps1ram;
    cur_rec = rec;
    ft_hook_ApplyMatrix = h_apply;
    ft_hook_VectorNormal = h_normal;
    ft_gen_hook = h_gen;
    ft_hook_Nearobj_append_single = h_41bc;
    fn((StgRec *)(ps1ram + rec));
    ft_hook_ApplyMatrix = NULL;
    ft_hook_VectorNormal = NULL;
    ft_gen_hook = NULL;
    ft_hook_Nearobj_append_single = NULL;
}
static int same_log(void) {
    int k;

    if (clog.n != mlog.n)
        return 0;
    for (k = 0; k < clog.n && k < 6; k++)
        if (clog.e[k].kind != mlog.e[k].kind || memcmp(clog.e[k].a, mlog.e[k].a, sizeof(clog.e[k].a)) != 0 || memcmp(clog.e[k].snap, mlog.e[k].snap, SNAP) != 0)
            return 0;
    return 1;
}
static int run_case(InitFn *fn, u32 rec) {
    run_c(fn, rec);
    memcpy(expect, base, PS1_RAM_SIZE);
    mlog.n = 0;
    model(expect, rec);
    return memcmp(ps1ram, expect, PS1_RAM_SIZE) == 0 && memcmp(g_scratch, sbase, PS1_SCRATCH_SIZE) == 0 && same_log();
}
static void report(const char *unit, const char *what) {
    u32 k;

    if (!same_log()) {
        fprintf(stderr, "%s Stg_homing_shot_init(%s): the call logs differ (%d calls, the model %d)\n", unit, what, clog.n, mlog.n);
        for (k = 0; k < (u32)clog.n && k < (u32)mlog.n && k < 6; k++)
            if (clog.e[k].kind != mlog.e[k].kind || memcmp(clog.e[k].a, mlog.e[k].a, sizeof(clog.e[k].a)) != 0 || memcmp(clog.e[k].snap, mlog.e[k].snap, SNAP) != 0)
                fprintf(stderr, "  call %u: kind %d vs %d\n", k, clog.e[k].kind, mlog.e[k].kind);
    }
    for (k = 0; k < PS1_RAM_SIZE; k++)
        if (ps1ram[k] != expect[k]) {
            fprintf(stderr, "%s Stg_homing_shot_init(%s): RAM byte 0x%X: got 0x%02X want 0x%02X\n", unit, what, (unsigned)k, ps1ram[k], expect[k]);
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

/* one random case: the record and the doubles' script; returns the record offset */
static u32 gen_case(u32 k) {
    u32 x = rnd(), rec = REC_A + 4 * (x & 0x3FFF);
    int i;

    fill(100 + k);
    for (i = 0; i < 3; i++) {
        s_out[i] = (s32)rnd();
        s_dir[i] = (s32)rnd() >> (rnd() & 15);
    }
    x = rnd();
    f_poke = x & 1;
    n_poke = (x >> 1) & 1;
    f_pos[0] = rnd();
    f_pos[1] = rnd();
    n_pos[0] = rnd();
    n_pos[1] = rnd();
    f_f03 = (u8)(x >> 8);
    n_f03 = (u8)(x >> 16);
    return rec;
}

static void run_copy(const char *unit, u32 rows, InitFn *fn) {
    unsigned k, w, bad = 0;

    g_rows = rows;
    /* 1. a literal row: f03 = 2, row bytes by hand, dir (0x100, -0x200, 0x7FF), row[2] = 0xFFF0 (m = -16), row[4] = 0x0020 (m = 32), the doubles leave pos
     * and f03, the handler index row[0x1C] = 6 (stand-in 2) */
    {
        u32 rec = REC_A + 0x1000, ro = rows + 2 * 0x2C;
        u8 *e;
        int ok;

        /* PS1-layout: record bytes at the asm's offsets (+0x14, +0x16, +0x18, +0x1A, +0x28, +0x1C, +0x1F, +0x20, +0x21, +0xBC, +0xC0, +0xC4, ...) */
        fill(1);
        base[rec + 3] = 2;
        base[rec + 0] = 0x41;
        base[rec + 1] = 0x77;
        base[rec + 8] = 0x10;
        wr16(base + rec + 0x14, 0x9001);
        wr16(base + rec + 0x16, 0x0123);
        wr16(base + rec + 0x18, 0xFFFE);
        wr16(base + rec + 0x1A, 0x5555);
        wr32(base + rec + 0x28, 0xCAFEF00Du);
        base[ro + 0] = 0x99;
        wr16(base + ro + 2, 0xFFF0);
        wr16(base + ro + 4, 0x0020);
        base[ro + 0x1C] = 6;
        base[ro + 0x1F] = 0x3C;
        base[ro + 0x20] = 0x5A;
        base[ro + 0x21] = 0x81;
        s_out[0] = 11;
        s_out[1] = 22;
        s_out[2] = 33;
        s_dir[0] = 0x100;
        s_dir[1] = -0x200;
        s_dir[2] = 0x7FF;
        f_poke = n_poke = 0;
        run_c(fn, rec);
        memcpy(expect, base, PS1_RAM_SIZE);
        e = expect + rec;
        wr32(e + 0xBC, 0);
        wr32(e + 0xC0, 0);
        wr32(e + 0xC4, 0);
        wr32(e + 0xC8, 0);
        e[0] = 0x47;
        wr32(e + 0x78, KSEG0(ro + 0x10));
        wr16(e + 0xCC, 0x100);
        wr16(e + 0xCE, 0xFE00);
        wr16(e + 0xD0, 0x7FF);
        wr16(e + 0xD2, 0);
        wr16(e + 0x6E, 0xFFF0);
        wr16(e + 0x44, (u16)-0x100); /* 0x100 * -16 >> 4 */
        wr16(e + 0x46, 0x200);
        wr16(e + 0x48, (u16)-0x7FF);
        wr16(e + 0x4C, 0x200); /* 0x100 * 32 >> 4 */
        wr16(e + 0x4E, (u16)-0x400);
        wr16(e + 0x50, 0xFFE);
        e[2] = 0;
        wr16(e + 0xAC, 0x9001);
        wr16(e + 0xAE, 0x0123);
        wr16(e + 0xB0, 0xFFFE);
        wr32(e + 0x1C, 0x90010000u);
        wr32(e + 0x20, 0x01230000u);
        wr32(e + 0x24, 0xFFFE0000u);
        wr32(e + 0x34, 0x90010000u);
        wr32(e + 0x38, 0x01230000u);
        wr32(e + 0x3C, 0xFFFE0000u);
        wr32(e + 0x40, 0xCAFEF00Du);
        for (k = 0; k < 6; k++) {
            static const u32 at[6] = {0x2C, 0xD4, 0xDC, 0xE4, 0xEC, 0x14};

            wr32(e + at[k], 0x01239001u);
            wr32(e + at[k] + 4, 0x5555FFFEu);
        }
        /* PS1-layout: record bytes at the asm's offsets (+0xB4, +0xB, +0x8C, +0x14, +0xC4) */
        wr32(e + 0xB4, 0x808080);
        e[8] = 0x11;
        e[0xB] = 0x5A;
        ok = memcmp(ps1ram, expect, PS1_RAM_SIZE) == 0 && clog.n == 5 && clog.e[0].kind == K_APPLY && clog.e[0].a[0] == (long long)(rec + 0x8C) &&
             clog.e[0].a[1] == 0 && clog.e[0].a[2] == 0 && clog.e[0].a[3] == -0x1000 && clog.e[1].kind == K_NORMAL && clog.e[1].a[0] == 11 && clog.e[1].a[1] == 22 &&
             clog.e[1].a[2] == 33 && clog.e[2].kind == K_F9C4 && clog.e[2].a[0] == (long long)rec && clog.e[2].a[1] == (long long)(ro + 1) &&
             clog.e[2].snap[2] == 0x99 && clog.e[3].kind == K_41BC && clog.e[3].a[0] == (long long)(rec + 0x14) && clog.e[3].a[1] == 0x3C && clog.e[3].a[2] == 0 &&
             clog.e[3].a[3] == 0x8000 && clog.e[3].a[4] == 0x77 && clog.e[3].a[5] == (long long)(rec + 0xC4) && clog.e[3].a[6] == 0x040A0081 && clog.e[3].a[7] == 0 &&
             clog.e[3].a[8] == 0x80 && clog.e[4].kind == K_H0 + 2 &&
             clog.e[4].a[0] == (long long)KSEG0(rec);
        if (!ok)
            report(unit, "row");
        FT_CHECK(ok);
        FT_CHECK(run_case(fn, rec));
    }

    /* 2. the seeded sweep against the model */
    rng_state = 0x4748u;
    for (k = 0; k < 3000; k++) {
        u32 rec = gen_case(k);

        if (!run_case(fn, rec)) {
            report(unit, "sweep");
            bad++;
        }
    }
    FT_CHECK(bad == 0);

    /* 3. the model-only controls (the first 300 sweep cases) */
    for (w = 1; w <= 18; w++) {
        unsigned rejected = 0;

        rng_state = 0x4748u;
        for (k = 0; k < 300; k++) {
            u32 rec = gen_case(k);

            g_wrong = w;
            if (!run_case(fn, rec))
                rejected++;
            g_wrong = 0;
        }
        if (rejected == 0)
            fprintf(stderr, "%s Stg_homing_shot_init: the wrong model %u is not rejected\n", unit, w);
        FT_CHECK(rejected > 0);
    }
}

static void run_unit(const char *unit, u32 rows, InitFn *fn) {
    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    memcpy(ssaved, g_scratch, PS1_SCRATCH_SIZE);
    pc_r4_install(&r4_t);
    run_copy(unit, rows, fn);
    pc_r4_install(NULL);
    memcpy(ps1ram, saved, PS1_RAM_SIZE);
    memcpy(g_scratch, ssaved, PS1_SCRATCH_SIZE);
    FT_CHECK(memcmp(ps1ram, saved, PS1_RAM_SIZE) == 0 && memcmp(g_scratch, ssaved, PS1_SCRATCH_SIZE) == 0);
}

void functest_st10_Stg_homing_shot_init(void) {
    run_unit("st10", 0x114748u, st10__Stg_homing_shot_init);
}
void functest_st17_Stg_homing_shot_init(void) {
    run_unit("st17", 0x11BF8Cu, st17__Stg_homing_shot_init);
}
void functest_st19_Stg_homing_shot_init(void) {
    run_unit("st19", 0x117EF8u, st19__Stg_homing_shot_init);
}
