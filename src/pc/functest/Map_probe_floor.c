/* DATA-OK: test fixtures, not game data. Synthetic scenes (random cell grids, cell records, box lists and parts the generator draws) and the arithmetic of the function's own asm; nothing is read from the disc. */
/* Equivalence test of the FAKEMATCH(ps1-split) `Map_probe_floor` (MC-Q1, user 2026-12-04: the point copy through PS1_COPY_OVERLAP; the scratchpad-0xBC rows exercise the overlap) (src/main/collide_moji_hud.c), the height probe. The expectation is an independent model written from the original asm
 * (Map_probe_floor.s of the matching build's split), structured differently from the C: it walks the same scene with the same real callees (Map_cells_around_point the cell list,
 * Map_set_probe_vector, Pool_class_of_id, Map_tile_by_index, Map_cell_index, the box tests through Map_box_tests, Map_part_slope_height) and compares the result and the whole RAM + scratchpad image.
 * What the asm does, as the model has it: the 8 bytes at `pos` are loaded (both words) and stored to scratchpad 0xC0; the cells listed at 0x118 are visited from the last to the
 * first, and the walk repeats until a pass leaves `best` (start 0x7FFF) as it was. A negative tile of the point's own cell gives the height ~((tile & 0x1F00) >> 1) - s16[0x12E]; a
 * positive tile names a cell record (position, flags, chain) whose box list is the chain's word at +4 (flags & 0xFFF nonzero) or +8; a box whose first part's type is >= 0x100 is
 * skipped, the others go to the box test Map_box_tests[(type & 0xF0) >> 4] and, when accepted, their first `cnt` parts are walked: a part whose param has a bit in the mask
 * (Pool_class_of_id(arg3) == 0 ? 0 : 0x8000) is skipped, the others set box[4], box[5] to the record's height + y0, y1, call Map_part_slope_height, and lower `best` to box[4] under the test of
 * the sign of arg2 (>= 0: against the floor min(s16[0xC2], best); < 0: against s16[0xC2]). The result is best + s16[0x12E].
 * Cases: the overlap pre-step (pos on the scratchpad at 0xBC..0xC0, grid width 0, the case the first review round found), two literal scenes with hand-derived results (a part rejected
 * in the first pass and taken in the second; both signs of arg2), and ~700 random scenes (several cells, boxes and parts; accepted, rejected and skipped boxes; masked parts; both
 * signs of arg2; pos in ps1ram or on the scratchpad at 0xBC). The safe part types (the default path of Map_part_slope_height) keep the callee away from its ramp and diagonal shapes.
 * Flawed models (one pass only, the sign test inverted, no mask, an inverted mask, no floor, cells in ascending order, a stop after the first part, no positive tiles, a negative tile
 * of any cell, the two lists swapped, no type skip, the box test ignored, the result without s16[0x12E], the pos copy made in two steps) must each be rejected at least 3 times. */
#include "functest.h"
#include "fullimg.h"
#include "fullmem.h"
#include "trigscene.h"
#include "actorhit.h"
#include "actorhelpers.h"
#include "vec3i.h"

#include "psyq/libgpu.h"
#include "psyq/libgte.h"
#include "r4.h"

#include <limits.h>
#include <stdio.h>
#include <string.h>

s32 Map_probe_floor(u8 *pos, s32 *vec, s32 dy, u32 cls);
s32 Map_clip_box(s16 *box, s32 unused_type);
s32 Map_clip_wall_right_top(s16 *box, s32 type);
s32 Map_clip_wall_left_top(s16 *box, s32 type);
s32 Map_clip_wall_right_bottom(s16 *box, s32 type);
s32 Map_clip_wall_left_bottom(s16 *box, s32 type);
s32 Map_clip_diamond(s16 *box);
s32 Map_clip_octagon(s16 *box);
s32 Map_tile_by_index(s32 cell);
s32 Map_cell_index(s16 *point);
s32 Map_cells_around_point(SVECTOR *pos, s32 list_empty);

typedef s32 BoxFn(s16 *box, s32 type);

/* the table calls every entry as BoxFn; these two real handlers take one argument, so the test registers adapters */
static s32 box_8004EF90(s16 *box, s32 type) {
    (void)type;
    return Map_clip_diamond(box);
}
static s32 box_8004F150(s16 *box, s32 type) {
    (void)type;
    return Map_clip_octagon(box);
}

#define SP_LO 0x30u
#define SP_LEN 0x110u /* the scratchpad window the function may write: 0x30..0x13F */
#define ARGS 0x00123000u
#define ORG 62
#define PRE_LEN 0x200u
#define POS_RAM 0x000C8000u
#define NO_WANT INT_MIN

/* the box tests the table names, as PS1 code addresses (the types the generator draws use the entries 0, 1, 5, 6, 7) */
static const Ps1FnEntry r4_e[] = {
    {PS1_KSEG0_BASE + 0x4E304u, (void (*)(void))Map_clip_box},
    {PS1_KSEG0_BASE + 0x4E490u, (void (*)(void))Map_clip_wall_right_top},
    {PS1_KSEG0_BASE + 0x4E750u, (void (*)(void))Map_clip_wall_left_top},
    {PS1_KSEG0_BASE + 0x4EA10u, (void (*)(void))Map_clip_wall_right_bottom},
    {PS1_KSEG0_BASE + 0x4ECD0u, (void (*)(void))Map_clip_wall_left_bottom},
    {PS1_KSEG0_BASE + 0x4EF90u, (void (*)(void))box_8004EF90},
    {PS1_KSEG0_BASE + 0x4F150u, (void (*)(void))box_8004F150},
};
static const char *const r4_n[] = {"Map_clip_box", "Map_clip_wall_right_top", "Map_clip_wall_left_top", "Map_clip_wall_right_bottom", "Map_clip_wall_left_bottom", "Map_clip_diamond", "Map_clip_octagon"};
static const Ps1FnTable r4_t = {r4_e, r4_n, 7, NULL, 0};

static void set_table(TsScene *s) {
    s->table[0] = PS1_FN_ADDR(Map_clip_box);
    s->table[1] = PS1_FN_ADDR(Map_clip_box);
    s->table[2] = PS1_FN_ADDR(Map_clip_wall_right_top);
    s->table[3] = PS1_FN_ADDR(Map_clip_wall_left_top);
    s->table[4] = PS1_FN_ADDR(Map_clip_wall_right_bottom);
    s->table[5] = PS1_FN_ADDR(Map_clip_wall_left_bottom);
    s->table[6] = PS1_FN_ADDR(box_8004EF90);
    s->table[7] = PS1_FN_ADDR(box_8004F150);
}

static u32 rng_state = 0x48EA4u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}
static s32 rnd(s32 lo, s32 hi) {
    return lo + (s32)(rng() % (u32)(hi - lo + 1));
}
static u32 rd32(const u8 *p) {
    u32 v;
    memcpy(&v, p, 4);
    return v;
}
static u32 rd16u(const u8 *p) {
    u16 v;
    memcpy(&v, p, 2);
    return v;
}
static s32 rd16s(const u8 *p) {
    s16 v;
    memcpy(&v, p, 2);
    return v;
}
static u8 *at(u32 a) {
    return ps1ram + (a & 0x1FFFFFu);
}

typedef enum {
    F_NONE,
    F_ONEPASS,
    F_SIGN,
    F_NOFLIP,
    F_MASKINV,
    F_NOFLOOR,
    F_ORDER,
    F_STOP1,
    F_NOPOS,
    F_NEGANY,
    F_SWAPLIST,
    F_NOTYPESKIP,
    F_NOBOX,
    F_NOOFF12E,
    F_SPLIT_COPY,
    F_NFLAW
} Flaw;
static Flaw flaw = F_NONE;

/* what one model run saw */
typedef struct {
    int cells_rec;    /* cells with a positive tile walked */
    int neg_hits;     /* negative tiles of the own cell that lowered or tried to lower best */
    int boxes_seen, boxes_acc, boxes_rej, boxes_skip;
    int parts_seen, parts_masked, parts_eval;
    int lowered, lowered_later, passes;
} Stat;

static Vec3i g_vec;

/* the asm, in the order it runs: the point copy, the cell list, the vector, the mask, then passes over the cells (last to first) */
static s32 model(const u8 *argp, Vec3i *vec, s32 arg2, u32 arg3, Stat *st) {
    s16 box[6] = {0, 0, 0, 0, 0, 0};
    s32 best = 0x7FFF, prev, n, idx, pass = 0, mask;
    u32 w0, w4;

    memcpy(&w0, argp, 4);
    if (flaw == F_SPLIT_COPY) {
        memcpy(g_scratch + 0xC0, &w0, 4);
        memcpy(&w4, argp + 4, 4); /* the second word read after the first was stored */ /* PS1-layout */
    } else {
        memcpy(&w4, argp + 4, 4); /* PS1-layout */
        memcpy(g_scratch + 0xC0, &w0, 4);
    }
    memcpy(g_scratch + 0xC4, &w4, 4);
    n = Map_cells_around_point((SVECTOR *)(g_scratch + 0xC0), 0);
    Map_set_probe_vector(vec);
    mask = Pool_class_of_id(arg3) == 0 ? 0 : 0x8000;
    if (flaw == F_NOFLIP)
        mask = 0;
    if (flaw == F_MASKINV)
        mask ^= 0x8000;
    for (;;) {
        prev = best;
        for (idx = 0; idx < n; idx++) {
            s32 cell = rd16s(g_scratch + 0x118 + 2 * (flaw == F_ORDER ? idx : n - 1 - idx));
            s32 tile = Map_tile_by_index(cell);
            const u8 *rec, *chain, *ent;
            u32 org0, org1, org2;

            if (tile <= 0) {
                if (flaw == F_NEGANY || cell == Map_cell_index((s16 *)(g_scratch + 0xC0))) {
                    s32 h = ~((tile & 0x1F00) >> 1) - rd16s(g_scratch + 0x12E);

                    st->neg_hits++;
                    if (h < best) {
                        best = h;
                        st->lowered++;
                        st->lowered_later += pass > 0;
                    }
                }
                continue;
            }
            if (flaw == F_NOPOS)
                continue;
            st->cells_rec++;
            rec = at(rd32(g_scratch + 0x4C)) + tile * 12;
            chain = at(rd32(rec + 8) & ((1u << 24) - 1u)); /* PS1-layout */
            {
                int four = (rd16u(rec + 6) & 0xFFF) != 0; /* PS1-layout */

                if (flaw == F_SWAPLIST)
                    four = !four;
                ent = at(rd32(chain + (four ? 4 : 8)));
            }
            org0 = rd16u(rec + 0);
            org1 = rd16u(rec + 2); /* PS1-layout */
            org2 = rd16u(rec + 4); /* PS1-layout */
            for (; rd32(ent + 8) != 0; ent += 0x10) { /* PS1-layout */
                const u8 *part = at(rd32(ent + 8)); /* PS1-layout */
                u32 type = rd16u(part + 4); /* PS1-layout */
                s32 cnt = (s32)rd32(ent + 0xC), j, run; /* PS1-layout */

                box[0] = (s16)(org0 + rd16u(ent + 0));
                box[1] = (s16)(org0 + rd16u(ent + 2)); /* PS1-layout */
                box[2] = (s16)(org2 + rd16u(ent + 4)); /* PS1-layout */
                box[3] = (s16)(org2 + rd16u(ent + 6)); /* PS1-layout */
                st->boxes_seen++;
                if (type >= 0x100 && flaw != F_NOTYPESKIP) {
                    st->boxes_skip++;
                    continue;
                }
                run = PS1_FN(BoxFn, Map_box_tests[(type & 0xF0) >> 4])(box, (s32)type) != 0;
                if (flaw == F_NOBOX)
                    run = 1;
                if (!run) {
                    st->boxes_rej++;
                    continue;
                }
                st->boxes_acc++;
                for (j = 0; j < cnt; j++, part += 8) {
                    u32 ptype = rd16u(part + 4); /* PS1-layout */

                    st->parts_seen++;
                    if (rd16u(part + 6) & (u32)mask) { /* PS1-layout */
                        st->parts_masked++;
                    } else {
                        s32 neg = flaw == F_SIGN ? arg2 >= 0 : arg2 < 0, c2 = rd16s(g_scratch + 0xC2), cand;

                        st->parts_eval++;
                        box[4] = (s16)(org1 + rd16u(part + 0));
                        box[5] = (s16)(org1 + rd16u(part + 2)); /* PS1-layout */
                        Map_part_slope_height(box, (u16)(flaw == F_NOTYPESKIP ? (ptype & 0xFF) : ptype));
                        cand = 0;
                        if (!neg) {
                            if (box[4] < best) {
                                s32 floor = c2;

                                if (best < floor && flaw != F_NOFLOOR)
                                    floor = best;
                                cand = floor < box[5];
                            }
                        } else {
                            cand = box[4] < best && c2 < box[5];
                        }
                        if (cand) {
                            best = box[4];
                            st->lowered++;
                            st->lowered_later += pass > 0;
                        }
                    }
                    if (flaw == F_STOP1)
                        break;
                }
            }
        }
        pass++;
        if (flaw == F_ONEPASS || best == prev)
            break;
    }
    st->passes = pass;
    return best + (flaw == F_NOOFF12E ? 0 : rd16s(g_scratch + 0x12E));
}

typedef struct {
    s16 p[3];
    s32 arg2;
    u32 arg3;
    int use_vec;
    int src; /* 0 ARGS, 2 S+0xBC (the destination overlaps) */
} Call;

typedef struct {
    unsigned n_cases, n_multicell, n_multipart, n_neg_hits, n_acc, n_rej, n_skip, n_masked, n_eval, n_lowered, n_later, n_passes2, n_a2pos, n_a2neg, n_src2, n_vec;
    unsigned n_ret_unchanged, n_ret_changed;
} Ct;
static Ct ct;
static unsigned n_untouched, n_checked;
static unsigned rej[F_NFLAW], flawruns[F_NFLAW];

static void fill_scratch(void) {
    u32 k;

    for (k = SP_LO; k < SP_LO + SP_LEN; k++)
        g_scratch[k] = 0xA6;
}

static FmImg im_base, im_entry, im_c, im_m, im_f;
static unsigned n_far, n_far_ok;
static int untouched_ok(const FmImg *e, const FmImg *c) {
    return memcmp(e->ram, c->ram, PS1_RAM_SIZE) == 0 && memcmp(e->scr, c->scr, SP_LO) == 0 &&
           memcmp(e->scr + SP_LO + SP_LEN, c->scr + SP_LO + SP_LEN, PS1_SCRATCH_SIZE - SP_LO - SP_LEN) == 0;
}

static void run_flawed(const u8 *argp, const Call *c, s32 ret, int f) {
    static Stat st;
    s32 fret;

    memset(&st, 0, sizeof(st));
    flaw = (Flaw)f;
    fret = model(argp, c->use_vec ? &g_vec : NULL, c->arg2, c->arg3, &st);
    flaw = F_NONE;
    fm_save(&im_f);
    fm_load(&im_entry);
    flawruns[f]++;
    if (fret != ret || !fm_equal(&im_f, &im_c))
        rej[f]++;
}

/* runs the model and the C on the same input; `argp` is where the 8 argument bytes lie, `want` the literal result of a hand-derived scene (NO_WANT: none). The entry image is the whole RAM
 * and scratchpad as the caller set them; it is put back after the model and after the C. */
static void run_one(const Call *c, const char *what, u8 *argp, int want, int with_flaws) {
    static Stat st;
    s32 ret, mret;
    int ok, f;

    fm_save(&im_entry);
    memset(&st, 0, sizeof(st));
    flaw = F_NONE;
    mret = model(argp, c->use_vec ? &g_vec : NULL, c->arg2, c->arg3, &st);
    fm_save(&im_m);
    fm_load(&im_entry);
    ret = Map_probe_floor(argp, c->use_vec ? (s32 *)&g_vec : NULL, c->arg2, c->arg3);
    fm_save(&im_c);
    fm_load(&im_entry);
    ok = ret == mret && fm_equal(&im_c, &im_m);
    if (!ok) {
        fprintf(stderr, "Map_probe_floor %s: result %d model %d\n", what, (int)ret, (int)mret);
        (void)fm_cmp(what, "the C", &im_m, &im_c);
    }
    FT_CHECK(ok);
    /* everything but the window stays as it was: RAM completely (the scene, the argument), the scratchpad outside 0x30..0x13F */
    ok = untouched_ok(&im_entry, &im_c) && untouched_ok(&im_entry, &im_m);
    if (!ok)
        fprintf(stderr, "Map_probe_floor %s: a byte outside the scratchpad window 0x30..0x13F changed\n", what);
    n_untouched += ok;
    n_checked++;
    FT_CHECK(ok);
    /* a stray byte store far from the window shows in the comparison (undone afterwards) */
    fm_copy(&im_f, &im_m);
    n_far_ok += (unsigned)fm_far_controls(&im_m, &im_c, &im_f, &n_far);
    if (want != NO_WANT) {
        ok = ret == want && mret == want;
        if (!ok)
            fprintf(stderr, "Map_probe_floor %s: model %d C %d want %d\n", what, (int)mret, (int)ret, want);
        FT_CHECK(ok);
    } else {
        ct.n_cases++;
        ct.n_multicell += st.cells_rec > 1;
        ct.n_multipart += st.parts_eval > 1;
        ct.n_neg_hits += st.neg_hits > 0;
        ct.n_acc += st.boxes_acc > 0;
        ct.n_rej += st.boxes_rej > 0;
        ct.n_skip += st.boxes_skip > 0;
        ct.n_masked += st.parts_masked > 0;
        ct.n_eval += st.parts_eval > 0;
        ct.n_lowered += st.lowered > 0;
        ct.n_later += st.lowered_later > 0;
        ct.n_passes2 += st.passes > 1;
        ct.n_a2pos += c->arg2 >= 0 && st.parts_eval > 0;
        ct.n_a2neg += c->arg2 < 0 && st.parts_eval > 0;
        ct.n_src2 += c->src == 2;
        ct.n_vec += c->use_vec;
        ct.n_ret_unchanged += mret == 0x7FFF + rd16s(im_c.scr + 0x12E);
        ct.n_ret_changed += mret != 0x7FFF + rd16s(im_c.scr + 0x12E);
    }
    if (with_flaws) {
        for (f = F_NONE + 1; f < F_NFLAW; f++)
            run_flawed(argp, c, ret, f);
    }
}

/* the 8 argument bytes (s16 x, y, z, then a pad) at the place `src` says, and the pointer to them */
static u8 *put_args(const Call *c) {
    u8 *p = c->src == 0 ? ps1ram + ARGS : g_scratch + 0xBC;
    s16 v[4];

    v[0] = c->p[0];
    v[1] = c->p[1];
    v[2] = c->p[2];
    v[3] = (s16)0x5A5A;
    memcpy(p, v, 8);
    return p;
}

static u16 safe_type(void) {
    switch (rng() % 5) {
    case 0:
        return (u16)rnd(0, 7);
    case 1:
        return (u16)rnd(0x14, 0x17);
    case 2:
        return (u16)rnd(0x56, 0x5F);
    case 3:
        return (u16)rnd(0x60, 0x6F);
    default:
        return (u16)rnd(0x70, 0x7F);
    }
}

static void gen_list(TsList *l) {
    int b, j;

    l->nbox = rnd(0, TS_MAXBOX);
    for (b = 0; b < l->nbox; b++) {
        TsBox *x = &l->box[b];
        int far_ = rng() % 8 == 0;

        x->x0 = (u16)(-rnd(20, 60) + (far_ ? 0x400 : 0));
        x->x1 = (u16)(rnd(20, 60) + (far_ ? 0x400 : 0));
        x->z0 = (u16)(-rnd(20, 60));
        x->z1 = (u16)rnd(20, 60);
        x->cnt = rnd(1, TS_MAXPART);
        for (j = 0; j < TS_MAXPART; j++) {
            x->part[j].y0 = (u16)rnd(-200, 200);
            x->part[j].y1 = (u16)((s16)x->part[j].y0 + rnd(-20, 150));
            x->part[j].type = safe_type();
            x->part[j].param = (u16)((rng() & 0x7FFF) | (rng() % 3 == 0 ? 0x8000 : 0));
        }
        if (rng() % 12 == 0)
            x->part[0].type += 0x100;
    }
}

static s16 gen_tile(int own) {
    u32 r = rng() % 100;

    if (own) {
        if (r < 70)
            return (s16)rnd(1, TS_MAXREC);
        if (r < 85)
            return (s16)(0x8000 | (rnd(0, 31) << 8) | rnd(0, 255));
        return 0;
    }
    if (r < 40)
        return 0;
    if (r < 60)
        return (s16)(0x8000 | (rnd(0, 31) << 8) | rnd(0, 255));
    return (s16)rnd(1, TS_MAXREC);
}

static void run_random(int with_flaws) {
    static TsScene s;
    static Call c;
    static const u32 arg3s[6] = {0, 0x10, 0x05, 0x40, 0xA0, 0xFF};
    char what[48];
    int r, i, pcx, pcz;

    memset(&s, 0, sizeof(s));
    s.orgx = (u8)(61 + rng() % 3);
    s.orgz = (u8)(61 + rng() % 3);
    pcx = rng() % 10 == 0 ? (int)(rng() % 2) * 15 : rnd(1, 14);
    pcz = rng() % 10 == 0 ? (int)(rng() % 2) * 15 : rnd(1, 14);
    for (i = 0; i < TS_W * TS_H; i++)
        s.tile[i] = gen_tile(0);
    s.tile[pcx + pcz * TS_W] = gen_tile(1);
    c.p[0] = (s16)(((s.orgx + pcx) << 9) - 0x8000 + rnd(0, 511));
    c.p[1] = (s16)rnd(-100, 100);
    c.p[2] = (s16)(((s.orgz + pcz) << 9) - 0x8000 + rnd(0, 511));
    for (r = 1; r <= TS_MAXREC; r++) {
        TsRec *t = &s.rec[r];

        t->org[0] = (u16)(c.p[0] + rnd(-10, 10));
        t->org[1] = (u16)rnd(-300, 300);
        t->org[2] = (u16)(c.p[2] + rnd(-10, 10));
        t->flags = (u16)((rng() & 0xF000) | (rng() % 2 ? 0 : (u32)rnd(1, 0xFFF)));
        t->hi = (u8)rng();
        gen_list(&t->l4);
        gen_list(&t->l8);
    }
    set_table(&s);
    c.arg2 = rnd(-2, 2);
    c.arg3 = arg3s[rng() % 6];
    c.use_vec = rng() % 10 < 4;
    c.src = rng() % 5 == 0 ? 2 : 0;
    if (c.use_vec) {
        s32 ox = rnd(-12, 12), oy = rnd(-12, 12);

        g_vec.x = (s32)(((u32)(rnd(-12, 12) & 0xFFFF) << 16) | (u32)(ox & 0xFFFF));
        g_vec.y = (s32)(((u32)(rnd(-12, 12) & 0xFFFF) << 16) | (u32)(oy & 0xFFFF));
        g_vec.z = (s32)(((u32)(rnd(-30, 30) & 0xFFFF) << 16) | (u32)(rnd(-30, 30) & 0xFFFF));
    }
    fill_scratch();
    ts_write(&s);
    snprintf(what, sizeof(what), "random case %u", ct.n_cases);
    run_one(&c, what, put_args(&c), NO_WANT, with_flaws);
}

/* two literal scenes. The point is in the cell (5, 5), whose tile is 1: one record, one box (+-40 around the point) of two parts, A (y -50 .. 60) and B (y 20 .. 200), both of the type 0 (the
 * ramp-free default shape, the box test 0) and unmasked; the probe height s16[0xC2] is 100 and the vector NULL (s16[0x12E] = 0). arg2 >= 0: the floor is min(100, best): in the first pass
 * (cells' only record) A fails (floor 100 is not below its top 60) and B passes (100 < 200), best = 20; the pass is repeated since best changed, and now the floor is 20, below A's top 60, so best
 * = -50; the third pass changes nothing: -50. arg2 < 0: the comparison is against 100 alone, A fails for good (100 is not below 60) and B passes: 20. */
static void run_literal(int arg2, int want, int with_flaws) {
    static TsScene s;
    static Call c;
    TsBox *x;
    char what[48];
    int i;

    memset(&s, 0, sizeof(s));
    s.orgx = ORG;
    s.orgz = ORG;
    s.tile[5 + 5 * TS_W] = 1;
    c.p[0] = (s16)(((ORG + 5) << 9) - 0x8000 + 100);
    c.p[1] = 100;
    c.p[2] = (s16)(((ORG + 5) << 9) - 0x8000 + 100);
    s.rec[1].org[0] = (u16)c.p[0];
    s.rec[1].org[1] = 0;
    s.rec[1].org[2] = (u16)c.p[2];
    s.rec[1].flags = 0x1000; /* the low 12 bits are zero: the chain's word at +8 */
    s.rec[1].l8.nbox = 1;
    x = &s.rec[1].l8.box[0];
    x->x0 = (u16)-40;
    x->x1 = 40;
    x->z0 = (u16)-40;
    x->z1 = 40;
    x->cnt = 2;
    for (i = 0; i < TS_MAXPART; i++) {
        x->part[i].type = 0;
        x->part[i].param = 0;
        x->part[i].y0 = (u16)(i == 0 ? -50 : 20);
        x->part[i].y1 = (u16)(i == 0 ? 60 : 200);
    }
    set_table(&s);
    c.arg2 = arg2;
    c.arg3 = 0;
    c.use_vec = 0;
    c.src = 0;
    fill_scratch();
    ts_write(&s);
    snprintf(what, sizeof(what), "literal scene, arg2 %d", arg2);
    run_one(&c, what, put_args(&c), want, with_flaws);
}

/* the entry copy with the grid width 0 (no cell is listed): the result is 0x7FFF, the point at 0xC0 is the 8 bytes as read before the call, the three words at 0x124 are cleared */
static void run_overlap(const char *what, u8 *pos, int on_scratch) {
    u8 before[PRE_LEN], want[PRE_LEN], posb[8];
    u32 k;
    s32 ret;
    int ok;

    for (k = 0; k < PRE_LEN; k++)
        g_scratch[k] = (u8)(((k * 5u + 0x13u) | 1u));
    g_scratch[0x44] = 0; /* the grid width: no cell is listed */
    g_scratch[0x45] = 0;
    if (!on_scratch)
        for (k = 0; k < 8; k++)
            pos[k] = (u8)(0xA0u + k);
    memcpy(before, g_scratch, PRE_LEN);
    memcpy(posb, pos, 8); /* the eight bytes as the asm loads them */
    memcpy(want, before, PRE_LEN);
    memcpy(want + 0xC0, posb, 8);
    memset(want + 0x124, 0, 12);

    ret = Map_probe_floor(pos, NULL, 0, 0);

    ok = ret == 0x7FFF && memcmp(g_scratch, want, PRE_LEN) == 0;
    if (!ok) {
        fprintf(stderr, "Map_probe_floor(%s): ret 0x%X\n", what, (unsigned)ret);
        for (k = 0; k < PRE_LEN; k++)
            if (g_scratch[k] != want[k]) {
                fprintf(stderr, "  scratch byte 0x%X: got 0x%02X want 0x%02X\n", (unsigned)k, g_scratch[k], want[k]);
                break;
            }
    }
    FT_CHECK(ok);
}

void functest_Map_probe_floor(void) {
    static FmImg saved;
    u32 o;
    int i, f;

    pc_r4_install(&r4_t);
    fm_save(&saved);
    for (o = 0xBCu; o <= 0xC0u; o++)
        run_overlap("pos on the scratchpad", g_scratch + o, 1);
    run_overlap("pos in ps1ram", ps1ram + POS_RAM, 0);
    fm_load(&saved);

    fm_pattern();
    fm_save(&im_base);
    run_literal(0, -50, 1);
    fm_load(&im_base);
    run_literal(-1, 20, 1);
    fm_load(&im_base);
    for (i = 0; i < 700; i++) {
        run_random(i < 500);
        fm_load(&im_base);
    }
    FT_CHECK(n_untouched == n_checked);
    FT_CHECK(n_far > 0 && n_far_ok == n_far);
    FT_CHECK(ct.n_multicell > 100 && ct.n_multipart > 100);
    FT_CHECK(ct.n_neg_hits > 50 && ct.n_acc > 200 && ct.n_rej > 200 && ct.n_skip > 20);
    FT_CHECK(ct.n_masked > 50 && ct.n_eval > 200 && ct.n_lowered > 100);
    FT_CHECK(ct.n_later > 10 && ct.n_passes2 > 100);
    FT_CHECK(ct.n_a2pos > 100 && ct.n_a2neg > 100 && ct.n_src2 > 50 && ct.n_vec > 100);
    FT_CHECK(ct.n_ret_unchanged > 30 && ct.n_ret_changed > 100);
    for (f = F_NONE + 1; f < F_NFLAW; f++) {
        if (rej[f] < 3)
            fprintf(stderr, "Map_probe_floor: the flawed model %d was rejected only %u times in %u runs\n", f, rej[f], flawruns[f]);
        FT_CHECK(rej[f] >= 3);
    }
    printf("Map_probe_floor: 2 literal scenes + %u random cases; multi-cell %u, multi-part %u, skipped boxes %u, masked parts %u, later-pass lowerings %u; flawed models rejected:", ct.n_cases,
           ct.n_multicell, ct.n_multipart, ct.n_skip, ct.n_masked, ct.n_later);
    for (f = F_NONE + 1; f < F_NFLAW; f++)
        printf(" %u/%u", rej[f], flawruns[f]);
    printf("\n");
    fm_load(&saved);
    pc_r4_install(NULL);
}
