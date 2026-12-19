/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, flag masks and halfword values derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `StgFx_step_effect` (src/main/game_80043F34.c): the per-step handler of the stage effect record that StgFx_init_effect sets up (the
 * play path's stop after m7-userpath21). The asm is StgFx_step_effect.s of the matching build's split. With R the record (a0), P the player position Player_work_pos,
 * D_800B51C6, D_800B51C8 (halfwords), T the byte table D_80097DDC and F the word D_800B5338, the function
 *
 *   - calls the handler StgFx_state_handlers[R[9]] with R (a table of code addresses), then reads the rest of the record: v = T[(s8)R[0xD]] (a byte, zero-extended) and the kind
 *     k = (s8)R[0xE] (signed): any kind but 0 and 1 ends there;
 *   - kind 1: starts an effect with a = R + 0x38, b = (s16 at R + 0x3E) / 2 (rounded toward zero: the asm adds the sign bit, then shifts), c = 0, d = 0x4000, e = R[1], f = D_800986C0,
 *     g = v | 0x10000000, h = 0, i = 0x80 (Nearobj_append_single);
 *   - kind 0, R[3] & 0x40 set: the same with d = 0xA000; R[3] != 6 (and 0x40 clear): d = 0xC000; R[3] == 6 and (s8)R[0xF] == 0: d = 0xC000 and g = 0x31000000;
 *   - kind 0, R[3] == 6, (s8)R[0xF] != 0: no effect; with dx = P[0] - s16(R+0x38), dy = P[2 bytes later] - s16(R+0x3A), dz = ... - s16(R+0x3C) and lim = the half as
 *     above, when lim * lim (32-bit, unsigned compare) >= dx * dx + dy * dy + dz * dz (32-bit) and the signed byte D_800B5224 is zero: F |= 0x10000000, then
 *     F = (F & ~0x00FFFFFF) | ((F & 0x00FFFFFF) + w) | 0x01000000 with w = 0x30 for (s8)R[0xF] == 2, 0x40 for 3, else 0x20 (the second statement reads F again; the top byte keeps
 *     the bits it had, bit 28 from the first statement and bit 24 from the second are ORed in).
 *
 * The callees are **recording doubles** (wraps.h: Nearobj_append_single's own `ft_hook_Nearobj_append_single`; the three handlers through a private R4 table, pc_r4_install). A double logs one
 * record at its entry: its arguments (a pointer as the RAM offset it points to) and a snapshot of **every byte of memory the production callee reads**. Nearobj_append_single (its asm in
 * Nearobj_append_single.s) reads the count Nearobj_count (from 0x40 on it returns at once), the 8 bytes at `a` (copied twice), the word at `f + 4`, the mask Nearobj_slot_mask and, for every set bit of
 * (word & mask), one of the 24 object pointers Nearobj_slot_records[]: the snapshot is `src[8]`, `flink`, `cnt`, `mask` and `tab[24]`; a handler gets the record, whose 0x48 bytes it may read
 * (the snapshot `rec`). The fixtures seed valid values for all of them (a count below 0x40, a word whose masked bits include the sign bit, 24 word-aligned RAM pointers with room through object + 0xC3), so the conditional
 * reads are real ones. A handler may also store one scripted byte into the image (a handler that changes the record is how the order "handler first, record fields read afterwards" is
 * observed). At every baseline entry of the effect double (not the deliberate change-then-restore controls, whose byte flips may invalidate an input on purpose) the test asserts the
 * actual snapshot: every pointer the mask selects (bit 31 - k of the link word & the mask, the low byte dropped when bit 7 is set; none from a count of 0x40 on) is word-aligned, KSEG0, and
 * its whole destination object + 0xBC..0xC3 lies in RAM. Random pointers are word indices drawn over 0..(RAM size - 0xC4) / 4 and scaled; a placement that lets the handler's scripted
 * store hit a selected pointer has that pointer's bit dropped (`repair_inputs`); `validator_controls` checks the validator itself (the offset 0x22C1F0 case, misaligned, past the end).
 *
 * Expectations: (1) the literal rows `rows`: the expected call list as numbers and the expected snapshots (built from the row, independently of the double), the expected complete
 * image of **RAM (all 2 MiB) and the scratchpad (all of it)** being the entry image plus exactly the stores of the row (the word F; the handler's scripted byte), compared byte for byte
 * with the C's result and with the model's; `fi_control` (a stray store in both results, on the record) and the far-store controls (RAM +0x1F0010 and scratchpad +0x1F00 in both
 * results) must be rejected by it; (2) `model()`, the asm in its access order (the handler call first; the signed byte reads; the squares in 32 bits), run on the same entry image
 * before the C: the call list with its snapshots and the whole image, for the rows and for 6,000 seeded random cases (the record at random words of RAM, also overlapping the
 * globals it reads and writes: the player position, F, D_800B5224, and the callee's inputs). Between the runs and the cases the whole RAM and scratchpad are put back; the base image
 * is a position-dependent pattern (so a stray store of any constant changes a byte). Controls: (a) the change-then-restore controls: for every call of every row and every byte of the
 * snapshot, the C is run once more with that byte changed just before the double's entry log and restored when it returns (the final images stay equal), and the log must differ from
 * the baseline; (b) the explicit flawed asm-order models (`F_*`: the record fields read before the handler, the halfword halved by an arithmetic shift, the table byte sign-extended,
 * the squares compared signed, the top byte of F replaced, the flags tested under a mask, D_800B5224 ignored) must each be rejected by the call-list and image comparison. Named paths
 * are counted and asserted. */
#include "functest.h"
#include "fullimg.h"
#include "fullmem.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "r4.h"
#include "runtime.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

void StgFx_step_effect(u8 *arg0);

#define TAB 0x8A214u  /* StgFx_state_handlers: the handler table (code addresses) */
#define BYT 0x97DDCu  /* D_80097DDC: the colour byte table */
#define PX 0xB51C4u   /* Player_work_pos, D_800B51C6, D_800B51C8: the player position */
#define F5224 0xB5224u
#define F5338 0xB5338u
#define AREA 0x986C0u /* D_800986C0 */
#define CNT 0x988E0u  /* Nearobj_count: Nearobj_append_single's effect count */
#define MASK 0x98798u /* Nearobj_slot_mask: its mask */
#define TABP 0xBE478u /* Nearobj_slot_records: its 24 object pointers */
#define NTAB 24
#define RECLEN 0x48
#define H_A (PS1_KSEG0_BASE | 0x12340U)
#define H_B (PS1_KSEG0_BASE | 0x12380U)
#define H_C (PS1_KSEG0_BASE | 0x123C0U)
#define K_H0 100 /* the handler of table index 0..2: K_H0 + index */
#define K_FX 1   /* the effect */
#define MAXCALL 4

/* the seeds of the literal rows: valid inputs for Nearobj_append_single's conditional reads (count below 0x40; the link word & the mask has the sign bit set and a clear low byte; aligned RAM pointers) */
#define SEED_CNT 0x12u
#define SEED_MASK 0xF0F0F0F0u
#define SEED_FLINK 0xA5C3F00Fu
#define SEED_TAB(k) (PS1_KSEG0_BASE + 0x180000u + 0x100u * (u32)(k))

typedef struct {
    int kind;
    long long v[9];
    u8 src[8];  /* K_FX: the 8 bytes at a */
    u32 flink;  /* K_FX: the word at f + 4 */
    u32 cnt, mask, tab[NTAB]; /* K_FX: Nearobj_count, Nearobj_slot_mask, Nearobj_slot_records[] */
    u8 rec[RECLEN]; /* K_H0 + i: the record the handler gets */
} Call;
typedef struct {
    u32 n;
    Call c[MAXCALL];
} Log;

typedef struct {
    u32 off; /* the byte stored after the handler's call: ps1ram[rec + off] = val (0: none) */
    u8 val;
} HSet;

/* The change-then-restore control: before the n-th entry log of the calls of `kind` one byte of the snapshot region is flipped, and put back when the double returns. region: 0 src (a + off),
 * 1 the link word (f + 4 + off), 2 cnt, 3 mask, 4 tab, 5 the record (rec + off) */
typedef struct {
    int on, kind, region, active;
    u32 nth, off, hits, addr;
    u8 orig;
} Pert;

static Log lg;
static HSet hset;
static Pert pt;
static u32 kind_seen[4];
static u32 hrec_base; /* the record's offset, for the scripted store */
static int flaw;

enum {
    F_NONE,
    F_KIND_EARLY,    /* the kind and the colour index read before the handler (the asm reads them after) */
    F_FLAGS_EARLY,   /* the flags byte read before the handler */
    F_B_SHIFT,       /* the halfword halved by an arithmetic shift (rounding down for negative values) */
    F_COLOR_SIGNED,  /* the table byte sign-extended */
    F_SQ_SIGNED,     /* lim * lim compared with the sum of the squares signed */
    F_TOP_BYTE_SET,  /* the top byte of F replaced by 1 (the high bits dropped) */
    F_FLAG6_MASK,    /* the flags value 6 tested under a mask: (flags & 6) == 6 */
    F_SKIP_5224,     /* D_800B5224 ignored */
    F_NFLAW
};

static u32 hoff(const u8 *p) {
    return (u32)(p - ps1ram);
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

static int kind_idx(int kind) {
    return kind == K_FX ? 0 : kind - K_H0 + 1;
}
/* the control's byte flip, just before the entry log of the matching call (a_off / f_off / rec_off: the call's pointers as RAM offsets) */
static void pert_in(int kind, u32 a_off, u32 f_off, u32 rec_off) {
    u32 nth = kind_seen[kind_idx(kind)]++;
    u32 addr;

    if (!pt.on || pt.kind != kind || pt.nth != nth)
        return;
    switch (pt.region) {
    case 0:
        addr = a_off + pt.off;
        break;
    case 1:
        addr = f_off + 4 + pt.off;
        break;
    case 2:
        addr = CNT + pt.off;
        break;
    case 3:
        addr = MASK + pt.off;
        break;
    case 4:
        addr = TABP + pt.off;
        break;
    default:
        addr = rec_off + pt.off;
        break;
    }
    pt.addr = addr;
    pt.orig = ps1ram[addr];
    ps1ram[addr] ^= 0x5A;
    pt.active = 1;
    pt.hits++;
}
/* ... and its restoration on return (not when the handler's own scripted store overwrote the byte: that store is the baseline's too) */
static void pert_out(int handler) {
    if (!pt.active)
        return;
    if (!(handler && hset.off != 0 && pt.addr == hrec_base + hset.off))
        ps1ram[pt.addr] = pt.orig;
    pt.active = 0;
}

/* Nearobj_append_single stores 8 bytes at object + 0xBC (through +0xC3) for every object pointer its mask selects: a valid pointer is a word-aligned KSEG0 address whose whole destination lies in RAM */
#define OBJ_EXT 0xC4u
static int obj_ptr_ok(u32 p) {
    return (p & 3u) == 0 && (p & ~(u32)PS1_RAM_MASK) == PS1_KSEG0_BASE && (p & PS1_RAM_MASK) + OBJ_EXT <= PS1_RAM_SIZE;
}
/* the pointers Nearobj_slot_records[0..23] the callee follows: bit 31 - k of (link word & mask), the low byte dropped when bit 7 is set; none from a count of 0x40 on (it returns at once) */
static u32 fx_selected(u32 cnt, u32 mask, u32 flink) {
    u32 bits;

    if (cnt >= 0x40)
        return 0;
    bits = flink & mask;
    if (bits & 0x80)
        bits &= ~0xFFu;
    return bits & 0xFFFFFF00u;
}
static int fx_selected_ok(u32 cnt, u32 mask, u32 flink, const u32 *tab) {
    u32 bits = fx_selected(cnt, mask, flink), k;

    for (k = 0; k < NTAB; k++)
        if ((bits >> (31 - k) & 1u) && !obj_ptr_ok(tab[k]))
            return 0;
    return 1;
}
static unsigned n_base_calls, n_base_sel, n_base_selptrs; /* baseline effect entries checked; with a selected pointer; selected pointers checked */

static Call *new_call(int kind) {
    Call *c;

    FT_CHECK(lg.n < MAXCALL);
    if (lg.n >= MAXCALL)
        return NULL;
    c = &lg.c[lg.n++];
    memset(c, 0, sizeof(*c));
    c->kind = kind;
    return c;
}
/* Nearobj_append_single's double: the arguments (pointers as RAM offsets) and the snapshot of what the callee reads */
static void rec_fx(u32 a, s32 b, s32 c_, s32 d, s32 e, u32 f, s32 g, s32 h, s32 i) {
    Call *c;
    u32 k;

    pert_in(K_FX, a, f, 0);
    c = new_call(K_FX);
    if (c != NULL) {
        c->v[0] = a;
        c->v[1] = b;
        c->v[2] = c_;
        c->v[3] = d;
        c->v[4] = e;
        c->v[5] = f;
        c->v[6] = g;
        c->v[7] = h;
        c->v[8] = i;
        memcpy(c->src, ps1ram + a, 8);
        c->flink = rd32(ps1ram + f + 4);
        c->cnt = rd32(ps1ram + CNT);
        c->mask = rd32(ps1ram + MASK);
        for (k = 0; k < NTAB; k++)
            c->tab[k] = rd32(ps1ram + TABP + 4 * k);
        if (!pt.on) { /* a baseline entry (not a deliberate change-then-restore control): the callee's conditional inputs must be valid */
            u32 sel = fx_selected(c->cnt, c->mask, c->flink);

            FT_CHECK(fx_selected_ok(c->cnt, c->mask, c->flink, c->tab));
            n_base_calls++;
            n_base_sel += sel != 0;
            for (k = 0; k < NTAB; k++)
                n_base_selptrs += sel >> (31 - k) & 1u;
        }
    }
    pert_out(0);
}
static s32 h41bc(u8 *a, s32 b, s32 c, s32 d, s32 e, u8 *f, s32 g, s32 h, s32 i) {
    rec_fx(hoff(a), b, c, d, e, hoff(f), g, h, i);
    return 0;
}
static void handler(int idx, u8 *rec) {
    Call *c;

    pert_in(K_H0 + idx, 0, 0, hoff(rec));
    c = new_call(K_H0 + idx);
    if (c != NULL) {
        c->v[0] = hoff(rec);
        memcpy(c->rec, rec, RECLEN);
    }
    if (hset.off != 0)
        ps1ram[hrec_base + hset.off] = hset.val;
    pert_out(1);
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
    ft_hook_Nearobj_append_single = h41bc;
    pc_r4_install(&r4_t);
}
static void uninstall(void) {
    ft_hook_Nearobj_append_single = NULL;
    pc_r4_install(NULL);
}

static u32 rng_state = 0x441CCu;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

typedef struct {
    unsigned n_cases, n_k0, n_k1, n_other, n_flag40, n_plain, n_f0, n_dist, n_taken, n_blocked_5224, n_far, n_f2, n_f3, n_fneg, n_wneg, n_hset, n_overlap, n_big, n_farctl, n_farctl_ok,
        n_untouched, n_cnt_big;
} Counts;
static Counts ct;

/* a random valid object pointer: a word index in 0..(RAM size - OBJ_EXT) / 4, then scaled (the ends of the range a sixteenth of the time each) */
static u32 rnd_obj_ptr(void) {
    u32 maxw = (PS1_RAM_SIZE - OBJ_EXT) / 4u;
    u32 r = rng() % 16;
    u32 w = r == 0 ? maxw : r == 1 ? 0 : rng() % (maxw + 1);

    return PS1_KSEG0_BASE | (w * 4u);
}

/* the halfword w halved as the asm does: the sign bit added, then shifted (F_B_SHIFT: only shifted) */
static s32 half(u32 hw) {
    u32 sh = (hw & 0xFFFFu) << 16;

    if (flaw == F_B_SHIFT)
        return (s32)sh >> 17;
    return (((s32)sh >> 16) + (s32)(sh >> 31)) >> 1;
}

/* StgFx_step_effect.s: the asm in its order, on the image in ps1ram, with the same doubles; `flaw` selects a flawed variant */
static void model(u32 rec) {
    u8 *r = ps1ram + rec;
    u32 tab, s0 = rec, v, fl, f;
    s32 kind, a3, e, b;
    u32 d_;
    u32 w;
    s32 kind_early = (s8)r[0xE]; /* PS1-layout */
    s32 f0d_early = (s8)r[0xD]; /* PS1-layout */
    u32 fl_early = r[3]; /* PS1-layout */

    /* lbu v0, 9(s0); lw v0, StgFx_state_handlers(v0*4); jalr */
    tab = rd32(ps1ram + TAB + 4u * r[9]); /* PS1-layout */
    if (tab == H_A)
        h_a(r);
    else if (tab == H_B)
        h_b(r);
    else if (tab == H_C)
        h_c(r);
    /* lb v0, 0xD(s0); lb v1, 0xE(s0); lbu t1, D_80097DDC(v0) */
    v = ps1ram[BYT + (u32)(flaw == F_KIND_EARLY ? f0d_early : (s32)(s8)ps1ram[s0 + 0xD])];
    if (flaw == F_COLOR_SIGNED)
        v = (u32)(s32)(s8)v;
    kind = flaw == F_KIND_EARLY ? kind_early : (s8)ps1ram[s0 + 0xE];
    if (kind == 1) {
        a3 = 0x4000;
        goto call;
    }
    if (kind >= 2 || kind != 0)
        return;
    fl = flaw == F_FLAGS_EARLY ? fl_early : ps1ram[s0 + 3];
    if (fl & 0x40) {
        a3 = 0xA000;
        goto call;
    }
    if (flaw == F_FLAG6_MASK ? (fl & 6) != 6 : fl != 6) {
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
        lim = half((u16)rds16(ps1ram + s0 + 0x3E));
        prod = lim * lim;
        lim2 = (u32)prod;
        sum = a1 + a0 + t0;
        if (flaw == F_SQ_SIGNED ? (s32)lim2 < (s32)sum : lim2 < sum)
            return;
        if (flaw != F_SKIP_5224 && (s8)ps1ram[F5224] != 0)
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

            if (flaw == F_TOP_BYTE_SET)
                wr32(F5338, ((x & 0x00FFFFFFu) + (u32)e) | 0x01000000u);
            else
                wr32(F5338, (x & ~0x00FFFFFFu) | ((x & 0x00FFFFFFu) + (u32)e) | 0x01000000u);
        }
        return;
    }
call:
    d_ = (u32)a3;
    w = v | 0x10000000u;
call2:
    b = half((u16)rds16(ps1ram + s0 + 0x3E));
    e = ps1ram[s0 + 1];
    rec_fx(s0 + 0x38, b, 0, (s32)d_, e, AREA, (s32)w, 0, 0x80);
}

/* the record's fields */
typedef struct {
    u8 f01, f03, f09, f0D, f0E, f0F;
    s16 x, y, z, w;
} Rf;

/* the starting image: the tables, the player, the flag bytes, the word F, the callee's inputs (count, mask, link word, the 24 pointers); the record's fields over a recognisable fill
 * (0x5A: the unwritten bytes of the record stay) */
typedef struct {
    s16 px, py, pz;
    u8 f5224;
    u32 fw;
    u8 tab_byte[5]; /* D_80097DDB..D_80097DDF: the byte before the table, then T[0..3] */
    u8 handler;     /* the table entry index 0..2 of f09: which handler the table gives */
    u32 cnt, mask, flink, tab[NTAB];
} Start;

static void seed_rows(Start *s) {
    u32 k;

    s->cnt = SEED_CNT;
    s->mask = SEED_MASK;
    s->flink = SEED_FLINK;
    for (k = 0; k < NTAB; k++)
        s->tab[k] = SEED_TAB(k);
}

static void set_start(u32 rec, const Rf *f, const Start *s) {
    u32 i;

    for (i = 0; i < RECLEN; i++)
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
    wr32(CNT, s->cnt);
    wr32(MASK, s->mask);
    wr32(AREA + 4, s->flink);
    for (i = 0; i < NTAB; i++)
        wr32(TABP + 4 * i, s->tab[i]);
}

/* whole RAM and scratchpad: the base (pattern fill), the entry image of a run, the results of the C and the model, the literal image, a flawed model's result */
static FmImg im_base, im_entry, im_c, im_m, im_want, im_f;
static Log log_c, log_m, log_f, log_p;
static unsigned fail_rows;
static unsigned rej[F_NFLAW], flawruns[F_NFLAW];
static unsigned n_pert, n_pert_rows;

static int same_log(const Log *a, const Log *b) {
    u32 i;
    int k;

    if (a->n != b->n)
        return 0;
    for (i = 0; i < a->n; i++) {
        const Call *x = &a->c[i], *y = &b->c[i];

        if (x->kind != y->kind)
            return 0;
        for (k = 0; k < 9; k++)
            if (x->v[k] != y->v[k])
                return 0;
        if (memcmp(x->src, y->src, 8) != 0 || x->flink != y->flink || x->cnt != y->cnt || x->mask != y->mask || memcmp(x->tab, y->tab, sizeof(x->tab)) != 0 ||
            memcmp(x->rec, y->rec, RECLEN) != 0)
            return 0;
    }
    return 1;
}

/* runs the model, then the C, from the entry image (the whole RAM and scratchpad, taken from the live memory now); fills log_m / im_m and log_c / im_c; the entry image is put back after each run */
static void run_both(u32 rec) {
    fm_save(&im_entry);
    memset(&lg, 0, sizeof(lg));
    memset(kind_seen, 0, sizeof(kind_seen));
    hrec_base = rec;
    flaw = F_NONE;
    model(rec);
    log_m = lg;
    fm_save(&im_m);
    fm_load(&im_entry);
    memset(&lg, 0, sizeof(lg));
    memset(kind_seen, 0, sizeof(kind_seen));
    StgFx_step_effect(ps1ram + rec);
    log_c = lg;
    fm_save(&im_c);
    fm_load(&im_entry);
}

/* a flawed model on the entry image: rejected when its call list (with the snapshots) or its whole image differs from the C's; the entry image is put back */
static void run_flawed(u32 rec, int f) {
    memset(&lg, 0, sizeof(lg));
    memset(kind_seen, 0, sizeof(kind_seen));
    hrec_base = rec;
    flaw = f;
    model(rec);
    flaw = F_NONE;
    log_f = lg;
    fm_save(&im_f);
    fm_load(&im_entry);
    flawruns[f]++;
    if (!same_log(&log_f, &log_c) || !fm_equal(&im_f, &im_c))
        rej[f]++;
}

/* The change-then-restore controls of one case: for every call of the baseline log (log_c) and every byte of its snapshot, the C runs once more with that byte changed just before the
 * double's entry log and restored on return: the log must differ from the baseline, and the final image must equal the baseline's image. Run from the entry image. */
static void input_controls(const char *name, u32 rec) {
    u32 i, k, n;

    for (i = 0; i < log_c.n; i++) {
        int kind = log_c.c[i].kind;
        u32 nth = 0, j;

        for (j = 0; j < i; j++)
            nth += log_c.c[j].kind == kind;
        for (k = 0; k < (kind == K_FX ? 8u + 4u + 4u + 4u + 4u * NTAB : (u32)RECLEN); k++) {
            int region;
            u32 off;

            if (kind == K_FX) {
                if (k < 8) {
                    region = 0;
                    off = k;
                } else if (k < 12) {
                    region = 1;
                    off = k - 8;
                } else if (k < 16) {
                    region = 2;
                    off = k - 12;
                } else if (k < 20) {
                    region = 3;
                    off = k - 16;
                } else {
                    region = 4;
                    off = k - 20;
                }
            } else {
                region = 5;
                off = k;
            }
            memset(&pt, 0, sizeof(pt));
            pt.on = 1;
            pt.kind = kind;
            pt.nth = nth;
            pt.region = region;
            pt.off = off;
            memset(&lg, 0, sizeof(lg));
            memset(kind_seen, 0, sizeof(kind_seen));
            hrec_base = rec;
            StgFx_step_effect(ps1ram + rec);
            log_p = lg;
            n = pt.hits;
            memset(&pt, 0, sizeof(pt));
            FT_CHECK(n == 1);
            n_pert++;
            if (same_log(&log_c, &log_p))
                fprintf(stderr, "StgFx_step_effect: row \"%s\": a changed-and-restored input (call %u of kind %d, region %d, byte 0x%X) was not seen by the entry log\n", name, (unsigned)i, kind, region,
                        off);
            FT_CHECK(!same_log(&log_c, &log_p));
            if (n_pert % 8 == 1) { /* the final image equals the baseline's (the byte was put back) */
                static FmImg after;

                fm_save(&after);
                FT_CHECK(fm_equal(&after, &im_c));
            }
            fm_load(&im_entry);
        }
    }
    n_pert_rows++;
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

/* the record of a row as a handler gets it, from the row's fields alone (the unwritten bytes keep the 0x5A fill) */
static void lit_rec(const Row *w, u8 *out) {
    u16 h;

    memset(out, 0x5A, RECLEN);
    out[1] = w->f.f01; /* PS1-layout */
    out[3] = w->f.f03; /* PS1-layout */
    out[9] = w->f.f09; /* PS1-layout */
    out[0xD] = w->f.f0D; /* PS1-layout */
    out[0xE] = w->f.f0E; /* PS1-layout */
    out[0xF] = w->f.f0F; /* PS1-layout */
    h = (u16)w->f.x;
    memcpy(out + 0x38, &h, 2); /* PS1-layout */
    h = (u16)w->f.y;
    memcpy(out + 0x3A, &h, 2); /* PS1-layout */
    h = (u16)w->f.z;
    memcpy(out + 0x3C, &h, 2); /* PS1-layout */
    h = (u16)w->f.w;
    memcpy(out + 0x3E, &h, 2); /* PS1-layout */
}

static void check_row(const Row *w) {
    u32 rec = w->rec;
    u32 k;
    int ok, f;
    Start st = w->s;

    seed_rows(&st);
    hset = w->hs;
    set_start(rec, &w->f, &st);
    run_both(rec);
    /* the literal expectation: the call list with the snapshots ... */
    {
        Log want;
        Call *c;
        u8 recb[RECLEN];

        memset(&want, 0, sizeof(want));
        lit_rec(w, recb);
        c = &want.c[want.n++];
        c->kind = K_H0 + w->hid;
        c->v[0] = rec;
        memcpy(c->rec, recb, RECLEN);
        if (w->hs.off != 0)
            recb[w->hs.off] = w->hs.val; /* the handler's scripted store, before the effect */
        if (w->fx) {
            c = &want.c[want.n++];
            c->kind = K_FX;
            c->v[0] = rec + 0x38;
            c->v[1] = w->b;
            c->v[2] = 0;
            c->v[3] = w->d;
            c->v[4] = w->f.f01;
            c->v[5] = AREA;
            c->v[6] = (s32)w->g;
            c->v[7] = 0;
            c->v[8] = 0x80;
            memcpy(c->src, recb + 0x38, 8);
            c->flink = SEED_FLINK;
            c->cnt = SEED_CNT;
            c->mask = SEED_MASK;
            for (k = 0; k < NTAB; k++)
                c->tab[k] = SEED_TAB(k);
        }
        ok = same_log(&want, &log_c) && same_log(&want, &log_m);
        if (!ok) {
            fprintf(stderr, "StgFx_step_effect row \"%s\": call list or snapshots differ from the literal ones (C %u calls, model %u, want %u)\n", w->name, log_c.n, log_m.n, want.n);
            fail_rows++;
        }
        FT_CHECK(ok);
    }
    /* ... and the literal image of the whole RAM and the whole scratchpad: the entry image plus the handler's byte and the new word F */
    fm_copy(&im_want, &im_entry);
    if (w->hs.off != 0)
        im_want.ram[rec + w->hs.off] = w->hs.val;
    if (w->new_fw)
        memcpy(im_want.ram + F5338, &w->nfw, 4);
    ok = !fm_cmp(w->name, "the C", &im_want, &im_c) && !fm_cmp(w->name, "the model", &im_want, &im_m);
    if (!ok)
        fail_rows++;
    FT_CHECK(ok);
    /* the collateral-store controls: on the record's window, and far away (RAM +0x1F0010, scratchpad +0x1F00); the literal comparison must reject each */
    FT_CHECK(fi_control(im_want.ram + rec, im_c.ram + rec, im_m.ram + rec, RECLEN));
    ct.n_farctl_ok += (unsigned)fm_far_controls(&im_want, &im_c, &im_m, &ct.n_farctl);
    for (f = F_NONE + 1; f < F_NFLAW; f++)
        run_flawed(rec, f);
    input_controls(w->name, rec);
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

/* The handler's scripted store (a byte of the record, stored before the effect) lands on a word of the callee's inputs when the record is placed over them: apply it virtually, and where a
 * selected pointer is then invalid (the store hit it), drop its bit from the mask or the link word (the one the store did not hit). The store is taken back afterwards. */
static unsigned n_repair_drop;
static int hit_by(u32 addr, u32 hb) {
    return hb >= addr && hb < addr + 4;
}
static void repair_inputs(u32 rec) {
    u32 hb = rec + hset.off, k, sel;
    u8 orig;

    if (hset.off == 0)
        return;
    orig = ps1ram[hb];
    ps1ram[hb] = hset.val;
    sel = fx_selected(rd32(ps1ram + CNT), rd32(ps1ram + MASK), rd32(ps1ram + AREA + 4));
    for (k = 0; k < NTAB; k++) {
        u32 addr = TABP + 4 * k;

        if ((sel >> (31 - k) & 1u) && !obj_ptr_ok(rd32(ps1ram + addr))) {
            u32 w = hit_by(MASK, hb) ? AREA + 4 : MASK;

            FT_CHECK(hit_by(addr, hb)); /* only the scripted store can make a seeded pointer invalid */
            wr32(w, rd32(ps1ram + w) & ~(1u << (31 - k)));
            n_repair_drop++;
        }
    }
    ps1ram[hb] = orig;
}

static void run_case(void) {
    Rf f;
    Start s;
    u32 rec, i;
    int ov = (int)(rng() % 16);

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
    /* the callee's inputs: a count mostly below 0x40, a random mask and link word, 24 aligned RAM pointers with room through object + 0xC3 */
    s.cnt = rng() % 8 == 0 ? rng() : rng() % 0x40;
    ct.n_cnt_big += s.cnt >= 0x40;
    s.mask = rng();
    s.flink = rng();
    for (i = 0; i < NTAB; i++)
        s.tab[i] = rnd_obj_ptr();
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
    /* the overlapping placements: the record's bytes over the player position, F or D_800B5224, the byte table, and the callee's inputs (count, mask, link word, pointers) */
    if (ov == 0)
        rec = PX - 0x38 + (rng() % 6) * 4;
    else if (ov == 1)
        rec = F5338 - 0x38 - (rng() % 4) * 4;
    else if (ov == 2)
        rec = F5224 - 0x3C + (rng() % 4) * 4;
    else if (ov == 3)
        rec = BYT - 0x30;
    else if (ov == 4)
        rec = CNT - 0x38 - (rng() % 4) * 4;
    else if (ov == 5)
        rec = AREA + 4 - 0x20 - (rng() % 6) * 4;
    else if (ov == 6)
        rec = TABP - 0x30 + (rng() % 6) * 4; /* the pointers over the record's tail from +0x1C..+0x30 on (the source, the radius), never its header */
    else if (ov == 7)
        rec = MASK - 0x30 - (rng() % 4) * 4;
    if (ov <= 7)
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
    repair_inputs(rec);
    {
        char what[40];
        int ok, fl;

        run_both(rec);
        snprintf(what, sizeof(what), "random case %u", ct.n_cases);
        ok = same_log(&log_c, &log_m);
        if (!ok) {
            fprintf(stderr, "StgFx_step_effect random case %u: call list differs (C %u calls, model %u)\n", ct.n_cases, log_c.n, log_m.n);
        }
        FT_CHECK(ok);
        ok = fm_equal(&im_c, &im_m);
        if (!ok)
            (void)fm_cmp(what, "the C", &im_m, &im_c);
        FT_CHECK(ok);
        /* the untouched bytes against the entry image, literally: only the handler's scripted byte and the word F may change, in RAM; nothing in the scratchpad */
        fm_copy(&im_want, &im_entry);
        if (hset.off != 0 && log_c.n >= 1)
            im_want.ram[rec + hset.off] = hset.val;
        memcpy(im_want.ram + F5338, im_c.ram + F5338, 4);
        ok = !fm_cmp(what, "the C (untouched bytes)", &im_want, &im_c) && !fm_cmp(what, "the model (untouched bytes)", &im_want, &im_m);
        ct.n_untouched += ok;
        FT_CHECK(ok);
        if (ct.n_cases % 8 == 0)
            ct.n_farctl_ok += (unsigned)fm_far_controls(&im_want, &im_c, &im_m, &ct.n_farctl);
        if (ct.n_cases < 1500) {
            for (fl = F_NONE + 1; fl < F_NFLAW; fl++)
                run_flawed(rec, fl);
        }
        if (ct.n_cases < 40)
            input_controls(what, rec);
    }
    ct.n_cases++;
    {
        /* counters by the model's call list: the handler may change the fields before they are read */
        ct.n_k0 += log_m.n >= 1 && log_m.n == 2 && log_m.c[1].v[3] != 0x4000;
        ct.n_k1 += log_m.n == 2 && log_m.c[1].v[3] == 0x4000;
        ct.n_flag40 += log_m.n == 2 && log_m.c[1].v[3] == 0xA000;
        ct.n_plain += log_m.n == 2 && log_m.c[1].v[3] == 0xC000 && log_m.c[1].v[6] != 0x31000000;
        ct.n_f0 += log_m.n == 2 && log_m.c[1].v[6] == 0x31000000;
        ct.n_other += log_m.n == 1 && memcmp(im_m.ram + F5338, im_entry.ram + F5338, 4) == 0;
        ct.n_taken += log_m.n == 1 && memcmp(im_m.ram + F5338, im_entry.ram + F5338, 4) != 0;
        ct.n_wneg += (s16)(im_entry.ram[rec + 0x3E] | (im_entry.ram[rec + 0x3F] << 8)) < 0;
    }
}

/* the validity check is itself checked: invalid inputs (the reviewer's selected entry 3 = KSEG0 + 0x22C1F0, a misaligned pointer, a destination crossing the end of RAM, a non-KSEG0 address) are rejected
 * only where the mask selects them (and not at all from a count of 0x40 on); the last valid pointer is accepted */
static void validator_controls(void) {
    u32 tab[NTAB], k;

    for (k = 0; k < NTAB; k++)
        tab[k] = SEED_TAB(k);
    FT_CHECK(obj_ptr_ok(PS1_KSEG0_BASE) && obj_ptr_ok(PS1_KSEG0_BASE + PS1_RAM_SIZE - OBJ_EXT) && obj_ptr_ok(PS1_KSEG0_BASE + 0x1FFF3Cu));
    FT_CHECK(!obj_ptr_ok((PS1_KSEG0_BASE + 0x22C1F0u)) && !obj_ptr_ok(PS1_KSEG0_BASE + 0x1FFF40u) && !obj_ptr_ok(PS1_KSEG0_BASE + 0x100002u) && !obj_ptr_ok(0x00100000u) && !obj_ptr_ok(0xA0100000u));
    FT_CHECK(fx_selected_ok(30, 0x10184100u, 0xFFFFFFFFu, tab));
    tab[3] = (PS1_KSEG0_BASE + 0x22C1F0u);
    FT_CHECK(!fx_selected_ok(30, 0x10184100u, 0xFFFFFFFFu, tab)); /* entry 3 is bit 28 */
    FT_CHECK(fx_selected_ok(30, 0x10184100u & ~0x10000000u, 0xFFFFFFFFu, tab));
    FT_CHECK(fx_selected_ok(30, 0x10184100u, 0xEFFFFFFFu, tab));
    FT_CHECK(fx_selected_ok(0x40, 0x10184100u, 0xFFFFFFFFu, tab)); /* the callee returns at once */
    tab[3] = SEED_TAB(3) | 1u;
    FT_CHECK(!fx_selected_ok(0, 0x10184100u, 0xFFFFFFFFu, tab)); /* misaligned */
    FT_CHECK(fx_selected(0x12, 0xF0F0F0F0u, 0xA5C3F00Fu) == 0xA0C0F000u); /* the sign bit set, a clear low byte */
    FT_CHECK(fx_selected(0, 0xFFFFFF80u, 0xFFFFFFFFu) == 0xFFFFFF00u && fx_selected(0, 0xFFFFFF7Fu, 0xFFFFFFFFu) == 0xFFFFFF00u);
}

void functest_StgFx_step_effect(void) {
    static FmImg saved;
    u32 i;
    int f;
    unsigned row_far = 0, row_far_ok = 0;

    fm_save(&saved);
    validator_controls();
    fm_pattern();
    install();
    fm_save(&im_base);
    for (i = 0; i < sizeof(rows) / sizeof(rows[0]); i++) {
        check_row(&rows[i]);
        fm_load(&im_base);
    }
    FT_CHECK(fail_rows == 0);
    row_far = ct.n_farctl;
    row_far_ok = ct.n_farctl_ok;
    FT_CHECK(row_far == 2 * (sizeof(rows) / sizeof(rows[0])) && row_far_ok == row_far);
    FT_CHECK(n_pert_rows == sizeof(rows) / sizeof(rows[0]));
    for (i = 0; i < 6000; i++) {
        run_case();
        fm_load(&im_base);
    }
    FT_CHECK(ct.n_k1 > 300 && ct.n_flag40 > 100 && ct.n_plain > 200 && ct.n_f0 > 100);
    FT_CHECK(ct.n_taken > 150 && ct.n_other > 2000 && ct.n_wneg > 1000 && ct.n_hset > 1500 && ct.n_overlap > 1500 && ct.n_cnt_big > 300);
    FT_CHECK(n_base_sel > 2000 && n_base_selptrs > 10000);
    FT_CHECK(n_repair_drop >= 1);
    FT_CHECK(ct.n_untouched == ct.n_cases && ct.n_farctl > 700 && ct.n_farctl_ok == ct.n_farctl);
    for (f = F_NONE + 1; f < F_NFLAW; f++) {
        if (rej[f] < 3)
            fprintf(stderr, "StgFx_step_effect: the flawed model %d was rejected only %u times in %u runs\n", f, rej[f], flawruns[f]);
        FT_CHECK(rej[f] >= 3);
    }
    printf("StgFx_step_effect: %u rows + %u cases; %u far-store controls (all rejected); %u input-restore controls (over %u row/case runs, all seen); flawed models rejected:", (unsigned)(sizeof(rows) / sizeof(rows[0])),
           ct.n_cases, ct.n_farctl, n_pert, n_pert_rows);
    for (f = F_NONE + 1; f < F_NFLAW; f++)
        printf(" %u/%u", rej[f], flawruns[f]);
    printf("\n");
    printf("StgFx_step_effect: %u baseline effect entries checked (valid selected pointers: %u entries select one, %u pointers); %u selecting bits dropped where the scripted store hit a pointer\n", n_base_calls, n_base_sel,
           n_base_selptrs, n_repair_drop);
    uninstall();
    fm_load(&saved);
}
