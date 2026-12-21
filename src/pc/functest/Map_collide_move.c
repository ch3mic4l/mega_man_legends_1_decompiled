/* DATA-OK: test fixtures, not game data. The hex literals are hand-derived grid cells, tile bits, scratchpad offsets and expected values of the truth table. */
/* Equivalence test of the FUNCTIONAL `Map_collide_move` (src/main/collide_moji_hud.c): the collision move of an actor. Stage rung of `build/pc/fncov/default.json`
 * (the stop at pass 7339 after Contact_move_actor's callers). Its callees Map_cells_around_point, Map_tile_by_index, Map_cell_index and Map_part_collide (with its own callees) run for real;
 * the box tests of the table Map_box_tests are the real Map_clip_box behind recording wrappers (indices 0 and 1). The expectation comes from the original asm, read instruction by
 * instruction (Map_collide_move.s of the matching build's split); S is the scratchpad:
 *
 *   - S+0xFF = 0; the 8 bytes at `dst` go to S+0xC8, the 8 bytes at `pos` to S+0xC0 (halfwords x y z pad: the working position), S+0xF6 = low byte of `mode`; the
 *     halfwords S+0x100..S+0x116 are cleared; S+0xD8 = x - dst.x, S+0xDA = y - dst.y, S+0xDC = z - dst.z of the working position (16-bit);
 *     n = Map_cells_around_point(S+0xC0, 0): the list of cells at S+0x118 (its own test, Map_cells_around_point.c);
 *   - a pass, while n != 0, visits the listed cells from the last to the first. At each: S+0xD0/0xD2/0xD4 = the working x/y/z minus the target's (16-bit), the
 *     tile t = Map_tile_by_index(cell) (a signed halfword);
 *       t <= 0: `moved` = 0; when the cell is the one Map_cell_index names for the working position (its x and z, relative to the bytes S+0x40/0x41, inside the
 *       halfwords S+0x44/0x46): top = -((t & 0x1F00) >> 1), lim = top - 1 - (signed halfword S+0x12E); the halfword S+0xC2 (y) above lim: S+0x106, 0x108,
 *       0x10A = 0, S+0xC2 = lim, moved = 1, S+0xF6 = 0 when the halfword S+0xD2 is positive, the pass ends; else when t & 0x6000: lim = top - ((t & 0x6000) >> 13) * 0x180
 *       + 1 - (signed halfword S+0x12C), y below it: the same stores (no S+0xF6), moved = 1, the pass ends;
 *       t > 0: the record t of the 12-byte table at S+0x4C (halfwords org x y z at +0, +2, +4, +6 the list selector, the word +8 masked with 0xFFFFFF and given the
 *       KSEG0 base addresses a chain block whose word at +4 (selector & 0xFFF nonzero) or +8 is the box list). A list whose first entry has zero at +8 is empty
 *       (moved is left as it is). A box entry (0x10 bytes: x0 x1 z0 z1, the part list at +8, the sub-part count at +0xC) is tested with the FIRST part's halfword
 *       type at +4: type >= 0x100 sets moved = 0 and goes on; else the box (org x + x0, org x + x1, org z + z0, org z + z1, 16-bit) and the type go to the code
 *       address Map_box_tests[(type & 0xF0) >> 4]; a zero result sets moved = 0; else each of the `cnt` sub-parts (8-byte parts from that one on): skipped when
 *       bit 15 of its parameter (the halfword at +6) is set and bit 15 of `flag` is clear (the test is (param & (flag ^ 0x8000)) & 0x8000); else
 *       Map_part_collide(box with box[4] = org y + y0, box[5] = org y + y1, the sub-part's type halfword, the test's result), nonzero ends the pass AND the cell
 *       walk and goes to the adjustment. The list continues at the next entry (+0x10) until one has zero at +8;
 *   - after a pass with moved != 0 (or at once from the BDC8 exit): the halfwords x = S+0xC0 + S+0x106; S+0x100/0x102/0x104/0x10C/0x10E/0x110 are saved and
 *     cleared, S+0xC0 = x, S+0xC4 += S+0x10A, S+0xC2 += S+0x108, S+0x106/0x108/0x10A = the saved S+0x100/0x102/0x104, S+0x112/0x114/0x116 = the saved
 *     S+0x10C/0x10E/0x110; the ninth such adjustment returns 0x80000000; else the passes start again with the same list. A pass ending with moved == 0
 *     (and a call with n == 0) goes to the result: dx, dz, dy = `pos`.x/z/y minus the working x/z/y (32-bit signed): 0 when all are 0, else the dominant axis
 *     (|dz| < |dx|: |dy| < |dx| ? (dx > 0 ? 1 : 2) : (dy > 0 ? 5 : 6); else |dy| < |dz| ? (dz > 0 ? 3 : 4) : (dy > 0 ? 5 : 6)), OR 0x100/0x200 for dx > 0/< 0,
 *     0x400/0x800 for dz, 0x1000/0x2000 for dy.
 *
 * Map_part_collide (9,532 bytes, FUNCTIONAL C with its own test Map_part_collide.c) is the production callee here: a box test's nonzero answer hands every sub-part that is not skipped
 * to it (the box words, box[4] = org y + that sub-part's y0, box[5] = org y + its y1, the sub-part's type halfword, the test's result), and its result is `moved`. The box tests of
 * the table are the real Map_clip_box behind recording wrappers (indices 0 and 1: the game has it at both) and a trap (2..7: the game has Map_clip_wall_right_top, E750 and the FUNCTIONAL
 * callees Map_clip_wall_right_bottom, ECD0, EF90, F150 there; the scenes do not exercise indices 4..7: the first sub-part's type nibble, which picks the test, is 0 or 1; `bt_trap` counts and
 * returns 0, so a wrong index shows as a failed check, not as a call to address 0; the real table is in Contact_move_actor.c). The later sub-parts of a box carry any type, so BDC8's
 * whole jump table is reachable.
 * Covered: BDC8's arguments, its nonzero result (the walk goes to the adjustment at once), the adjustment's additions of S+0x106/0x108/0x10A and the shifts S+0x100.. -> S+0x106.. and
 * S+0x10C.. -> S+0x112.. of nonzero corrections (the rows below and the sweeps; deleting an addition or a shift from the C fails the test, with one exception: the S+0x10E -> S+0x114
 * shift survives its deletion, because the walk clears S+0x10E at entry and no reachable callee writes it, so the shifted value is always 0 either way: an unreachable, equivalent
 * survivor), and the result's x and z axes (through
 * F44C's x and z moves). The asm model of the walk calls BDC8 through the independent asm model of its own test (bdmodel.h) on the scratchpad image the walk has at that point.
 * Two literal rows give a result with two axes (x then z: 0x501, y then x: 0x1101, each over three passes with one F44C probe per pass); the other combinations (ties between the
 * probes, mixed signs, the remaining BDC8 bodies) are checked against the model in the sweeps only: with the production callee a position change is whatever BDC8 and its callees do,
 * so there is no scripted position to hand-write them from (the earlier test had a stand-in for BDC8 that moved the position by any amount).
 *
 * Two independent expectations: (1) the truth table `fixtures` below (predetermined rows: literal positions, tiles, boxes and every expected
 * result and scratchpad halfword, written from the description above, not from the model or the C), run first; (2) `model()`, the asm's walk over the bytes in
 * `ps1ram` and the scratchpad, which runs on the same snapshotted input for every fixture row (model == literal row == C is asserted on the result and on the
 * whole scratchpad window 0x30..0x13F) and for every random case (model == C; also the recorded box-test calls: index, the four box coordinates, the type).
 * The random cases (seeded generator): grids at 61..63 and, in the wide mode, anywhere in the 16-bit range, tiles 0 / negative with every bit pattern /
 * positive, 12C/12E offsets small and large (the ping-pong between ceiling and floor that ends in 0x80000000), the 124..12A box offsets, `mode`, `flag`, the
 * four selector variants, box lists with 0..3 boxes around the position, parts with type nibbles 0 and 1 and types >= 0x100, 1..4 sub-parts with y ranges around the position and every BDC8 type. Named paths are
 * counted and asserted to have happened. The scene and the arguments are only read (checked).
 * Hand mutations of the C under test that this test fails are listed in the commit that added it. */
#pragma GCC diagnostic ignored "-Woverride-init"
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wunused-label"
#pragma GCC diagnostic ignored "-Wunused-variable"
#include "functest.h"
#include "trigscene.h"

#include "psyq/libgpu.h"
#include "psyq/libgte.h"
#include "r4.h"

#include <limits.h>
#include <setjmp.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>

#include "actorhit.h"
#include "bdmodel.h"

s32 Map_collide_move(SVECTOR *pos, SVECTOR *dst, s32 mode, u32 flag);
s32 Map_clip_box(s16 *box, s32 unused_type);

#define SP_LO 0x30u
#define SP_LEN 0x110u /* the window 0x30..0x13F compared */
#define ARGS 0x00123000u
#define LOGMAX 512
#define ORG 62 /* the grid's origin cell (x and z) of the fixtures */

typedef struct {
    s16 box[4];
    s32 type;
    int idx; /* which table entry answered: 0 or 1 (Map_clip_box) */
} Call;

static Call spy_log[LOGMAX];
static int spy_n, spy_trap;

static void sp_w16(u32 off, s16 v) {
    memcpy(g_scratch + off, &v, 2);
}
static void spy_add(int idx, const s16 *box, s32 type) {
    if (spy_n < LOGMAX) {
        memcpy(spy_log[spy_n].box, box, 8);
        spy_log[spy_n].type = type;
        spy_log[spy_n].idx = idx;
    }
    spy_n++;
}

static s32 bt0(s16 *box, s32 type) {
    spy_add(0, box, type);
    return Map_clip_box(box, type);
}
static s32 bt1(s16 *box, s32 type) {
    spy_add(1, box, type);
    return Map_clip_box(box, type);
}
static s32 bt_trap(s16 *box, s32 type) {
    (void)box;
    (void)type;
    spy_trap++;
    return 0;
}

static const Ps1FnEntry r4_e[] = {
    {PS1_KSEG0_BASE + 0x4E304u, (void (*)(void))bt0},
    {PS1_KSEG0_BASE + 0x4E490u, (void (*)(void))bt1},
    {PS1_KSEG0_BASE + 0x4EA10u, (void (*)(void))bt_trap},
};
static const char *const r4_n[] = {"bt0", "bt1", "bt_trap"};
static const Ps1FnTable r4_t = {r4_e, r4_n, 3, NULL, 0};

static void set_table(TsScene *s) {
    int i;

    s->table[0] = PS1_FN_ADDR(bt0);
    s->table[1] = PS1_FN_ADDR(bt1);
    for (i = 2; i < 8; i++)
        s->table[i] = PS1_FN_ADDR(bt_trap);
}

typedef struct {
    s16 pos[4], dst[4];
    s32 mode;
    u32 flag;
} Args;

static u32 rng_state = 0x4B6ACu;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}
static s32 rnd(s32 lo, s32 hi) {
    return lo + (s32)(rng() % (u32)(hi - lo + 1));
}

static s32 floordiv(s32 a, s32 b) {
    s32 q = a / b;

    return (a % b != 0 && ((a < 0) != (b < 0))) ? q - 1 : q;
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
static void wr16(u8 *p, u32 off, u32 v) {
    u16 h = (u16)v;

    memcpy(p + off, &h, 2);
}
static u8 *at(u32 ps1) {
    return ps1ram + (ps1 & PS1_RAM_MASK);
}

/* the cells of the 2 x 2 block, as Map_cells_around_point lists them (the model of Map_trigger_lookup.c's test, from the scene's own tile table) */
static int model_cells(const TsScene *s, s16 vx, s16 vz, s16 *list) {
    int ox = ((u16)vx & 0x1FF) >= 0x101 ? 0x8200 : 0x7E00;
    int oz = ((u16)vz & 0x1FF) >= 0x101 ? 0x8200 : 0x7E00;
    int offx[4], offz[4], k, n = 0;

    offx[0] = 0x8000;
    offx[1] = ox;
    offx[2] = 0x8000;
    offx[3] = ox;
    offz[0] = 0x8000;
    offz[1] = 0x8000;
    offz[2] = oz;
    offz[3] = oz;
    for (k = 0; k < 4; k++) {
        int c = floordiv(vx + offx[k], 512) - s->orgx;
        int r, cell, tile, dup = 0, j;

        if (c < 0 || c >= TS_W)
            return n;
        r = floordiv(vz + offz[k], 512) - s->orgz;
        if (r < 0 || r >= TS_H)
            return n;
        cell = c + r * TS_W;
        tile = s->tile[cell];
        if (tile != 0) {
            for (j = 0; j < n && tile > 0; j++)
                if (s->tile[list[j]] == tile)
                    dup = 1;
            if (!dup)
                list[n++] = (s16)cell;
        }
    }
    return n;
}

typedef struct {
    s32 ret;
    u8 sc[0x200]; /* the scratchpad image, indexed by the scratchpad offset */
    Call log[LOGMAX];
    int nlog;
    int trap;
    int dtrap; /* BDC8's model reached a division trap (the asm's break): the case is skipped */
    int passes; /* adjustments done */
    int cl_ceil, cl_floor, f6_reset, e304_in, e304_out, big, empty, mism, masked;
    int bd_calls, bd_nz, add106, add108, add10a, shifta, shiftb;
} Exp;

/* the cell Map_cell_index names for the working position in the image */
static s32 m_bec(const u8 *sc) {
    u32 x = (u32)(((s32)rd16s(sc + 0xC0) + 0x8000) >> 9) - sc[0x40];
    u32 z;

    if (x < rd16u(sc + 0x44)) {
        z = (u32)(((s32)rd16s(sc + 0xC4) + 0x8000) >> 9) - sc[0x41];
        if (z < rd16u(sc + 0x46))
            return (s32)(x + z * rd16u(sc + 0x44));
    }
    return 0;
}

/* the box test at table index idx (the code addresses are PS1 ones: only the three the scenes use) */
static s32 m_bt(Exp *e, int idx, u16 *box, s32 type) {
    u8 *sc = e->sc;
    Call *c;

    if (e->nlog < LOGMAX) {
        c = &e->log[e->nlog];
        c->box[0] = (s16)box[0];
        c->box[1] = (s16)box[1];
        c->box[2] = (s16)box[2];
        c->box[3] = (s16)box[3];
        c->type = type;
        c->idx = idx;
    }
    e->nlog++;
    if (idx <= 1) {
        s16 x0 = (s16)(box[0] - rd16u(sc + 0x126)), x1 = (s16)(box[1] - rd16u(sc + 0x124));
        s16 y0 = (s16)(box[2] - rd16u(sc + 0x12A)), y1 = (s16)(box[3] - rd16u(sc + 0x128));
        s32 px = rd16s(sc + 0xC0), pz = rd16s(sc + 0xC4);

        box[0] = (u16)x0; /* the real function subtracts in place: BDC8 gets the shifted box */
        box[1] = (u16)x1;
        box[2] = (u16)y0;
        box[3] = (u16)y1;
        if (!(x0 < px && px < x1 && y0 < pz && pz < y1)) {
            e->e304_out++;
            return 0;
        }
        e->e304_in++;
        wr16(sc, 0xF0, (u16)x0);
        wr16(sc, 0xF8, (u16)x1);
        wr16(sc, 0xF4, (u16)y0);
        wr16(sc, 0xFC, (u16)y1);
        return 1; /* the real result is 1..4: only zero / nonzero matters to the caller */
    }
    e->trap++;
    return 0;
}

static unsigned bd_type_hits[256];

/* the control of the model-phase trap check (trap_control): while it is set, Map_part_collide's model raises SIGFPE, the asm's `break 7`, as a callee's division regression would */
static int ctl_raise;

/* Map_part_collide on its asm model (bdmodel.h): the image is the box words and the scratchpad window the walk has now; the callees run for real on the real scratchpad, the part of the
 * window below the model's own image (0x30..0xAF) comes back from there, the rest from the image */
static s32 m_bdc8(Exp *e, const u16 *box, u32 type, int *trap) {
    u8 img[BD_LEN];
    u32 i;
    s32 r;

    if (ctl_raise)
        raise(SIGFPE);
    for (i = 0; i < BD_AREA_LEN; i++)
        img[i] = (u8)(0xA0 | ((i * 5) & 0xF));
    for (i = 0; i < 6; i++)
        bd_w16(img, BD_BOX + 2u * i, box[i]);
    memcpy(img + BD_AREA_LEN, e->sc + BD_SP_LO, BD_SP_LEN);
    memcpy(g_scratch + SP_LO, e->sc + SP_LO, SP_LEN);
    r = bd_model(img, type, trap);
    if (*trap)
        return 0;
    memcpy(e->sc + BD_SP_LO, img + BD_AREA_LEN, BD_SP_LEN);
    memcpy(e->sc + SP_LO, g_scratch + SP_LO, BD_SP_LO - SP_LO);
    e->bd_calls++;
    e->bd_nz += r != 0;
    bd_type_hits[type & 0xFF]++;
    return r;
}

/* the asm's walk (see the description at the top); e->sc holds the scratchpad image on entry and the result on return */
static void model(const Args *a, Exp *e) {
    u8 *sc = e->sc;
    TsScene dummy;
    s16 list[4];
    s32 n, k, pass = 0, moved = 0, i, dx, dy, dz, adx, ady, adz, r;
    u16 notflag = (u16)(a->flag ^ 0x8000);

    sc[0xFF] = 0;
    memcpy(sc + 0xC8, a->dst, 8);
    memcpy(sc + 0xC0, a->pos, 8);
    sc[0xF6] = (u8)a->mode;
    for (i = 0x100; i <= 0x116; i += 2)
        wr16(sc, (u32)i, 0);
    wr16(sc, 0xD8, rd16u(sc + 0xC0) - rd16u(sc + 0xC8));
    wr16(sc, 0xDA, rd16u(sc + 0xC2) - rd16u(sc + 0xCA));
    wr16(sc, 0xDC, rd16u(sc + 0xC4) - rd16u(sc + 0xCC));
    memset(&dummy, 0, sizeof(dummy));
    dummy.orgx = sc[0x40];
    dummy.orgz = sc[0x41];
    for (i = 0; i < TS_W * TS_H; i++)
        dummy.tile[i] = (s16)rd16s(at(rd32(sc + 0x48)) + 2 * i);
    n = model_cells(&dummy, (s16)rd16s(sc + 0xC0), (s16)rd16s(sc + 0xC4), list);
    for (i = 0; i < n; i++)
        wr16(sc, 0x118 + 2u * (u32)i, (u16)list[i]);
    for (;;) {
        for (k = n; k-- > 0;) {
            s32 cell, tile;

            wr16(sc, 0xD0, rd16u(sc + 0xC0) - rd16u(sc + 0xC8));
            wr16(sc, 0xD2, rd16u(sc + 0xC2) - rd16u(sc + 0xCA));
            wr16(sc, 0xD4, rd16u(sc + 0xC4) - rd16u(sc + 0xCC));
            cell = rd16s(sc + 0x118 + 2 * k);
            tile = rd16s(at(rd32(sc + 0x48)) + 2 * cell);
            if (tile <= 0) {
                moved = 0;
                if (cell == m_bec(sc)) {
                    s32 top = -((tile & 0x1F00) >> 1);
                    s32 lim = top - 1 - rd16s(sc + 0x12E);
                    s32 y = rd16s(sc + 0xC2);

                    if (lim < y) {
                        wr16(sc, 0x106, 0);
                        wr16(sc, 0x108, 0);
                        wr16(sc, 0x10A, 0);
                        wr16(sc, 0xC2, (u32)lim);
                        moved = 1;
                        e->cl_ceil++;
                        if (rd16s(sc + 0xD2) > 0) {
                            sc[0xF6] = 0;
                            e->f6_reset++;
                        }
                        break;
                    }
                    if (tile & 0x6000) {
                        lim = top - ((tile & 0x6000) >> 13) * 0x180 + 1 - rd16s(sc + 0x12C);
                        if (y < lim) {
                            wr16(sc, 0x106, 0);
                            wr16(sc, 0x108, 0);
                            wr16(sc, 0x10A, 0);
                            wr16(sc, 0xC2, (u32)lim);
                            moved = 1;
                            e->cl_floor++;
                            break;
                        }
                    }
                } else {
                    e->mism++;
                }
            } else {
                const u8 *rec = at(rd32(sc + 0x4C) + 12u * (u32)tile);
                const u8 *ch = at((rd32(rec + 8) & PSX_TAG_ADDR_MASK) | PS1_KSEG0_BASE);
                const u8 *ent = at((rd16u(rec + 6) & 0xFFF) ? rd32(ch + 4) : rd32(ch + 8));
                u16 org0 = (u16)rd16u(rec + 0), org1 = (u16)rd16u(rec + 2), org2 = (u16)rd16u(rec + 4);

                if (rd32(ent + 8) == 0) {
                    e->empty++;
                } else {
                    do {
                        const u8 *part = at(rd32(ent + 8));
                        u16 type = (u16)rd16u(part + 4);
                        u16 box[4];

                        box[0] = (u16)(org0 + rd16u(ent + 0));
                        box[1] = (u16)(org0 + rd16u(ent + 2));
                        box[2] = (u16)(org2 + rd16u(ent + 4));
                        box[3] = (u16)(org2 + rd16u(ent + 6));
                        if (type >= 0x100) {
                            moved = 0;
                            e->big++;
                        } else {
                            s32 res = m_bt(e, (type & 0xF0) >> 4, box, type);

                            if (res == 0) {
                                moved = 0;
                            } else {
                                u32 cnt = rd32(ent + 0xC);
                                const u8 *q = part + 4;
                                const u8 *p = part;

                                do {
                                    if (!((rd16u(q + 2) & notflag) & 0x8000)) {
                                        u16 bx[6];
                                        int bt = 0;

                                        memcpy(bx, box, 8);
                                        bx[4] = (u16)(org1 + rd16u(p + 0));
                                        bx[5] = (u16)(org1 + rd16u(q - 2));
                                        moved = m_bdc8(e, bx, rd16u(q), &bt);
                                        if (bt) {
                                            e->dtrap++;
                                            return;
                                        }
                                        if (moved != 0)
                                            goto adjust;
                                    } else {
                                        e->masked++;
                                    }
                                    q += 8;
                                    p += 8;
                                } while (--cnt != 0);
                            }
                        }
                        ent += 0x10;
                    } while (rd32(ent + 8) != 0);
                }
            }
        }
        if (moved == 0)
            break;
    adjust : {
            u16 w100 = (u16)rd16u(sc + 0x100), w102 = (u16)rd16u(sc + 0x102), w104 = (u16)rd16u(sc + 0x104);
            u16 w10c = (u16)rd16u(sc + 0x10C), w10e = (u16)rd16u(sc + 0x10E), w110 = (u16)rd16u(sc + 0x110);
            u16 x = (u16)(rd16u(sc + 0xC0) + rd16u(sc + 0x106));

            e->add106 += rd16u(sc + 0x106) != 0;
            e->add108 += rd16u(sc + 0x108) != 0;
            e->add10a += rd16u(sc + 0x10A) != 0;
            e->shifta += (w100 | w102 | w104) != 0;
            e->shiftb += (w10c | w10e | w110) != 0;

            wr16(sc, 0x100, 0);
            wr16(sc, 0x102, 0);
            wr16(sc, 0x104, 0);
            wr16(sc, 0x10C, 0);
            wr16(sc, 0x10E, 0);
            wr16(sc, 0x110, 0);
            wr16(sc, 0xC0, x);
            wr16(sc, 0xC4, rd16u(sc + 0xC4) + rd16u(sc + 0x10A));
            wr16(sc, 0xC2, rd16u(sc + 0xC2) + rd16u(sc + 0x108));
            wr16(sc, 0x106, w100);
            wr16(sc, 0x108, w102);
            wr16(sc, 0x10A, w104);
            wr16(sc, 0x112, w10c);
            wr16(sc, 0x114, w10e);
            wr16(sc, 0x116, w110);
        }
        e->passes++;
        if (pass++ >= 8) {
            e->ret = INT_MIN;
            return;
        }
    }
    dx = (s32)a->pos[0] - rd16s(sc + 0xC0);
    dz = (s32)a->pos[2] - rd16s(sc + 0xC4);
    dy = (s32)a->pos[1] - rd16s(sc + 0xC2);
    if (dx == 0 && dz == 0 && dy == 0) {
        e->ret = 0;
        return;
    }
    adx = dx < 0 ? -dx : dx;
    adz = dz < 0 ? -dz : dz;
    ady = dy < 0 ? -dy : dy;
    if (adz < adx)
        r = ady < adx ? (dx > 0 ? 1 : 2) : (dy > 0 ? 5 : 6);
    else
        r = ady < adz ? (dz > 0 ? 3 : 4) : (dy > 0 ? 5 : 6);
    if (dx != 0)
        r |= dx > 0 ? 0x100 : 0x200;
    if (dz != 0)
        r |= dz > 0 ? 0x400 : 0x800;
    if (dy != 0)
        r |= dy > 0 ? 0x1000 : 0x2000;
    e->ret = r;
}

/* ---- the truth table ---- */
typedef struct {
    u16 a, v;
    u8 w;
} Patch;
typedef struct {
    s16 y0, y1;
    u16 type, param;
} FxPart;
typedef struct {
    u16 x0, x1, z0, z1;
    int cnt;
    FxPart part[2];
} FxBox;
typedef struct {
    u16 org[3];
    u16 flags; /* the selector (+6): & 0xFFF nonzero chooses the chain's word +4, else +8 */
    int nbox;
    FxBox box[3];
    int decoy; /* the other list holds one box around the origin whose first part is type 7 (called only if the wrong list is chosen) */
} FxRec;
typedef struct {
    const char *name;
    s16 pos[4], dst[4];
    s32 mode;
    u32 flag;
    s16 w12c, w12e;
    s16 off[4]; /* the halfwords 0x124, 0x126, 0x128, 0x12A the box test subtracts */
    s16 tile[4]; /* the cells 34, 33, 18, 17 (the block around x = z = 0 of a grid origin at ORG) */
    FxRec rec[4]; /* the records 1..4 */
    /* expected */
    s32 ret;
    s16 c[3];   /* the final working x, y, z */
    s16 dd[3];  /* S+0xD8, 0xDA, 0xDC: the starting position minus the target */
    int dvis;   /* the cells were visited: S+0xD0, 0xD2, 0xD4 hold d[] (the last visit's) */
    s16 d[3];
    int f6reset; /* S+0xF6 is 0, else the low byte of mode */
    int n;
    s16 list[4];
    int fw; /* the real box test stored its four edges: S+0xF0, 0xF4, 0xF8, 0xFC = f[] */
    s16 f[4];
    s16 w[12]; /* S+0x100, 0x102, ... 0x116 */
    Patch pk[8]; /* further changes to the initial image: the scratchpad offset, the value, the width (2 or 1) */
    int ncall;
    Call call[16];
} Fx;

#define NOREC {{0}}
#define B6C0 {{-5, 5, -5, 5}, 0x00, 0}
#define B6C1 {{-5, 5, -5, 5}, 0x01, 0}
#define B6C2 {{-5, 5, -5, 5}, 0x02, 0}
#define B6A6 {{-5, 5, -8, 8}, 0x02, 0}
#define B6B6 {{-10, 10, -10, 10}, 0x00, 0}
#define B6A7 {{-8, 8, -5, 5}, 0x02, 0}
#define B6B7 B6B6
#define B6A8 {{-5, 5, -5, 5}, 0x01, 0}
#define B6B8 B6B6
#define BOX5 {-5, 5, -5, 5, 1, {{-5, 5, 0x0005, 0x8000}}}

static const Fx fixtures[] = {
    {.name = "no cell holds anything (n = 0)", .pos = {0, 0x40, 0, 0x1234}, .dst = {0, 0x20, 0, 0x5678}, .mode = 0x55, .w12c = 0x10, .w12e = 0x10,
     .ret = 0, .c = {0, 0x40, 0}, .dd = {0, 0x20, 0}},
    {.name = "mode keeps its low byte", .pos = {0, 0x40, 0, 0x1234}, .dst = {0, 0x20, 0, 0x5678}, .mode = 0x1AB, .w12c = 0x10, .w12e = 0x10,
     .ret = 0, .c = {0, 0x40, 0}, .dd = {0, 0x20, 0}},
    {.name = "ceiling clamp, y above lim, S+0xD2 positive: F6 reset, ret y-axis", .pos = {0, 0x40, 0, 0x1234}, .dst = {0, 0x20, 0, 0x5678}, .mode = 0x55,
     .w12c = 0x10, .w12e = 0x10, .tile = {(s16)0x8300},
     .ret = 0x1005, .c = {0, -0x191, 0}, .dd = {0, 0x20, 0}, .dvis = 1, .d = {0, -0x1B1, 0}, .f6reset = 1, .n = 1, .list = {34}},
    {.name = "ceiling clamp, S+0xD2 not positive: F6 kept", .pos = {0, 0x40, 0, 0x1234}, .dst = {0, 0x80, 0, 0x5678}, .mode = 0x55, .w12c = 0x10, .w12e = 0x10,
     .tile = {(s16)0x8300},
     .ret = 0x1005, .c = {0, -0x191, 0}, .dd = {0, -0x40, 0}, .dvis = 1, .d = {0, -0x211, 0}, .n = 1, .list = {34}},
    {.name = "ceiling: y == lim does not clamp", .pos = {0, -0x191, 0, 0x1234}, .dst = {0, 0x20, 0, 0x5678}, .mode = 0x55, .w12c = 0x10, .w12e = 0x10,
     .tile = {(s16)0x8300},
     .ret = 0, .c = {0, -0x191, 0}, .dd = {0, -0x1B1, 0}, .dvis = 1, .d = {0, -0x1B1, 0}, .n = 1, .list = {34}},
    {.name = "ceiling: y == lim + 1 clamps by one (ret 0x1005)", .pos = {0, -0x190, 0, 0x1234}, .dst = {0, 0x20, 0, 0x5678}, .mode = 0x55, .w12c = 0x10,
     .w12e = 0x10, .tile = {(s16)0x8300},
     .ret = 0x1005, .c = {0, -0x191, 0}, .dd = {0, -0x1B0, 0}, .dvis = 1, .d = {0, -0x1B1, 0}, .n = 1, .list = {34}},
    {.name = "ceiling: the 12E offset moves lim (12E = 0: lim -0x181)", .pos = {0, 0x40, 0, 0x1234}, .dst = {0, 0x20, 0, 0x5678}, .mode = 0x55, .w12c = 0x10,
     .w12e = 0, .tile = {(s16)0x8300},
     .ret = 0x1005, .c = {0, -0x181, 0}, .dd = {0, 0x20, 0}, .dvis = 1, .d = {0, -0x1A1, 0}, .f6reset = 1, .n = 1, .list = {34}},
    {.name = "floor raise: y below lim2 (tile 0xC100, 12C = 0x10)", .pos = {0, -0x400, 0, 0x1234}, .dst = {0, -0x3F0, 0, 0x5678}, .mode = 0x55, .w12c = 0x10,
     .w12e = 0x10, .tile = {(s16)0xC100},
     .ret = 0x2006, .c = {0, -0x38F, 0}, .dd = {0, -0x10, 0}, .dvis = 1, .d = {0, 0x61, 0}, .n = 1, .list = {34}},
    {.name = "floor: y == lim2 does not clamp", .pos = {0, -0x38F, 0, 0x1234}, .dst = {0, -0x3F0, 0, 0x5678}, .mode = 0x55, .w12c = 0x10, .w12e = 0x10,
     .tile = {(s16)0xC100},
     .ret = 0, .c = {0, -0x38F, 0}, .dd = {0, 0x61, 0}, .dvis = 1, .d = {0, 0x61, 0}, .n = 1, .list = {34}},
    {.name = "floor: y == lim2 - 1 clamps by one (ret 0x2006)", .pos = {0, -0x390, 0, 0x1234}, .dst = {0, -0x3F0, 0, 0x5678}, .mode = 0x55, .w12c = 0x10,
     .w12e = 0x10, .tile = {(s16)0xC100},
     .ret = 0x2006, .c = {0, -0x38F, 0}, .dd = {0, 0x60, 0}, .dvis = 1, .d = {0, 0x61, 0}, .n = 1, .list = {34}},
    {.name = "tile 0xFFFF: ceiling bits 0x1F00 and floor bits 0x6000 (x3)", .pos = {0, -0x1500, 0, 0x1234}, .dst = {0, -0x1500, 0, 0x5678}, .mode = 0x55,
     .w12c = 0x10, .w12e = 0x10, .tile = {(s16)0xFFFF},
     .ret = 0x2006, .c = {0, -0x140F, 0}, .dd = {0, 0, 0}, .dvis = 1, .d = {0, 0xF1, 0}, .n = 1, .list = {34}},
    {.name = "tile 0xA000: only floor bit 13 (x1): lim2 = 1 - 0x180 - 12C", .pos = {0, -0x300, 0, 0x1234}, .dst = {0, -0x300, 0, 0x5678}, .mode = 0x55,
     .w12c = 0x10, .w12e = 0x10, .tile = {(s16)0xA000},
     .ret = 0x2006, .c = {0, -0x18F, 0}, .dd = {0, 0, 0}, .dvis = 1, .d = {0, 0x171, 0}, .n = 1, .list = {34}},
    {.name = "ceiling/floor ping-pong: nine adjustments, 0x80000000", .pos = {0, 0, 0, 0x1234}, .dst = {0, 0, 0, 0x5678}, .mode = 0x55, .w12c = -0x400,
     .w12e = 0, .tile = {(s16)0xC100},
     .ret = INT_MIN, .c = {0, -0x81, 0}, .dd = {0, 0, 0}, .dvis = 1, .d = {0, 0x81, 0}, .f6reset = 1, .n = 1, .list = {34}},
    {.name = "a negative tile on a cell that is not the position's: nothing, moved = 0", .pos = {0, 0x40, 0, 0x1234}, .dst = {0, 0x20, 0, 0x5678}, .mode = 0x55,
     .w12c = 0x10, .w12e = 0x10, .tile = {0, (s16)0x8300},
     .ret = 0, .c = {0, 0x40, 0}, .dd = {0, 0x20, 0}, .dvis = 1, .d = {0, 0x20, 0}, .n = 1, .list = {33}},
    {.name = "position outside the grid: no cells", .pos = {0x3000, 0x40, 0, 0x1234}, .dst = {0x3000, 0x20, 0, 0x5678}, .mode = 0x55, .w12c = 0x10, .w12e = 0x10,
     .tile = {(s16)0x8300},
     .ret = 0, .c = {0x3000, 0x40, 0}, .dd = {0, 0x20, 0}},
    /* box walks (flag 0: a sub-part with bit 15 of its parameter set is skipped, so BDC8 is not reached) */
    {.name = "part type >= 0x100: skipped, no box test", .pos = {0, 0x40, 0, 0x1234}, .dst = {0, 0x20, 0, 0x5678}, .mode = 0x55, .w12c = 0x10, .w12e = 0x10,
     .tile = {1}, .rec = {{.nbox = 1, .box = {{-5, 5, -5, 5, 1, {{-5, 5, 0x0105, 0x8000}}}}}},
     .ret = 0, .c = {0, 0x40, 0}, .dd = {0, 0x20, 0}, .dvis = 1, .d = {0, 0x20, 0}, .n = 1, .list = {34}},
    {.name = "type 0x0005 (index 0): real box test inside, edges stored", .pos = {0, 0x40, 0, 0x1234}, .dst = {0, 0x20, 0, 0x5678}, .mode = 0x55, .w12c = 0x10,
     .w12e = 0x10, .tile = {1}, .rec = {{.nbox = 1, .box = {BOX5}}},
     .ret = 0, .c = {0, 0x40, 0}, .dd = {0, 0x20, 0}, .dvis = 1, .d = {0, 0x20, 0}, .n = 1, .list = {34}, .fw = 1, .f = {-5, -5, 5, 5},
     .ncall = 1, .call = {{{-5, 5, -5, 5}, 5, 0}}},
    {.name = "real box test outside (x0 = 1): no edges stored", .pos = {0, 0x40, 0, 0x1234}, .dst = {0, 0x20, 0, 0x5678}, .mode = 0x55, .w12c = 0x10,
     .w12e = 0x10, .tile = {1}, .rec = {{.nbox = 1, .box = {{1, 5, -5, 5, 1, {{-5, 5, 0x0005, 0x8000}}}}}},
     .ret = 0, .c = {0, 0x40, 0}, .dd = {0, 0x20, 0}, .dvis = 1, .d = {0, 0x20, 0}, .n = 1, .list = {34},
     .ncall = 1, .call = {{{1, 5, -5, 5}, 5, 0}}},
    {.name = "type 0x001A: index 1", .pos = {0, 0x40, 0, 0x1234}, .dst = {0, 0x20, 0, 0x5678}, .mode = 0x55, .w12c = 0x10, .w12e = 0x10,
     .tile = {1}, .rec = {{.nbox = 1, .box = {{-5, 5, -5, 5, 1, {{-5, 5, 0x001A, 0x8000}}}}}},
     .ret = 0, .c = {0, 0x40, 0}, .dd = {0, 0x20, 0}, .dvis = 1, .d = {0, 0x20, 0}, .n = 1, .list = {34}, .fw = 1, .f = {-5, -5, 5, 5},
     .ncall = 1, .call = {{{-5, 5, -5, 5}, 0x1A, 1}}},
    {.name = "the record's origin is added to the box (16 bits)", .pos = {0, 0x40, 0, 0x1234}, .dst = {0, 0x20, 0, 0x5678}, .mode = 0x55, .w12c = 0x10,
     .w12e = 0x10, .tile = {1}, .rec = {{.org = {0x10, 0x20, 0x30}, .nbox = 1, .box = {{(u16)-0x15, (u16)-0xB, (u16)-0x35, (u16)-0x2B, 1, {{-5, 5, 0x0005, 0x8000}}}}}},
     .ret = 0, .c = {0, 0x40, 0}, .dd = {0, 0x20, 0}, .dvis = 1, .d = {0, 0x20, 0}, .n = 1, .list = {34}, .fw = 1, .f = {-5, -5, 5, 5},
     .ncall = 1, .call = {{{-5, 5, -5, 5}, 5, 0}}},
    {.name = "the box sum wraps in 16 bits (0x8000 + 0x7FF0 -> -16)", .pos = {0, 0x40, 0, 0x1234}, .dst = {0, 0x20, 0, 0x5678}, .mode = 0x55, .w12c = 0x10,
     .w12e = 0x10, .tile = {1}, .rec = {{.org = {0x8000, 0, 0}, .nbox = 1, .box = {{0x7FF0, 0x8010, (u16)-5, 5, 1, {{-5, 5, 0x0005, 0x8000}}}}}},
     .ret = 0, .c = {0, 0x40, 0}, .dd = {0, 0x20, 0}, .dvis = 1, .d = {0, 0x20, 0}, .n = 1, .list = {34}, .fw = 1, .f = {-16, -5, 16, 5},
     .ncall = 1, .call = {{{-16, 16, -5, 5}, 5, 0}}},
    {.name = "the 124..12A offsets move the box edges (inside)", .pos = {0, 0x40, 0, 0x1234}, .dst = {0, 0x20, 0, 0x5678}, .mode = 0x55, .w12c = 0x10, .w12e = 0x10,
     .off = {3, 2, 4, 1}, .tile = {1}, .rec = {{.nbox = 1, .box = {BOX5}}},
     .ret = 0, .c = {0, 0x40, 0}, .dd = {0, 0x20, 0}, .dvis = 1, .d = {0, 0x20, 0}, .n = 1, .list = {34}, .fw = 1, .f = {-7, -6, 2, 1},
     .ncall = 1, .call = {{{-5, 5, -5, 5}, 5, 0}}},
    {.name = "the 124 offset puts the right edge on the point: outside", .pos = {0, 0x40, 0, 0x1234}, .dst = {0, 0x20, 0, 0x5678}, .mode = 0x55, .w12c = 0x10,
     .w12e = 0x10, .off = {3, 0, 0, 0}, .tile = {1}, .rec = {{.nbox = 1, .box = {{-5, 3, -5, 5, 1, {{-5, 5, 0x0005, 0x8000}}}}}},
     .ret = 0, .c = {0, 0x40, 0}, .dd = {0, 0x20, 0}, .dvis = 1, .d = {0, 0x20, 0}, .n = 1, .list = {34},
     .ncall = 1, .call = {{{-5, 3, -5, 5}, 5, 0}}},
    {.name = "four cells: visited from the last listed (17) to the first (34)", .pos = {0, 0x40, 0, 0x1234}, .dst = {0, 0x20, 0, 0x5678}, .mode = 0x55,
     .w12c = 0x10, .w12e = 0x10, .tile = {1, 2, 3, 4},
     .rec = {{.nbox = 1, .box = {{-6, 6, -6, 6, 1, {{-5, 5, 0x0001, 0x8000}}}}},
             {.nbox = 1, .box = {{-7, 7, -7, 7, 1, {{-5, 5, 0x0002, 0x8000}}}}},
             {.nbox = 1, .box = {{-8, 8, -8, 8, 1, {{-5, 5, 0x0003, 0x8000}}}}},
             {.nbox = 1, .box = {{-9, 9, -9, 9, 1, {{-5, 5, 0x0004, 0x8000}}}}}},
     .ret = 0, .c = {0, 0x40, 0}, .dd = {0, 0x20, 0}, .dvis = 1, .d = {0, 0x20, 0}, .n = 4, .list = {34, 33, 18, 17}, .fw = 1, .f = {-6, -6, 6, 6},
     .ncall = 4, .call = {{{-9, 9, -9, 9}, 4, 0}, {{-8, 8, -8, 8}, 3, 0}, {{-7, 7, -7, 7}, 2, 0}, {{-6, 6, -6, 6}, 1, 0}}},
    {.name = "the same positive tile twice is listed once", .pos = {0, 0x40, 0, 0x1234}, .dst = {0, 0x20, 0, 0x5678}, .mode = 0x55, .w12c = 0x10, .w12e = 0x10,
     .tile = {1, 1}, .rec = {{.nbox = 1, .box = {BOX5}}},
     .ret = 0, .c = {0, 0x40, 0}, .dd = {0, 0x20, 0}, .dvis = 1, .d = {0, 0x20, 0}, .n = 1, .list = {34}, .fw = 1, .f = {-5, -5, 5, 5},
     .ncall = 1, .call = {{{-5, 5, -5, 5}, 5, 0}}},
    {.name = "selector 0: the +8 list (decoy in the +4 list)", .pos = {0, 0x40, 0, 0x1234}, .dst = {0, 0x20, 0, 0x5678}, .mode = 0x55, .w12c = 0x10, .w12e = 0x10,
     .tile = {1}, .rec = {{.flags = 0, .nbox = 1, .box = {BOX5}, .decoy = 1}},
     .ret = 0, .c = {0, 0x40, 0}, .dd = {0, 0x20, 0}, .dvis = 1, .d = {0, 0x20, 0}, .n = 1, .list = {34}, .fw = 1, .f = {-5, -5, 5, 5},
     .ncall = 1, .call = {{{-5, 5, -5, 5}, 5, 0}}},
    {.name = "selector 0x0FFF: the +4 list", .pos = {0, 0x40, 0, 0x1234}, .dst = {0, 0x20, 0, 0x5678}, .mode = 0x55, .w12c = 0x10, .w12e = 0x10,
     .tile = {1}, .rec = {{.flags = 0x0FFF, .nbox = 1, .box = {BOX5}, .decoy = 1}},
     .ret = 0, .c = {0, 0x40, 0}, .dd = {0, 0x20, 0}, .dvis = 1, .d = {0, 0x20, 0}, .n = 1, .list = {34}, .fw = 1, .f = {-5, -5, 5, 5},
     .ncall = 1, .call = {{{-5, 5, -5, 5}, 5, 0}}},
    {.name = "selector 0xF000: only the high nibble: the +8 list", .pos = {0, 0x40, 0, 0x1234}, .dst = {0, 0x20, 0, 0x5678}, .mode = 0x55, .w12c = 0x10,
     .w12e = 0x10, .tile = {1}, .rec = {{.flags = 0xF000, .nbox = 1, .box = {BOX5}, .decoy = 1}},
     .ret = 0, .c = {0, 0x40, 0}, .dd = {0, 0x20, 0}, .dvis = 1, .d = {0, 0x20, 0}, .n = 1, .list = {34}, .fw = 1, .f = {-5, -5, 5, 5},
     .ncall = 1, .call = {{{-5, 5, -5, 5}, 5, 0}}},
    {.name = "three boxes: outside, inside, skipped by type", .pos = {0, 0x40, 0, 0x1234}, .dst = {0, 0x20, 0, 0x5678}, .mode = 0x55, .w12c = 0x10, .w12e = 0x10,
     .tile = {1},
     .rec = {{.nbox = 3, .box = {{1, 5, -5, 5, 1, {{-5, 5, 0x0003, 0x8000}}}, {-4, 6, -5, 5, 1, {{-5, 5, 0x0011, 0x8000}}},
                                 {-5, 5, -5, 5, 1, {{-5, 5, 0x0100, 0x8000}}}}}},
     .ret = 0, .c = {0, 0x40, 0}, .dd = {0, 0x20, 0}, .dvis = 1, .d = {0, 0x20, 0}, .n = 1, .list = {34}, .fw = 1, .f = {-4, -5, 6, 5},
     .ncall = 2, .call = {{{1, 5, -5, 5}, 3, 0}, {{-4, 6, -5, 5}, 0x11, 1}}},
    {.name = "the first part's type decides (second part is the big one's mirror)", .pos = {0, 0x40, 0, 0x1234}, .dst = {0, 0x20, 0, 0x5678}, .mode = 0x55,
     .w12c = 0x10, .w12e = 0x10, .tile = {1},
     .rec = {{.nbox = 1, .box = {{-5, 5, -5, 5, 2, {{-5, 5, 0x0105, 0x8000}, {-5, 5, 0x0005, 0x8000}}}}}},
     .ret = 0, .c = {0, 0x40, 0}, .dd = {0, 0x20, 0}, .dvis = 1, .d = {0, 0x20, 0}, .n = 1, .list = {34}},
    {.name = "two sub-parts both skipped by bit 15 (flag 0xFFFF7FFF)", .pos = {0, 0x40, 0, 0x1234}, .dst = {0, 0x20, 0, 0x5678}, .mode = 0x55, .flag = 0xFFFF7FFFu,
     .w12c = 0x10, .w12e = 0x10, .tile = {1},
     .rec = {{.nbox = 1, .box = {{-5, 5, -5, 5, 2, {{-5, 5, 0x0005, 0x8001}, {-5, 5, 0x0007, 0xFFFF}}}}}},
     .ret = 0, .c = {0, 0x40, 0}, .dd = {0, 0x20, 0}, .dvis = 1, .d = {0, 0x20, 0}, .n = 1, .list = {34}, .fw = 1, .f = {-5, -5, 5, 5},
     .ncall = 1, .call = {{{-5, 5, -5, 5}, 5, 0}}},
    {.name = "flag 0x8000: nothing skipped, so only boxes the test rejects (outside)", .pos = {0, 0x40, 0, 0x1234}, .dst = {0, 0x20, 0, 0x5678}, .mode = 0x55,
     .flag = 0x8000, .w12c = 0x10, .w12e = 0x10, .tile = {1},
     .rec = {{.nbox = 1, .box = {{1, 5, -5, 5, 1, {{-5, 5, 0x0005, 0x0000}}}}}},
     .ret = 0, .c = {0, 0x40, 0}, .dd = {0, 0x20, 0}, .dvis = 1, .d = {0, 0x20, 0}, .n = 1, .list = {34},
     .ncall = 1, .call = {{{1, 5, -5, 5}, 5, 0}}},
    {.name = "flag 0x8000: a type >= 0x100 box needs no skip", .pos = {0, 0x40, 0, 0x1234}, .dst = {0, 0x20, 0, 0x5678}, .mode = 0x55, .flag = 0x8000,
     .w12c = 0x10, .w12e = 0x10, .tile = {1}, .rec = {{.nbox = 1, .box = {{-5, 5, -5, 5, 1, {{-5, 5, 0x0200, 0x0000}}}}}},
     .ret = 0, .c = {0, 0x40, 0}, .dd = {0, 0x20, 0}, .dvis = 1, .d = {0, 0x20, 0}, .n = 1, .list = {34}},
    /* ---- the production Map_part_collide behind the real Map_clip_box (index 0): the box (0x30, 0x60) of the sub-part gives lo = 0x30 - 12E = 0x20 and hi = 0x60 - 12C = 0x50 (box scene G,
     * 12C = 12E = 0x10); the working y 0x40 lies between. The rows are derived by hand from BDC8's asm and the callees' rows (Map_edge_move.c: the probes S+0xD0/D2/D4 against the
     * distances e, the moves, S+0xFF after a move: 2 for an x move to the left edge, 1 to the right, 8 / 4 for z, 0x20 / 0x10 for y); F2 = lo and FA = hi are stored by every body
     * that gets past the range test (all but type 0 and the types >= 0x56). A pass that has a nonzero BDC8 result goes to the adjustment at once: the passes below that end in
     * 0x80000000 are the nine adjustments of a cycle, the final state is the state after the ninth (odd) pass. ---- */
#define BP(y0, y1, ty, pa) {(y0), (y1), (ty), (pa)}
#define CS(a, v) {(a), (v), 2}
#define CB(a, v) {(a), (v), 1}
    {.name = "BDC8 type 0x0F: y = hi (0x50), the corrections cleared; pass 2 fails the range test (cy == hi): ret 0x2006", .pos = {0, 0x40, 0, 0x1234}, .dst = {0, 0x20, 0, 0x5678},
     .mode = 0x55, .w12c = 0x10, .w12e = 0x10, .tile = {2}, .rec = {NOREC, {.nbox = 1, .box = {{-5, 5, -5, 5, 1, {BP(0x30, 0x60, 0x000F, 0x0000)}}}}},
     .ret = 0x2006, .c = {0, 0x50, 0}, .dd = {0, 0x20, 0}, .dvis = 1, .d = {0, 0x30, 0}, .n = 1, .list = {34}, .fw = 1, .f = {-5, -5, 5, 5},
     .pk = {CS(0xF2, 0x20), CS(0xFA, 0x50)}, .ncall = 2, .call = {{{-5, 5, -5, 5}, 0x0F, 0}, {{-5, 5, -5, 5}, 0x0F, 0}}},
    {.name = "BDC8 type 0 (y inside the range: 1, nothing written): nine adjustments, 0x80000000", .pos = {0, 0x40, 0, 0x1234}, .dst = {0, 0x20, 0, 0x5678}, .mode = 0x55,
     .w12c = 0x10, .w12e = 0x10, .tile = {2}, .rec = {NOREC, {.nbox = 1, .box = {{-5, 5, -5, 5, 1, {BP(0x30, 0x60, 0x0000, 0x0000)}}}}},
     .ret = INT_MIN, .c = {0, 0x40, 0}, .dd = {0, 0x20, 0}, .dvis = 1, .d = {0, 0x20, 0}, .n = 1, .list = {34}, .fw = 1, .f = {-5, -5, 5, 5},
     .ncall = 9, .call = {B6C0, B6C0, B6C0, B6C0, B6C0, B6C0, B6C0, B6C0, B6C0}},
    {.name = "flag 0x8000: the sub-part with parameter bit 15 is not skipped, BDC8 type 0 answers 1: nine adjustments", .pos = {0, 0x40, 0, 0x1234}, .dst = {0, 0x20, 0, 0x5678},
     .mode = 0x55, .flag = 0x8000, .w12c = 0x10, .w12e = 0x10, .tile = {2}, .rec = {NOREC, {.nbox = 1, .box = {{-5, 5, -5, 5, 1, {BP(0x30, 0x60, 0x0000, 0x8000)}}}}},
     .ret = INT_MIN, .c = {0, 0x40, 0}, .dd = {0, 0x20, 0}, .dvis = 1, .d = {0, 0x20, 0}, .n = 1, .list = {34}, .fw = 1, .f = {-5, -5, 5, 5},
     .ncall = 9, .call = {B6C0, B6C0, B6C0, B6C0, B6C0, B6C0, B6C0, B6C0, B6C0}},
    {.name = "sub-part 0 skipped (bit 15), sub-part 1 of type 0x0160 (low byte >= 0x56): BDC8 answers 0, nothing moves", .pos = {0, 0x40, 0, 0x1234}, .dst = {0, 0x20, 0, 0x5678},
     .mode = 0x55, .w12c = 0x10, .w12e = 0x10, .tile = {2},
     .rec = {NOREC, {.nbox = 1, .box = {{-5, 5, -5, 5, 2, {BP(0x30, 0x60, 0x0000, 0x8000), BP(0x30, 0x60, 0x0160, 0x0000)}}}}},
     .ret = 0, .c = {0, 0x40, 0}, .dd = {0, 0x20, 0}, .dvis = 1, .d = {0, 0x20, 0}, .n = 1, .list = {34}, .fw = 1, .f = {-5, -5, 5, 5},
     .ncall = 1, .call = {B6C0}},
    /* type 1 (F6 = 0, cy - lo = 4 < 8, FF = 0: the fast move C2 = lo, S+0xF6 word 0x0100) in sub-part 0, then in pass 2 (cy == lo: the range test fails) sub-part 1 (its own box
     * y 0x10..0x30: lo = 0, hi = 0x20 with cy 0x20: type 0 answers 0): ret 0x1005 (dy = 4) */
    {.name = "BDC8 type 1 fast move (C2 = lo, F6 word 0x0100); pass 2: sub-part 0 and (own box y) sub-part 1 answer 0: ret 0x1005", .pos = {0, 0x24, 0, 0x1234}, .dst = {0, 0x20, 0, 0x5678},
     .mode = 0, .w12c = 0x10, .w12e = 0x10, .tile = {2},
     .rec = {NOREC, {.nbox = 1, .box = {{-5, 5, -5, 5, 2, {BP(0x30, 0x60, 0x0001, 0x0000), BP(0x10, 0x30, 0x0000, 0x0000)}}}}},
     .ret = 0x1005, .c = {0, 0x20, 0}, .dd = {0, 4, 0}, .dvis = 1, .d = {0, 0, 0}, .n = 1, .list = {34}, .fw = 1, .f = {-5, -5, 5, 5},
     .pk = {CS(0xF2, 0x20), CS(0xFA, 0x50), CS(0xF6, 0x0100)}, .ncall = 2, .call = {B6C1, B6C1}},
    {.name = "the same, sub-part 1 with box y 0x00..0x40 (lo -0x10, hi 0x30) answers 1 from pass 2 on: nine adjustments", .pos = {0, 0x24, 0, 0x1234}, .dst = {0, 0x20, 0, 0x5678},
     .mode = 0, .w12c = 0x10, .w12e = 0x10, .tile = {2},
     .rec = {NOREC, {.nbox = 1, .box = {{-5, 5, -5, 5, 2, {BP(0x30, 0x60, 0x0001, 0x0000), BP(0x00, 0x40, 0x0000, 0x0000)}}}}},
     .ret = INT_MIN, .c = {0, 0x20, 0}, .dd = {0, 4, 0}, .dvis = 1, .d = {0, 0, 0}, .n = 1, .list = {34}, .fw = 1, .f = {-5, -5, 5, 5},
     .pk = {CS(0xF2, 0x20), CS(0xFA, 0x50), CS(0xF6, 0x0100)}, .ncall = 9, .call = {B6C1, B6C1, B6C1, B6C1, B6C1, B6C1, B6C1, B6C1, B6C1}},
    /* type 2 = F44C(mode 0); D0 = 8 (dst.x -8): x probe set, z probe clear (D4 0): the x move to the left edge (e0 = -5): C0 = -5, S+0x10C = 5, FF = 2; BDC8 answers 1; the adjustment shifts
     * 10C -> 112 (5); pass 2: the real box test refuses (px == x0): ret 0x101 (dx = +5) */
    {.name = "BDC8 type 2: F44C x move to the left edge (S+0x10C 5 -> S+0x112), box test refuses in pass 2: ret 0x101", .pos = {0, 0x40, 0, 0x1234}, .dst = {-8, 0x40, 0, 0x5678},
     .mode = 0x55, .w12c = 0x10, .w12e = 0x10, .tile = {2}, .rec = {NOREC, {.nbox = 1, .box = {{-5, 5, -5, 5, 1, {BP(0x30, 0x60, 0x0002, 0x0000)}}}}},
     .ret = 0x101, .c = {-5, 0x40, 0}, .dd = {8, 0, 0}, .dvis = 1, .d = {3, 0, 0}, .n = 1, .list = {34}, .fw = 1, .f = {-5, -5, 5, 5},
     .w = {0, 0, 0, 0, 0, 0, 0, 0, 0, 5, 0, 0}, .pk = {CS(0xF2, 0x20), CS(0xFA, 0x50), CB(0xFF, 2)}, .ncall = 2, .call = {B6C2, B6C2}},
    {.name = "BDC8 type 2: x move to the right edge (D0 -8, e0 = +5, S+0x10C -5, FF = 1): ret 0x202", .pos = {0, 0x40, 0, 0x1234}, .dst = {8, 0x40, 0, 0x5678},
     .mode = 0x55, .w12c = 0x10, .w12e = 0x10, .tile = {2}, .rec = {NOREC, {.nbox = 1, .box = {{-5, 5, -5, 5, 1, {BP(0x30, 0x60, 0x0002, 0x0000)}}}}},
     .ret = 0x202, .c = {5, 0x40, 0}, .dd = {-8, 0, 0}, .dvis = 1, .d = {-3, 0, 0}, .n = 1, .list = {34}, .fw = 1, .f = {-5, -5, 5, 5},
     .w = {0, 0, 0, 0, 0, 0, 0, 0, 0, -5, 0, 0}, .pk = {CS(0xF2, 0x20), CS(0xFA, 0x50), CB(0xFF, 1)}, .ncall = 2, .call = {B6C2, B6C2}},
    /* the z probe alone (D4 8, e2 = -5): the z move: C4 = -5, S+0x110 = 5, FF = 8; shifted to S+0x116; ret 0x403 (dz = +5); to the far edge (D4 -8, e2 = +5): FF = 4, ret 0x804 */
    {.name = "BDC8 type 2: F44C z move to the near edge (S+0x110 5 -> S+0x116): ret 0x403", .pos = {0, 0x40, 0, 0x1234}, .dst = {0, 0x40, -8, 0x5678},
     .mode = 0x55, .w12c = 0x10, .w12e = 0x10, .tile = {2}, .rec = {NOREC, {.nbox = 1, .box = {{-5, 5, -5, 5, 1, {BP(0x30, 0x60, 0x0002, 0x0000)}}}}},
     .ret = 0x403, .c = {0, 0x40, -5}, .dd = {0, 0, 8}, .dvis = 1, .d = {0, 0, 3}, .n = 1, .list = {34}, .fw = 1, .f = {-5, -5, 5, 5},
     .w = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 5}, .pk = {CS(0xF2, 0x20), CS(0xFA, 0x50), CB(0xFF, 8)}, .ncall = 2, .call = {B6C2, B6C2}},
    {.name = "BDC8 type 2: z move to the far edge (D4 -8, e2 = +5, S+0x110 -5, FF = 4): ret 0x804", .pos = {0, 0x40, 0, 0x1234}, .dst = {0, 0x40, 8, 0x5678},
     .mode = 0x55, .w12c = 0x10, .w12e = 0x10, .tile = {2}, .rec = {NOREC, {.nbox = 1, .box = {{-5, 5, -5, 5, 1, {BP(0x30, 0x60, 0x0002, 0x0000)}}}}},
     .ret = 0x804, .c = {0, 0x40, 5}, .dd = {0, 0, -8}, .dvis = 1, .d = {0, 0, -3}, .n = 1, .list = {34}, .fw = 1, .f = {-5, -5, 5, 5},
     .w = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, -5}, .pk = {CS(0xF2, 0x20), CS(0xFA, 0x50), CB(0xFF, 4)}, .ncall = 2, .call = {B6C2, B6C2}},
    /* both probes (D0 8, D4 9; e0 = -5, e2 = -8: |e0| < |e2|): the x move writes S+0x100 and S+0x10C (5 each); the adjustment makes S+0x106 = 5 and S+0x112 = 5. Pass 2: box A
     * refuses (px == x0), box B (0x2 -10..10) accepts and its type-0 sub-part answers 1: the adjustment ADDS S+0x106 to x (-5 + 5 = 0) and shifts zeros; pass 3 is pass 1 again: a cycle of
     * period two, nine adjustments: the state after the odd ninth one */
    {.name = "x move with S+0x100: S+0x106 = 5 added to x by the second adjustment (box B, type 0), cycle of two passes: 0x80000000", .pos = {0, 0x40, 0, 0x1234}, .dst = {-8, 0x40, -9, 0x5678},
     .mode = 0x55, .w12c = 0x10, .w12e = 0x10, .tile = {2},
     .rec = {NOREC, {.nbox = 2, .box = {{-5, 5, -8, 8, 1, {BP(0x30, 0x60, 0x0002, 0x0000)}}, {-10, 10, -10, 10, 1, {BP(0x30, 0x60, 0x0000, 0x0000)}}}}},
     .ret = INT_MIN, .c = {-5, 0x40, 0}, .dd = {8, 0, 9}, .dvis = 1, .d = {8, 0, 9}, .n = 1, .list = {34}, .fw = 1, .f = {-5, -8, 5, 8},
     .w = {0, 0, 0, 5, 0, 0, 0, 0, 0, 5, 0, 0}, .pk = {CS(0xF2, 0x20), CS(0xFA, 0x50), CB(0xFF, 2)}, .ncall = 13,
     .call = {B6A6, B6A6, B6B6, B6A6, B6A6, B6B6, B6A6, B6A6, B6B6, B6A6, B6A6, B6B6, B6A6}},
    {.name = "z move with S+0x104: S+0x10A = 5 added to z by the second adjustment: 0x80000000", .pos = {0, 0x40, 0, 0x1234}, .dst = {-9, 0x40, -8, 0x5678},
     .mode = 0x55, .w12c = 0x10, .w12e = 0x10, .tile = {2},
     .rec = {NOREC, {.nbox = 2, .box = {{-8, 8, -5, 5, 1, {BP(0x30, 0x60, 0x0002, 0x0000)}}, {-10, 10, -10, 10, 1, {BP(0x30, 0x60, 0x0000, 0x0000)}}}}},
     .ret = INT_MIN, .c = {0, 0x40, -5}, .dd = {9, 0, 8}, .dvis = 1, .d = {9, 0, 8}, .n = 1, .list = {34}, .fw = 1, .f = {-8, -5, 8, 5},
     .w = {0, 0, 0, 0, 0, 5, 0, 0, 0, 0, 0, 5}, .pk = {CS(0xF2, 0x20), CS(0xFA, 0x50), CB(0xFF, 8)}, .ncall = 13,
     .call = {B6A7, B6A7, B6B7, B6A7, B6A7, B6B7, B6A7, B6A7, B6B7, B6A7, B6A7, B6B7, B6A7}},
    /* type 1 with F6 != 0: F44C(1): the y probe alone (D2 0x30, e1 = F2 - cy = 0x20 - 0x30 = -0x10): the y move: C2 = 0x20, S+0x102 = 0x10, FF = 0x20, result 1: S+0xF6 word 0x0100 and the
     * corrections cleared; shifted: S+0x108 = 0x10. Pass 2: box A refuses (cy == lo), box B (y 0..0x60) type 0 answers 1: the adjustment ADDS S+0x108 to y (0x20 + 0x10 = 0x30); pass 3
     * is pass 1 again (F6 byte 0 now, cy - lo = 0x10 >= 8 and FF != 0: F44C again) */
    {.name = "y move with S+0x102: S+0x108 = 0x10 added to y by the second adjustment (box B, type 0): 0x80000000", .pos = {0, 0x30, 0, 0x1234}, .dst = {0, 0, 0, 0x5678},
     .mode = 0x55, .w12c = 0x10, .w12e = 0x10, .tile = {2},
     .rec = {NOREC, {.nbox = 2, .box = {{-5, 5, -5, 5, 1, {BP(0x30, 0x50, 0x0001, 0x0000)}}, {-10, 10, -10, 10, 1, {BP(0x00, 0x60, 0x0000, 0x0000)}}}}},
     .ret = INT_MIN, .c = {0, 0x20, 0}, .dd = {0, 0x30, 0}, .dvis = 1, .d = {0, 0x30, 0}, .n = 1, .list = {34}, .fw = 1, .f = {-5, -5, 5, 5},
     .w = {0, 0, 0, 0, 0x10, 0, 0, 0, 0, 0, 0, 0}, .pk = {CS(0xF2, 0x20), CS(0xFA, 0x40), CB(0xFF, 0x20), CS(0xF6, 0x0100)}, .ncall = 13,
     .call = {B6A8, B6A8, B6B8, B6A8, B6A8, B6B8, B6A8, B6A8, B6B8, B6A8, B6A8, B6B8, B6A8}},
    /* both axes in one result (one probe per pass): pass 1 box A (z -8..8) F44C: D0 8 >= |e0| 5 sets the x probe, D4 4 < |e2| 8 does not: the x move; pass 2: box A refuses (px == x0), box B
     * (x -10..10, z -3..3): D0 3 < |e0| 5, no x probe, D4 4 >= |e2| 3: the z move to -3; pass 3 both refuse: dx 5, dz 3, dy 0: x dominant: 0x400 | 0x100 | 1 */
    {.name = "x move (box A), then the z move (box B) after the adjustment: both axes, ret 0x501", .pos = {0, 0x40, 0, 0x1234}, .dst = {-8, 0x40, -4, 0x5678},
     .mode = 0x55, .w12c = 0x10, .w12e = 0x10, .tile = {2},
     .rec = {NOREC, {.nbox = 2, .box = {{-5, 5, -8, 8, 1, {BP(0x30, 0x60, 0x0002, 0x0000)}}, {-10, 10, -3, 3, 1, {BP(0x30, 0x60, 0x0002, 0x0000)}}}}},
     .ret = 0x501, .c = {-5, 0x40, -3}, .dd = {8, 0, 4}, .dvis = 1, .d = {3, 0, 1}, .n = 1, .list = {34}, .fw = 1, .f = {-10, -3, 10, 3},
     .w = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3}, .pk = {CS(0xF2, 0x20), CS(0xFA, 0x50), CB(0xFF, 8)}, .ncall = 5,
     .call = {{{-5, 5, -8, 8}, 0x02, 0}, {{-5, 5, -8, 8}, 0x02, 0}, {{-10, 10, -3, 3}, 0x02, 0}, {{-5, 5, -8, 8}, 0x02, 0}, {{-10, 10, -3, 3}, 0x02, 0}}},
    /* y and x in one result: pass 1 box A type 1 (F6 0, cy - lo = 4 < 8, FF 0): the fast move to lo 0x20; pass 2: A fails its range test (cy == lo), box B (y 0x10..0x50: lo 0, hi 0x40) type 2: the x move
     * to -5; pass 3 both refuse: dx 5, dy 4, dz 0: x dominant: 0x1000 | 0x100 | 1 */
    {.name = "y fast move (box A, type 1), then the x move (box B, type 2): ret 0x1101", .pos = {0, 0x24, 0, 0x1234}, .dst = {-8, 0x24, 0, 0x5678},
     .mode = 0, .w12c = 0x10, .w12e = 0x10, .tile = {2},
     .rec = {NOREC, {.nbox = 2, .box = {{-5, 5, -5, 5, 1, {BP(0x30, 0x60, 0x0001, 0x0000)}}, {-5, 5, -5, 5, 1, {BP(0x10, 0x50, 0x0002, 0x0000)}}}}},
     .ret = 0x1101, .c = {-5, 0x20, 0}, .dd = {8, 0, 0}, .dvis = 1, .d = {3, -4, 0}, .n = 1, .list = {34}, .fw = 1, .f = {-5, -5, 5, 5},
     .w = {0, 0, 0, 0, 0, 0, 0, 0, 0, 5, 0, 0}, .pk = {CS(0xF2, 0), CS(0xFA, 0x40), CB(0xFF, 2), CS(0xF6, 0x0100)}, .ncall = 5,
     .call = {B6C1, B6C1, B6C2, B6C1, B6C2}},
    /* the dominant axis on a tie (the row above with y one higher): |dx| == |dy| == 5, dz 0: |dy| < |dx| fails, so y: 0x1000 | 0x100 | 5 */
    {.name = "tie |dx| == |dy|: the y axis wins (ret 0x1105)", .pos = {0, 0x25, 0, 0x1234}, .dst = {-8, 0x25, 0, 0x5678},
     .mode = 0, .w12c = 0x10, .w12e = 0x10, .tile = {2},
     .rec = {NOREC, {.nbox = 2, .box = {{-5, 5, -5, 5, 1, {BP(0x30, 0x60, 0x0001, 0x0000)}}, {-5, 5, -5, 5, 1, {BP(0x10, 0x50, 0x0002, 0x0000)}}}}},
     .ret = 0x1105, .c = {-5, 0x20, 0}, .dd = {8, 0, 0}, .dvis = 1, .d = {3, -5, 0}, .n = 1, .list = {34}, .fw = 1, .f = {-5, -5, 5, 5},
     .w = {0, 0, 0, 0, 0, 0, 0, 0, 0, 5, 0, 0}, .pk = {CS(0xF2, 0), CS(0xFA, 0x40), CB(0xFF, 2), CS(0xF6, 0x0100)}, .ncall = 5,
     .call = {B6C1, B6C1, B6C2, B6C1, B6C2}},
    /* |dz| == |dy|: the same with the move along z (box B's z edges, the target behind in z): dx 0, |dz| == |dy| == 5: |dy| < |dz| fails, so y: 0x1000 | 0x400 | 5; the probe byte 0xFF ends 8 (the z probe) */
    {.name = "tie |dz| == |dy|: the y axis wins (ret 0x1405)", .pos = {0, 0x25, 0, 0x1234}, .dst = {0, 0x25, -8, 0x5678},
     .mode = 0, .w12c = 0x10, .w12e = 0x10, .tile = {2},
     .rec = {NOREC, {.nbox = 2, .box = {{-5, 5, -5, 5, 1, {BP(0x30, 0x60, 0x0001, 0x0000)}}, {-5, 5, -5, 5, 1, {BP(0x10, 0x50, 0x0002, 0x0000)}}}}},
     .ret = 0x1405, .c = {0, 0x20, -5}, .dd = {0, 0, 8}, .dvis = 1, .d = {0, -5, 3}, .n = 1, .list = {34}, .fw = 1, .f = {-5, -5, 5, 5},
     .w = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 5}, .pk = {CS(0xF2, 0), CS(0xFA, 0x40), CB(0xFF, 8), CS(0xF6, 0x0100)}, .ncall = 5,
     .call = {B6C1, B6C1, B6C2, B6C1, B6C2}},
};

static unsigned fx_fail;

static sigjmp_buf fpe_jmp;
static volatile sig_atomic_t fpe_armed;

/* a division trap (the asm's `break 7`) in the model's callee chain or in the C. The asm's own divisions and Map_wall_resolve_diagonal's denominator are predicted by the model
 * (`e.dtrap`, a skipped input); a SIGFPE is therefore an unexpected trap, a failed check and never a skipped input. The handler only gets back to the check (a sanitized
 * build stops at the division itself, which is a failure too). */
static void on_fpe(int sig) {
    (void)sig;
    if (fpe_armed)
        siglongjmp(fpe_jmp, 1);
    signal(SIGFPE, SIG_DFL);
}

static void fill_scratch(u8 *fill) {
    u32 k;

    for (k = SP_LO; k < SP_LO + SP_LEN; k++)
        g_scratch[k] = fill != NULL ? fill[k] : (u8)rng();
}

static const char *diff_window(const u8 *a, const u8 *b) {
    static char buf[48];
    u32 k;

    for (k = SP_LO; k < SP_LO + SP_LEN; k++)
        if (a[k] != b[k]) {
            snprintf(buf, sizeof(buf), "scratchpad 0x%X (0x%02X vs 0x%02X)", k, a[k], b[k]);
            return buf;
        }
    return NULL;
}

static unsigned n_cases, n_dropped, n_ceil, n_floor, n_f6, n_ping, n_y_only, n_xz, n_e304_in, n_e304_out, n_bd_calls, n_bd_nz, n_add106, n_add108, n_add10a, n_shifta, n_shiftb, n_dtrap, n_big, n_empty, n_mism, n_masked, n_pass2, n_zero,
    n_ret_dx, n_ret_dz, n_all_dirs, n_unexp;

static int ctl_on; /* the trap control is running: an unexpected model-phase trap is counted, not a failed check */

/* runs the C on the state set up in the scratchpad and ps1ram and compares it with the model (and the literal row `fx`, when given); returns 1 when the model
 * would reach BDC8 (nothing is called) */
static int run_one(const Args *a, const Fx *fx, const char *what) {
    static Exp e, lit;
    static u8 area_before[TS_AREA_LEN];
    u8 args_before[16], snap[0x200];
    const char *d;
    s32 ret;
    int ok, i;

    memset(snap, 0, sizeof(snap));
    memcpy(snap + SP_LO, g_scratch + SP_LO, SP_LEN);
    memset(&e, 0, sizeof(e));
    memcpy(e.sc, snap, sizeof(snap));
    if (sigsetjmp(fpe_jmp, 1) != 0) {
        fpe_armed = 0;
        memcpy(g_scratch + SP_LO, snap + SP_LO, SP_LEN);
        n_unexp++;
        if (!ctl_on) {
            fprintf(stderr, "Map_collide_move %s: the model's callee chain trapped (division by zero) where the asm model predicted no trap\n", what);
            FT_CHECK(0);
        }
        return 0;
    }
    fpe_armed = 1;
    model(a, &e);
    fpe_armed = 0;
    memcpy(g_scratch + SP_LO, snap + SP_LO, SP_LEN); /* the model's callee runs used the real scratchpad */
    if (e.dtrap) {
        n_dtrap++;
        return 1;
    }
    memcpy(area_before, ps1ram + TS_AREA, TS_AREA_LEN);
    memcpy(args_before, ps1ram + ARGS, 16);
    spy_n = 0;
    spy_trap = 0;
    if (sigsetjmp(fpe_jmp, 1) != 0) {
        fpe_armed = 0;
        fprintf(stderr, "Map_collide_move %s: the C trapped where the model did not\n", what);
        FT_CHECK(0);
        return 0;
    }
    fpe_armed = 1;
    ret = Map_collide_move((SVECTOR *)(ps1ram + ARGS), (SVECTOR *)(ps1ram + ARGS + 8), a->mode, a->flag);
    fpe_armed = 0;
    d = diff_window(g_scratch, e.sc);
    ok = ret == e.ret && d == NULL && spy_n == e.nlog && spy_trap == 0 && e.trap == 0;
    for (i = 0; ok && i < e.nlog && i < LOGMAX; i++)
        ok = memcmp(spy_log[i].box, e.log[i].box, 8) == 0 && spy_log[i].type == e.log[i].type && spy_log[i].idx == e.log[i].idx;
    if (!ok)
        fprintf(stderr, "Map_collide_move %s: result 0x%X model 0x%X; %s differs; box-test calls %d model %d (traps %d/%d)\n", what, (unsigned)ret, (unsigned)e.ret,
                d != NULL ? d : "nothing", spy_n, e.nlog, spy_trap, e.trap);
    FT_CHECK(ok);
    FT_CHECK(memcmp(ps1ram + TS_AREA, area_before, TS_AREA_LEN) == 0); /* the scene is only read */
    FT_CHECK(memcmp(ps1ram + ARGS, args_before, 16) == 0);             /* so are the two vectors */
    n_add106 += e.add106 > 0; /* rows and sweeps alike */
    n_add108 += e.add108 > 0;
    n_add10a += e.add10a > 0;
    n_shifta += e.shifta > 0;
    n_shiftb += e.shiftb > 0;
    if (fx != NULL) {
        s32 want_ret = fx->ret;
        int j;

        memset(&lit, 0, sizeof(lit));
        memcpy(lit.sc, snap, sizeof(snap));
        lit.sc[0xFF] = 0;
        wr16(lit.sc, 0xC0, (u16)fx->c[0]);
        wr16(lit.sc, 0xC2, (u16)fx->c[1]);
        wr16(lit.sc, 0xC4, (u16)fx->c[2]);
        wr16(lit.sc, 0xC6, (u16)fx->pos[3]);
        for (j = 0; j < 4; j++)
            wr16(lit.sc, 0xC8 + 2u * (u32)j, (u16)fx->dst[j]);
        lit.sc[0xF6] = fx->f6reset ? 0 : (u8)fx->mode;
        for (j = 0; j < 12; j++)
            wr16(lit.sc, 0x100 + 2u * (u32)j, (u16)fx->w[j]);
        wr16(lit.sc, 0xD8, (u16)fx->dd[0]);
        wr16(lit.sc, 0xDA, (u16)fx->dd[1]);
        wr16(lit.sc, 0xDC, (u16)fx->dd[2]);
        if (fx->dvis) {
            wr16(lit.sc, 0xD0, (u16)fx->d[0]);
            wr16(lit.sc, 0xD2, (u16)fx->d[1]);
            wr16(lit.sc, 0xD4, (u16)fx->d[2]);
        }
        for (j = 0; j < 8 && fx->pk[j].w != 0; j++) {
            if (fx->pk[j].w == 2)
                wr16(lit.sc, fx->pk[j].a, fx->pk[j].v);
            else
                lit.sc[fx->pk[j].a] = (u8)fx->pk[j].v;
        }
        for (j = 0; j < fx->n; j++)
            wr16(lit.sc, 0x118 + 2u * (u32)j, (u16)fx->list[j]);
        if (fx->fw) {
            wr16(lit.sc, 0xF0, (u16)fx->f[0]);
            wr16(lit.sc, 0xF4, (u16)fx->f[1]);
            wr16(lit.sc, 0xF8, (u16)fx->f[2]);
            wr16(lit.sc, 0xFC, (u16)fx->f[3]);
        }
        d = diff_window(e.sc, lit.sc);
        ok = e.ret == want_ret && d == NULL && e.nlog == fx->ncall;
        for (j = 0; ok && j < fx->ncall; j++)
            ok = memcmp(e.log[j].box, fx->call[j].box, 8) == 0 && e.log[j].type == fx->call[j].type && e.log[j].idx == fx->call[j].idx;
        if (!ok) {
            fprintf(stderr, "Map_collide_move fixture \"%s\": the asm model disagrees with the row: result 0x%X want 0x%X; %s differs; box-test calls %d want %d\n", what,
                    (unsigned)e.ret, (unsigned)want_ret, d != NULL ? d : "nothing", e.nlog, fx->ncall);
            fx_fail++;
        }
        FT_CHECK(ok);
        d = diff_window(g_scratch, lit.sc);
        ok = ret == want_ret && d == NULL && spy_n == fx->ncall;
        for (j = 0; ok && j < fx->ncall; j++)
            ok = memcmp(spy_log[j].box, fx->call[j].box, 8) == 0 && spy_log[j].type == fx->call[j].type && spy_log[j].idx == fx->call[j].idx;
        if (!ok) {
            fprintf(stderr, "Map_collide_move fixture \"%s\": result 0x%X want 0x%X; %s differs; box-test calls %d want %d\n", what, (unsigned)ret, (unsigned)want_ret,
                    d != NULL ? d : "nothing", spy_n, fx->ncall);
            fx_fail++;
        }
        FT_CHECK(ok);
    } else {
        n_cases++;
        n_ceil += e.cl_ceil > 0;
        n_floor += e.cl_floor > 0;
        n_f6 += e.f6_reset > 0;
        n_ping += e.ret == INT_MIN;
        n_y_only += e.ret != 0 && e.ret != INT_MIN && (e.ret & 0x3F00) != 0 && (e.ret & 0xF00) == 0;
        n_xz += e.ret != 0 && e.ret != INT_MIN && (e.ret & 0xF00) != 0;
        n_ret_dx += (e.ret & 0x300) != 0 && e.ret != INT_MIN;
        n_ret_dz += (e.ret & 0xC00) != 0 && e.ret != INT_MIN;
        n_all_dirs += e.ret != INT_MIN && (e.ret & 0x300) != 0 && (e.ret & 0xC00) != 0 && (e.ret & 0x3000) != 0;
        n_e304_in += e.e304_in > 0;
        n_e304_out += e.e304_out > 0;
        n_bd_calls += e.bd_calls > 0;
        n_bd_nz += e.bd_nz > 0;
        n_big += e.big > 0;
        n_empty += e.empty > 0;
        n_mism += e.mism > 0;
        n_masked += e.masked > 0;
        n_pass2 += e.passes >= 2;
        n_zero += e.ret == 0;
    }
    return 0;
}

static void put_args(const Args *a) {
    memcpy(ps1ram + ARGS, a->pos, 8);
    memcpy(ps1ram + ARGS + 8, a->dst, 8);
}

static void put_inputs(s16 w12c, s16 w12e, const s16 *off) {
    sp_w16(0x12C, w12c);
    sp_w16(0x12E, w12e);
    sp_w16(0x124, off[0]);
    sp_w16(0x126, off[1]);
    sp_w16(0x128, off[2]);
    sp_w16(0x12A, off[3]);
}

static void fx_run(const Fx *x) {
    static TsScene s;
    static u8 fill[0x200];
    static const int cell[4] = {34, 33, 18, 17};
    Args a;
    int i, r, b, j;

    memset(&s, 0, sizeof(s));
    s.orgx = ORG;
    s.orgz = ORG;
    for (i = 0; i < 4; i++)
        s.tile[cell[i]] = x->tile[i];
    for (r = 1; r <= TS_MAXREC; r++) {
        const FxRec *f = &x->rec[r - 1];
        TsRec *q = &s.rec[r];
        TsList *sel, *oth;

        memcpy(q->org, f->org, 6);
        q->flags = f->flags;
        q->hi = 0x80;
        sel = (f->flags & 0xFFF) ? &q->l4 : &q->l8;
        oth = sel == &q->l4 ? &q->l8 : &q->l4;
        sel->nbox = f->nbox;
        for (b = 0; b < f->nbox; b++) {
            TsBox *t = &sel->box[b];

            t->x0 = f->box[b].x0;
            t->x1 = f->box[b].x1;
            t->z0 = f->box[b].z0;
            t->z1 = f->box[b].z1;
            t->cnt = f->box[b].cnt;
            for (j = 0; j < 2; j++) {
                t->part[j].y0 = (u16)f->box[b].part[j].y0;
                t->part[j].y1 = (u16)f->box[b].part[j].y1;
                t->part[j].type = f->box[b].part[j].type;
                t->part[j].param = f->box[b].part[j].param;
            }
        }
        if (f->decoy) {
            oth->nbox = 1;
            oth->box[0].x0 = (u16)-1;
            oth->box[0].x1 = 1;
            oth->box[0].z0 = (u16)-1;
            oth->box[0].z1 = 1;
            oth->box[0].cnt = 1;
            oth->box[0].part[0].type = 0x0007;
            oth->box[0].part[0].param = 0x8000;
        }
    }
    set_table(&s);
    memset(fill, 0xA6, sizeof(fill));
    fill_scratch(fill);
    ts_write(&s);
    put_inputs(x->w12c, x->w12e, x->off);
    memcpy(a.pos, x->pos, 8);
    memcpy(a.dst, x->dst, 8);
    a.mode = x->mode;
    a.flag = x->flag;
    put_args(&a);
    FT_CHECK(run_one(&a, x, x->name) == 0);
}

static void run_fixtures(void) {
    unsigned f;

    for (f = 0; f < sizeof(fixtures) / sizeof(fixtures[0]); f++)
        fx_run(&fixtures[f]);
}

/* ---- random cases ---- */
static void gen_list(TsList *l, const TsRec *r, const Args *a, int flag15) {
    int b, j;

    l->nbox = (int)(rng() % (TS_MAXBOX + 1));
    for (b = 0; b < l->nbox; b++) {
        TsBox *x = &l->box[b];
        s32 px = a->pos[0], pz = a->pos[2];
        s32 nib = (s32)(rng() % 2);

        x->x0 = (u16)(px - (s16)r->org[0] + rnd(-5, 1));
        x->x1 = (u16)(px - (s16)r->org[0] + rnd(-1, 5));
        x->z0 = (u16)(pz - (s16)r->org[2] + rnd(-5, 1));
        x->z1 = (u16)(pz - (s16)r->org[2] + rnd(-1, 5));
        x->cnt = 1 + (int)(rng() % TS_MAXPART);
        for (j = 0; j < TS_MAXPART; j++) {
            x->part[j].y0 = (u16)(rng() % 4 ? rnd(-50, 0) : rnd(-50, 50));
            x->part[j].y1 = (u16)(rng() % 4 ? rnd(0, 50) : rnd(-50, 50));
            x->part[j].type = rng() % 8 ? (u16)(rng() % 0x56) : (u16)rng(); /* BDC8's types, mostly */
            x->part[j].param = (u16)rng();
            if (flag15 && rng() % 2) /* skipped sub-parts: bit 15 set while bit 15 of the flag is clear */
                x->part[j].param |= 0x8000;
            if (j == 0)
                x->part[j].type = rng() % 4 == 0 ? (u16)(((1 + rng() % 255) << 8) | (rng() & 0xFF)) : (u16)(nib * 16 + rnd(0, 15));
        }
    }
}

static void gen_case(TsScene *s, Args *a, int mode, s16 *w12c, s16 *w12e, s16 *off) {
    static const s16 xs[] = {0x0900, 0x0A80, 0x0B00, 0x0C00, 0x0D00, 0x0E80, 0x0F00};
    int i, r, flag15;
    s32 px, pz;

    memset(s, 0, sizeof(*s));
    px = mode == 2 ? rnd(-0x8000, 0x7FFF) : mode == 1 ? rnd(-0x800, 0x3000) : xs[rng() % 7] + (s32)(rng() % 64);
    pz = mode == 2 ? rnd(-0x8000, 0x7FFF) : mode == 1 ? rnd(-0x800, 0x3000) : xs[rng() % 7] + (s32)(rng() % 64);
    if (mode == 2) {
        s32 ox = ((px + 0x8000) >> 9) - rnd(0, 10), oz = ((pz + 0x8000) >> 9) - rnd(0, 10);

        s->orgx = (u8)(ox < 0 ? 0 : ox);
        s->orgz = (u8)(oz < 0 ? 0 : oz);
    } else {
        s->orgx = (u8)(61 + (int)(rng() % 3));
        s->orgz = (u8)(61 + (int)(rng() % 3));
    }
    a->pos[0] = (s16)px;
    a->pos[1] = (s16)(rng() % 4 ? rnd(-50, 50) : rnd(-0x1000, 0x200));
    a->pos[2] = (s16)pz;
    a->pos[3] = (s16)rng();
    for (i = 0; i < 3; i++)
        a->dst[i] = (s16)(a->pos[i] + rnd(-0x40, 0x40));
    a->dst[3] = (s16)rng();
    a->mode = rnd(-300, 300);
    flag15 = rng() % 5 < 2;
    a->flag = rng() & ~0x8000u;
    if (!flag15)
        a->flag |= 0x8000u;
    *w12c = (s16)(rng() % 3 ? rnd(-0x30, 0x30) : rnd(-0x500, 0x500));
    *w12e = (s16)(rng() % 3 ? rnd(-0x30, 0x30) : rnd(-0x500, 0x500));
    for (i = 0; i < 4; i++)
        off[i] = (s16)rnd(-3, 3);
    for (i = 0; i < TS_W * TS_H; i++) {
        u32 t = rng() % 20;

        s->tile[i] = t < 4 ? 0 : t < 10 ? (s16)(0x8000 | (rng() & 0x7FFF)) : (s16)(1 + (int)(rng() % TS_MAXREC));
    }
    for (r = 1; r <= TS_MAXREC; r++) {
        TsRec *q = &s->rec[r];

        q->org[0] = (u16)rnd(-200, 200);
        q->org[1] = (u16)rnd(-200, 200);
        q->org[2] = (u16)rnd(-200, 200);
        q->flags = (u16)(rng() % 3 == 0 ? (rng() & 0xF000) : (rng() | 1) & 0xF0FF);
        q->hi = (u8)(rng() % 3 ? 0x80 : (rng() & 0xFF));
        gen_list(&q->l4, q, a, !(a->flag & 0x8000));
        gen_list(&q->l8, q, a, !(a->flag & 0x8000));
    }
    set_table(s);
}

static void run_case(int mode) {
    static TsScene s;
    Args a;
    s16 w12c, w12e, off[4];
    char what[32];

    do {
        gen_case(&s, &a, mode, &w12c, &w12e, off);
        fill_scratch(NULL);
        ts_write(&s);
        put_inputs(w12c, w12e, off);
        put_args(&a);
        snprintf(what, sizeof(what), "random case %u", n_cases);
        if (run_one(&a, NULL, what) == 0)
            break;
        n_dropped++;
    } while (1);
}

/* the control of the model-phase trap check: a SIGFPE raised in the model (Map_part_collide's model, which a fixture reaches) must be detected as an unexpected trap (in a real run:
 * a failed check) and the case not retried, and must change neither the predicted-trap count, the dropped-case count nor the BDC8 call count; without a raise none is seen. The
 * failed check itself is not run here (it would fail the test), `ctl_on` counts instead. */
static void trap_control(void) {
    unsigned f, dtrap = n_dtrap, dropped = n_dropped, calls = n_bd_calls, base = n_unexp;
    int hit = 0;

    FT_CHECK(base == 0);
    ctl_on = 1;
    for (f = 0; f < sizeof(fixtures) / sizeof(fixtures[0]) && !hit; f++) {
        ctl_raise = 1;
        fx_run(&fixtures[f]);
        ctl_raise = 0;
        hit = n_unexp == base + 1;
        FT_CHECK(n_unexp == base + (unsigned)hit); /* at most one, and only if the fixture reached the model's BDC8 */
        FT_CHECK(n_bd_calls == calls);              /* the raise comes before the model's first BDC8 step: no call counted */
    }
    ctl_on = 0;
    FT_CHECK(hit);
    FT_CHECK(n_dtrap == dtrap && n_dropped == dropped); /* neither a predicted trap nor a drop */
    n_unexp = base;                                     /* the detected one is the control's, not the run's */
}

void functest_Map_collide_move(void) {
    int i;
    u32 old_table[8];
    u8 old_sc[SP_LEN], old_area[TS_AREA_LEN], old_args[16];

    signal(SIGFPE, on_fpe);
    pc_r4_install(&r4_t);
    memcpy(old_table, Map_box_tests, sizeof(old_table));
    memcpy(old_sc, g_scratch + SP_LO, SP_LEN);
    memcpy(old_area, ps1ram + TS_AREA, TS_AREA_LEN);
    memcpy(old_args, ps1ram + ARGS, 16);
    run_fixtures();
    FT_CHECK(fx_fail == 0);
    FT_CHECK(n_unexp == 0); /* a run without the injection sees no unexpected trap */
    trap_control();
    for (i = 0; i < 4000; i++)
        run_case(0);
    for (i = 0; i < 1500; i++)
        run_case(1); /* positions in and out of the grid */
    for (i = 0; i < 1500; i++)
        run_case(2); /* the whole 16-bit range */
    /* every named path was reached (the model counts them) */
    FT_CHECK(n_ceil > 200 && n_floor > 100 && n_f6 > 100);
    FT_CHECK(n_ping > 5);                       /* nine adjustments */
    FT_CHECK(n_pass2 > 100);                    /* more than one pass */
    FT_CHECK(n_y_only > 100 && n_xz > 100);     /* the clamps alone, and the script's moves of x and z */
    FT_CHECK(n_ret_dx > 30 && n_ret_dz > 30 && n_all_dirs > 3);
    FT_CHECK(n_bd_calls > 500 && n_bd_nz > 100); /* BDC8 reached, with a nonzero result */
    FT_CHECK(n_add106 >= 2 && n_add108 >= 1 && n_add10a >= 3); /* the adjustment's additions of nonzero corrections (the rows and the sweeps) */
    FT_CHECK(n_shifta > 50 && n_shiftb > 50);                  /* the shifts S+0x100.. and S+0x10C.. */
    FT_CHECK(n_unexp == 0);
    FT_CHECK(n_e304_in > 100 && n_e304_out > 100);
    FT_CHECK(n_big > 100 && n_empty > 10 && n_mism > 50 && n_masked > 100 && n_zero > 100);
    FT_CHECK(n_dropped < n_cases);
    memcpy(Map_box_tests, old_table, sizeof(old_table));
    memcpy(g_scratch + SP_LO, old_sc, SP_LEN);
    memcpy(ps1ram + TS_AREA, old_area, TS_AREA_LEN);
    memcpy(ps1ram + ARGS, old_args, 16);
    pc_r4_install(NULL);
}
