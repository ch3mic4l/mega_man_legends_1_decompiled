/* Equivalence test of the FAKEMATCH(incompatible-call) `Map_trigger_lookup` (src/main/collide_moji_hud.c): the trigger lookup of an actor record. Stage rung of
 * `build/pc/fncov/default.json` (the stop at pass 7339 after Stage_trigger_test). Its callees run for real: Map_cells_around_point, Map_tile_by_index, Map_set_probe_vector,
 * Map_part_slope_height, Map_clip_box (through the box-test table Map_box_tests), RotMatrixY and ApplyMatrixSV (the libgte HLE).
 * The expectation comes from the original asm, read instruction by instruction (Map_trigger_lookup.s of the matching build's split), record R:
 *
 *   - the 8 bytes at R+0x14 (x, y, z, pad halfwords) are the point `pos`; `mov` is a copy whose x and z halfwords get the x and z of ApplyMatrixSV(
 *     RotMatrixY(halfword R+0x56), (0, 0, -0x40)) added (16-bit, each stored back as a halfword); Map_cells_around_point(&pos, 0) lists the cells of the 2 x 2 block
 *     around pos (the count n; the list is at scratchpad 0x118); the second argument `vec` zero clears the words at scratchpad 0x124, 0x128, 0x12C, else
 *     the three words at that PS1 address go there;
 *   - the cells are walked from the last listed to the first. Each cell's tile (Map_tile_by_index, a signed halfword) is skipped when it is not positive. The tile
 *     indexes the 12-byte cell records of the table at scratchpad 0x4C; the record's word at +8 is masked with 0xFFFFFF and given the KSEG0 base and
 *     addresses a chain block whose word at +4 (record halfword +6 & 0xFFF nonzero) or +8 is the address of the box list. A list whose first entry has zero
 *     at +8 is empty (the cell is done). The record's halfwords +0, +2, +4 are the origin x, y, z;
 *   - a box entry is 0x10 bytes: halfwords x0 x1 z0 z1 (each added to origin x or z in 16 bits and stored as the test's box), the part list address at +8 and
 *     the sub-part count at +0xC; the list ends at the first following entry with zero at +8. A part is 8 bytes: y0 y1 type param. When the FIRST part's
 *     halfword at +4 is below 0x100 (unsigned) the box is skipped. Otherwise the probe is `mov` when bit 15 of that part's +6 is set, else `pos`: its 8
 *     bytes are copied to scratchpad 0xC0, and the box test Map_box_tests[(type & 0xF0) >> 4] is called with the box (four halfwords at the stack) and, in a1, the
 *     scratchpad address of the probe left by the copy (the PS1 call passes the box alone; the PC passes the address: the spy row below). Zero rejects the box;
 *   - on acceptance the sub-parts run, `cnt` of them, each: box[4] = origin y + y0 - (halfword at 0x12E) and box[5] = origin y + y1 - (halfword at 0x12C),
 *     16-bit; Map_part_slope_height(box, low byte of the part's type) (for the type bytes used here, 0..7 and 0x14..0x17, it subtracts the same two scratchpad
 *     halfwords once more and stores 0 at scratchpad 0xFE); the signed halfword at scratchpad 0xC2 (the probe's y) must lie STRICTLY between box[4] and
 *     box[5] (signed). The first sub-part that passes ends the call with the output at R's third argument: x = origin x + (x0 + x1) / 2 (signed
 *     halves, summed in 32 bits, divided toward zero), y = origin y + (y0 + y1) / 2 of THAT sub-part, z = origin z + (z0 + z1) / 2, then the halfword R+0x56,
 *     the sub-part's type >> 8 and its +6 halfword; the result is 1. No box passing leaves 0 in the last two output halfwords (x, y, z and the angle are not
 *     written) and returns 0.
 *
 * Two independent expectations per case: (1) `by_construction()`, which walks the scene description of `trigscene.h` (the test's own structs); (2) `asm_model()`,
 * which walks the bytes in `ps1ram` as the asm does (halfword and word reads at the offsets above, the 16-bit wraps). Both take the cell list from `model_cells`:
 * the 2 x 2 block rule of Map_cells_around_point (its own test, Map_cells_around_point.c, checks the function against the asm), written with floor divisions. Neither calls the C.
 * Synthetic data: one scene per case from a seeded generator (random tiles incl. zero and negative, positions on both sides of the grid, boxes whose edges fall
 * on the probe, lists chosen by +6, part types below and above 0x100, sub-parts, bit 15 of the parameter, the four quadrant headings (the HLE's table
 * is the true sine table for them), `vec` zero or three words of small signed offsets); every scratchpad byte of 0x30..0x13F and every byte of the scene,
 * the record and the output must be as predicted. The box-test table has ONE live entry per scene, [0] or [1] (both are the box test Map_clip_box in the
 * game); any other index would call address 0, which aborts the program: a wrong table index is caught that way, not by a check.
 * Not reached: table indices 2..7 (Map_clip_wall_right_top/E750 are C with their own tests but not wired into this scene; Map_clip_wall_right_bottom/ECD0/EF90/F150 are still asm), and
 * type bytes of a part other than 0..7 and 0x14..0x17 (Map_part_slope_height's ramps and diagonals have no test of their own yet): whether the stage path reaches them is
 * not measured here. A sub-part count of zero (2^32 iterations) and a probe whose cells lie beyond RAM are not run.
 * Hand mutations of the C under test that this test fails (each on a scratch copy of collide_moji_hud.c, never the expectations): the part-type bound `>= 0x100`
 * as `> 0x100` (one case, the type exactly 0x100), the probe choice by bit 15 swapped, `/ 2` of the box centre as `>> 1` (negative odd sums), the floor test
 * `box[4] < floor` as `<=`, the list choice `& 0xFFF` as `& 0xFFFF`, the cell word's mask dropped (an address beyond RAM: the program aborts), the table
 * index `>> 4` as `>> 3` (address 0: aborts), the output angle read from +0x58, `vec` ignored, mov.z moved by the x offset, the output type as the low byte,
 * box[5] reduced by the 0x12E halfword, Map_part_slope_height called with the type byte 8, the cell list read from index 0 only. `tile < 0` for `tile <= 0` is
 * equivalent (a tile of 0 is never listed here) and is not caught. */
#include "functest.h"
#include "trigscene.h"

#include "psyq/libgpu.h"
#include "r4.h"

#include <math.h>
#include <stdio.h>

typedef struct {
    s16 pos[4];
    u16 type;
    u16 param;
} Hit;

extern s16 D_80092348[1025]; /* libgte's quarter-wave table: RotMatrixY reads it, and it is zero in the test's RAM until filled */
s32 Map_trigger_lookup(u8 *rec, u32 vec, Hit *out);
s32 Map_clip_box(s16 *box, s32 unused_type);

#define REC 0x00123000u /* the actor record: 0x80 bytes used */
#define REC_WIN (REC - 0x40u)
#define REC_WLEN 0x100u
#define SP_LO 0x30u
#define SP_LEN 0x110u

/* The spy row (m7-mapcoll2, MC-Q2 user 2026-12-04): the PS1 calls the box test with the box alone (PS1_CALL_STALE_ARG), a1 still holding the
 * scratchpad address 0x1F8000C0 of the probe copy; the PC arm passes that address as the second argument. box_spy stands in the table for
 * Map_clip_box in the spy cases, counts the calls whose second argument is not SCRATCHPAD(0xC0) (or whose probe bytes there are not the
 * case's pos or mov), then runs Map_clip_box with the same arguments. Mutation: the PC arm passing 0 as a1 fails this row. */
static unsigned n_spy, n_spy_bad, spy_on;
static u8 spy_pos[8], spy_mov[8];
static s32 box_spy(s16 *box, s32 arg1) {
    const u8 *p = g_scratch + 0xC0;

    n_spy++;
    if ((u32)arg1 != (u32)SCRATCHPAD(0xC0) || (memcmp(p, spy_pos, 8) != 0 && memcmp(p, spy_mov, 8) != 0))
        n_spy_bad++;
    return Map_clip_box(box, arg1);
}

/* the box test is called through a code address in the scene's table: Map_clip_box and the spy, each at its own (made-up) address */
static const Ps1FnEntry r4_e[] = {{PS1_KSEG0_BASE + 0x4E304u, (void (*)(void))Map_clip_box}, {PS1_KSEG0_BASE + 0x4E400u, (void (*)(void))box_spy}};
static const char *const r4_n[] = {"Map_clip_box", "box_spy"};
static const Ps1FnTable r4_t = {r4_e, r4_n, 2, NULL, 0};

typedef struct {
    int orgx, orgz;
    s16 vx, vy, vz, pad;
    s16 ang;
    int vec_on;
    u32 vec[3];
    int nib;
} Case;

static u32 rng_state = 0x514FCu;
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

/* the cells of the 2 x 2 block, as Map_cells_around_point lists them: [0..n) cell numbers, in order */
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
    Hit out;
    u8 sc[0x200];   /* the scratchpad image, indexed by the scratchpad offset */
    int probe_mov;  /* the hit's probe was mov */
    int hit_sub;    /* index of the hit's sub-part */
    int hit_cellpos;/* the hit's position in the walk (0 = the last listed cell) */
    int rej_edge;   /* a box test rejected because the probe lay ON an edge */
    int skipped;    /* a box was skipped for a type below 0x100 */
    int neg_tile;   /* a tile that was not positive was skipped */
    int alt_list;   /* a record used the +6 & 0xFFF list */
    int sub_floor;  /* a sub-part failed the height test before one passed or the list ended */
    int box_rej;    /* a box test rejected */
} Exp;

static s16 s16of(s32 v) {
    return (s16)(u16)v;
}

static void m_put16(u8 *img, u32 off, u32 v) {
    u16 h = (u16)v;
    memcpy(img + off, &h, 2);
}

static void put_probe(u8 *img, const s16 *p) {
    memcpy(img + 0xC0, p, 8);
}

/* the scratchpad words vec leaves: halfwords 0x124 0x126 / 0x128 0x12A / 0x12C 0x12E */
static void m_vec(const Case *c, u8 *img) {
    int i;

    for (i = 0; i < 3; i++) {
        u32 w = c->vec_on ? c->vec[i] : 0;

        memcpy(img + 0x124 + 4 * i, &w, 4);
    }
}

static Exp by_construction(const TsScene *s, const Case *c, const Hit *out_in, const u8 *sc_in) {
    Exp e;
    s16 pos[4], mov[4], list[4];
    int n, i, rx = 0, rz = 0;
    u16 sp124, sp126, sp128, sp12A, sp12C, sp12E;

    memset(&e, 0, sizeof(e));
    memcpy(e.sc, sc_in, sizeof(e.sc));
    e.out = *out_in;
    pos[0] = c->vx;
    pos[1] = c->vy;
    pos[2] = c->vz;
    pos[3] = c->pad;
    switch ((u16)c->ang & 0xFFF) {
    case 0x000: rz = -0x40; break;
    case 0x400: rx = -0x40; break;
    case 0x800: rz = 0x40; break;
    case 0xC00: rx = 0x40; break;
    }
    mov[0] = s16of(pos[0] + rx);
    mov[1] = pos[1];
    mov[2] = s16of(pos[2] + rz);
    mov[3] = pos[3];
    memcpy(spy_pos, pos, 8); /* the two probes the spy row accepts at scratchpad 0xC0 */
    memcpy(spy_mov, mov, 8);
    m_vec(c, e.sc);
    memcpy(&sp124, e.sc + 0x124, 2);
    memcpy(&sp126, e.sc + 0x126, 2);
    memcpy(&sp128, e.sc + 0x128, 2);
    memcpy(&sp12A, e.sc + 0x12A, 2);
    memcpy(&sp12C, e.sc + 0x12C, 2);
    memcpy(&sp12E, e.sc + 0x12E, 2);
    n = model_cells(s, pos[0], pos[2], list);
    for (i = 0; i < n; i++)
        m_put16(e.sc, 0x118 + 2u * (u32)i, (u16)list[i]);
    for (i = n - 1; i >= 0; i--) {
        int tile = s->tile[list[i]], which, b;
        const TsRec *r;
        const TsList *l;

        if (tile <= 0) {
            e.neg_tile = 1;
            continue;
        }
        r = &s->rec[tile];
        which = (r->flags & 0xFFF) ? 0 : 1;
        e.alt_list |= which == 0;
        l = which == 0 ? &r->l4 : &r->l8;
        for (b = 0; b < l->nbox; b++) {
            const TsBox *x = &l->box[b];
            s16 box[6], *probe, ex0, ex1, ey0, ey1;
            int j;

            if (x->part[0].type < 0x100) {
                e.skipped = 1;
                continue;
            }
            box[0] = s16of(r->org[0] + x->x0);
            box[1] = s16of(r->org[0] + x->x1);
            box[2] = s16of(r->org[2] + x->z0);
            box[3] = s16of(r->org[2] + x->z1);
            probe = (x->part[0].param & 0x8000) ? mov : pos;
            put_probe(e.sc, probe);
            ex0 = s16of(box[0] - sp126);
            ex1 = s16of(box[1] - sp124);
            ey0 = s16of(box[2] - sp12A);
            ey1 = s16of(box[3] - sp128);
            if (!(ex0 < probe[0] && probe[0] < ex1 && ey0 < probe[2] && probe[2] < ey1)) {
                e.box_rej = 1;
                if (probe[0] == ex0 || probe[0] == ex1 || probe[2] == ey0 || probe[2] == ey1)
                    e.rej_edge = 1;
                continue;
            }
            m_put16(e.sc, 0xF0, (u16)ex0);
            m_put16(e.sc, 0xF8, (u16)ex1);
            m_put16(e.sc, 0xF4, (u16)ey0);
            m_put16(e.sc, 0xFC, (u16)ey1);
            for (j = 0; j < x->cnt; j++) {
                const TsPart *p = &x->part[j];
                s16 lo = s16of(r->org[1] + p->y0 - sp12E - sp12E);
                s16 hi = s16of(r->org[1] + p->y1 - sp12C - sp12C);
                s16 fl = probe[1];

                e.sc[0xFE] = 0;
                if (lo < fl && fl < hi) {
                    e.out.pos[0] = s16of(r->org[0] + ((s16)x->x0 + (s16)x->x1) / 2);
                    e.out.pos[1] = s16of(r->org[1] + ((s16)p->y0 + (s16)p->y1) / 2);
                    e.out.pos[2] = s16of(r->org[2] + ((s16)x->z0 + (s16)x->z1) / 2);
                    e.out.pos[3] = c->ang;
                    e.out.type = (u16)(p->type >> 8);
                    e.out.param = p->param;
                    e.ret = 1;
                    e.probe_mov = probe == mov;
                    e.hit_sub = j;
                    e.hit_cellpos = n - 1 - i;
                    return e;
                }
                e.sub_floor = 1;
            }
        }
    }
    e.out.type = 0;
    e.out.param = 0;
    e.ret = 0;
    return e;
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
static u8 *at(u32 ps1) {
    return ps1ram + (ps1 & PS1_RAM_MASK);
}

/* the asm's walk over the bytes in ps1ram, with the box test and Map_part_slope_height as the asm's callees for these inputs */
static Exp asm_model(const Case *c, const u8 *rec, const Hit *out_in, const u8 *sc_in) {
    Exp e;
    s16 list[4];
    u8 pos[8], mov[8];
    s32 n;
    u16 sp124, sp126, sp128, sp12A, sp12C, sp12E;
    s32 vx, vz;
    TsScene dummy;

    memset(&e, 0, sizeof(e));
    memcpy(e.sc, sc_in, sizeof(e.sc));
    e.out = *out_in;
    memcpy(pos, rec + 0x14, 8);
    memcpy(mov, pos, 8);
    {
        s32 rx = 0, rz = 0;
        s16 a = (s16)rd16s(rec + 0x56);

        switch ((u16)a & 0xFFF) {
        case 0x000: rz = -0x40; break;
        case 0x400: rx = -0x40; break;
        case 0x800: rz = 0x40; break;
        case 0xC00: rx = 0x40; break;
        }
        m_put16(mov, 0, rd16u(pos) + (u32)rx);
        m_put16(mov, 4, rd16u(pos + 4) + (u32)rz);
    }
    m_vec(c, e.sc);
    sp124 = (u16)rd16u(e.sc + 0x124);
    sp126 = (u16)rd16u(e.sc + 0x126);
    sp128 = (u16)rd16u(e.sc + 0x128);
    sp12A = (u16)rd16u(e.sc + 0x12A);
    sp12C = (u16)rd16u(e.sc + 0x12C);
    sp12E = (u16)rd16u(e.sc + 0x12E);
    /* the cells: the scratchpad's grid parameters and the tile table as the asm of Map_cells_around_point reads them */
    memset(&dummy, 0, sizeof(dummy));
    dummy.orgx = g_scratch[0x40];
    dummy.orgz = g_scratch[0x41];
    {
        int k;
        for (k = 0; k < TS_W * TS_H; k++)
            dummy.tile[k] = (s16)rd16s(at(rd32(g_scratch + 0x48)) + 2 * k);
    }
    vx = rd16s(pos);
    vz = rd16s(pos + 4);
    n = model_cells(&dummy, (s16)vx, (s16)vz, list);
    {
        s32 i;
        for (i = 0; i < n; i++)
            m_put16(e.sc, 0x118 + 2u * (u32)i, (u16)list[i]);
        while (n != 0) {
            s32 tile;
            const u8 *cell, *ch, *ent;
            u16 org0, org1, org2;

            n--;
            tile = rd16s(at(rd32(g_scratch + 0x48)) + 2 * list[n]);
            if (tile <= 0)
                continue;
            cell = at(rd32(g_scratch + 0x4C) + 12u * (u32)tile);
            ch = at((rd32(cell + 8) & PSX_TAG_ADDR_MASK) | PS1_KSEG0_BASE);
            ent = at((rd16u(cell + 6) & 0xFFF) ? rd32(ch + 4) : rd32(ch + 8));
            org0 = (u16)rd16u(cell + 0);
            org1 = (u16)rd16u(cell + 2);
            org2 = (u16)rd16u(cell + 4);
            if (rd32(ent + 8) == 0)
                continue;
            do {
                const u8 *part = at(rd32(ent + 8));
                s32 cnt;
                u16 box[6];

                box[0] = (u16)(org0 + rd16u(ent + 0));
                box[1] = (u16)(org0 + rd16u(ent + 2));
                box[2] = (u16)(org2 + rd16u(ent + 4));
                box[3] = (u16)(org2 + rd16u(ent + 6));
                if (rd16u(part + 4) >= 0x100) {
                    const u8 *probe = (rd16u(part + 6) & 0x8000) ? mov : pos;
                    s32 px, pz, x0, x1, y0, y1;

                    memcpy(e.sc + 0xC0, probe, 8);
                    px = rd16s(probe);
                    pz = rd16s(probe + 4);
                    x0 = (s16)(u16)(box[0] - sp126);
                    x1 = (s16)(u16)(box[1] - sp124);
                    y0 = (s16)(u16)(box[2] - sp12A);
                    y1 = (s16)(u16)(box[3] - sp128);
                    if (x0 < px && px < x1 && y0 < pz && pz < y1) {
                        const u8 *q = part + 4;

                        m_put16(e.sc, 0xF0, (u16)x0);
                        m_put16(e.sc, 0xF8, (u16)x1);
                        m_put16(e.sc, 0xF4, (u16)y0);
                        m_put16(e.sc, 0xFC, (u16)y1);
                        cnt = (s32)rd32(ent + 0xC);
                        do {
                            u16 b4 = (u16)(org1 + rd16u(part + 0) - sp12E);
                            u16 b5 = (u16)(org1 + rd16u(q - 2) - sp12C);
                            s32 floor;

                            /* Map_part_slope_height on a type byte it leaves alone: both heights lose the offsets again */
                            b4 = (u16)(b4 - sp12E);
                            b5 = (u16)(b5 - sp12C);
                            e.sc[0xFE] = 0;
                            floor = rd16s(e.sc + 0xC2);
                            if ((s16)b4 < floor && floor < (s16)b5) {
                                s32 t;

                                t = rd16s(ent + 0) + rd16s(ent + 2);
                                e.out.pos[0] = (s16)(u16)(org0 + (u32)(t / 2));
                                t = rd16s(part + 0) + rd16s(part + 2);
                                e.out.pos[1] = (s16)(u16)(org1 + (u32)(t / 2));
                                t = rd16s(ent + 4) + rd16s(ent + 6);
                                e.out.pos[2] = (s16)(u16)(org2 + (u32)(t / 2));
                                e.out.pos[3] = (s16)rd16s(rec + 0x56);
                                e.out.type = (u16)(rd16u(part + 4) >> 8);
                                e.out.param = (u16)rd16u(part + 6);
                                e.ret = 1;
                                return e;
                            }
                            q += 8;
                            part += 8;
                        } while (--cnt != 0);
                    }
                }
                ent += 0x10;
            } while (rd32(ent + 8) != 0);
        }
    }
    e.out.type = 0;
    e.out.param = 0;
    e.ret = 0;
    return e;
}

static void put_rec(const Case *c, u8 *rec) {
    memcpy(rec + 0x14, &c->vx, 2);
    memcpy(rec + 0x16, &c->vy, 2);
    memcpy(rec + 0x18, &c->vz, 2);
    memcpy(rec + 0x1A, &c->pad, 2);
    memcpy(rec + 0x56, &c->ang, 2);
}

static void gen_part(TsPart *p, int first, int nib) {
    static const u8 defaults[] = {0, 1, 2, 3, 4, 5, 6, 7, 0x14, 0x15, 0x16, 0x17, 0x56, 0x80, 0xFF};
    u32 t = rng() % 6 == 0 && first ? 0 : 1 + rng() % 255;

    p->type = (u16)((t << 8) | (first ? (nib == 0 ? (rng() % 8) : 0x14 + rng() % 4) : defaults[rng() % sizeof(defaults)]));
    p->param = (u16)rng();
    if (first && t == 0) /* below 0x100: the low byte is never used, so give it a nibble that would call an unwired table entry */
        p->type = (u16)(rng() % 3 ? 0x20 + rng() % 16 : 0xF0);
}

static void gen_list(TsList *l, const TsRec *r, const Case *c, const s16 *mov) {
    int b, j;

    l->nbox = (int)(rng() % (TS_MAXBOX + 1));
    for (b = 0; b < l->nbox; b++) {
        TsBox *x = &l->box[b];
        s32 px = rng() % 3 ? c->vx : mov[0], pz = rng() % 3 ? c->vz : mov[2], py = c->vy;

        x->x0 = (u16)(px - (s16)r->org[0] + rnd(-5, 1));
        x->x1 = (u16)(px - (s16)r->org[0] + rnd(-1, 5));
        x->z0 = (u16)(pz - (s16)r->org[2] + rnd(-5, 1));
        x->z1 = (u16)(pz - (s16)r->org[2] + rnd(-1, 5));
        x->cnt = 1 + (int)(rng() % TS_MAXPART);
        for (j = 0; j < TS_MAXPART; j++) {
            gen_part(&x->part[j], j == 0, c->nib);
            x->part[j].y0 = (u16)(py - (s16)r->org[1] + rnd(-5, 1) + (j == 0 ? 0 : rnd(-8, 8)));
            x->part[j].y1 = (u16)(py - (s16)r->org[1] + rnd(-1, 5) + (j == 0 ? 0 : rnd(-8, 8)));
        }
    }
}

static void gen_case(TsScene *s, Case *c, int mode) {
    int i, r;
    s16 mov[4];
    static const s16 angs[] = {0, 0x400, 0x800, 0xC00, 0x1400, -0x400, -0x800, 0x2800};
    static const s16 xs[] = {0x0900, 0x0A80, 0x0B00, 0x0C00, 0x0D00, 0x0E80, 0x0F00};

    memset(s, 0, sizeof(*s));
    memset(c, 0, sizeof(*c));
    c->nib = (int)(rng() & 1);
    c->orgx = 61 + (int)(rng() % 3);
    c->orgz = 61 + (int)(rng() % 3);
    s->orgx = (u8)c->orgx;
    s->orgz = (u8)c->orgz;
    c->vx = mode == 1 ? (s16)rnd(-0x800, 0x3000) : xs[rng() % 7] + (s16)(rng() % 64);
    c->vz = mode == 1 ? (s16)rnd(-0x800, 0x3000) : xs[rng() % 7] + (s16)(rng() % 64);
    c->vy = (s16)rnd(-0x200, 0x200);
    c->pad = (s16)rng();
    c->ang = angs[rng() % 8];
    c->vec_on = (int)(rng() & 1);
    for (i = 0; i < 3; i++)
        c->vec[i] = c->vec_on ? ((u32)(u16)rnd(-3, 3) << 16) | (u16)rnd(-3, 3) : 0;
    for (i = 0; i < TS_W * TS_H; i++) {
        u32 t = rng() % 20;

        s->tile[i] = t < 5 ? 0 : t < 7 ? (s16)-(1 + (int)(rng() % 3)) : (s16)(1 + (int)(rng() % TS_MAXREC));
    }
    {
        s16 rx = 0, rz = 0;

        switch ((u16)c->ang & 0xFFF) {
        case 0x000: rz = -0x40; break;
        case 0x400: rx = -0x40; break;
        case 0x800: rz = 0x40; break;
        case 0xC00: rx = 0x40; break;
        }
        mov[0] = (s16)(c->vx + rx);
        mov[2] = (s16)(c->vz + rz);
    }
    for (r = 1; r <= TS_MAXREC; r++) {
        TsRec *q = &s->rec[r];

        q->org[0] = (u16)rnd(-200, 200);
        q->org[1] = (u16)rnd(-200, 200);
        q->org[2] = (u16)rnd(-200, 200);
        q->flags = (u16)(rng() % 3 == 0 ? (rng() & 0xF000) : (rng() | 1) & 0xF0FF);
        q->hi = (u8)(rng() % 3 ? 0x80 : (rng() & 0xFF));
        gen_list(&q->l4, q, c, mov);
        gen_list(&q->l8, q, c, mov);
    }
    s->table[c->nib] = spy_on ? PS1_FN_ADDR(box_spy) : PS1_FN_ADDR(Map_clip_box);
}

static unsigned n_cases, n_hit, n_miss, n_mov, n_pos, n_sub, n_sub0, n_cell0, n_cell1, n_edge, n_skip, n_neg, n_alt, n_floor, n_rej, n_vec;

static void run_case(int mode) {
    static TsScene s;
    static Case c;
    static u8 sc0[SP_LEN];
    u8 *rec = ps1ram + REC;
    static u8 area_before[TS_AREA_LEN], rec_before[REC_WLEN];
    u8 scimg[0x200];
    Hit out, out0;
    Exp a, b;
    u32 old_table[8];
    s32 ret;
    unsigned k;
    int ok;

    gen_case(&s, &c, mode);
    memcpy(old_table, Map_box_tests, sizeof(old_table));
    for (k = 0; k < SP_LEN; k++)
        sc0[k] = (u8)rng();
    memcpy(g_scratch + SP_LO, sc0, SP_LEN);
    for (k = 0; k < REC_WLEN; k++)
        ps1ram[REC_WIN + k] = (u8)rng();
    put_rec(&c, rec);
    {
        u32 vec = 0;

        if (c.vec_on) {
            ts_put32(TS_VEC + 0, 0); /* the words go in after ts_write (it clears the area) */
            vec = PS1_KSEG0_BASE + TS_VEC;
        }
        ts_write(&s);
        if (c.vec_on) {
            ts_put32(TS_VEC + 0, c.vec[0]);
            ts_put32(TS_VEC + 4, c.vec[1]);
            ts_put32(TS_VEC + 8, c.vec[2]);
        }
        memcpy(area_before, ps1ram + TS_AREA, TS_AREA_LEN);
        memcpy(rec_before, ps1ram + REC_WIN, REC_WLEN);
        memset(scimg, 0, sizeof(scimg));
        memcpy(scimg + SP_LO, g_scratch + SP_LO, SP_LEN); /* the inputs ts_write put in the scratchpad are part of the image */
        for (k = 0; k < sizeof(out); k++)
            ((u8 *)&out)[k] = (u8)rng();
        out0 = out;
        a = by_construction(&s, &c, &out0, scimg);
        b = asm_model(&c, rec, &out0, scimg);
        ret = Map_trigger_lookup(rec, vec, &out);
    }
    ok = ret == a.ret && memcmp(&out, &a.out, sizeof(out)) == 0;
    if (!ok)
        fprintf(stderr, "Map_trigger_lookup case %u: by construction: ret %d want %d, out type 0x%X want 0x%X\n", n_cases, ret, a.ret, out.type, a.out.type);
    FT_CHECK(ok);
    ok = ret == b.ret && memcmp(&out, &b.out, sizeof(out)) == 0;
    if (!ok)
        fprintf(stderr, "Map_trigger_lookup case %u: asm model: ret %d want %d\n", n_cases, ret, b.ret);
    FT_CHECK(ok);
    ok = memcmp(g_scratch + SP_LO, a.sc + SP_LO, SP_LEN) == 0;
    if (!ok)
        for (k = SP_LO; k < SP_LO + SP_LEN; k++)
            if (g_scratch[k] != a.sc[k]) {
                fprintf(stderr, "Map_trigger_lookup case %u: scratchpad 0x%X: got 0x%02X, want 0x%02X\n", n_cases, k, g_scratch[k], a.sc[k]);
                break;
            }
    FT_CHECK(ok);
    FT_CHECK(memcmp(a.sc + SP_LO, b.sc + SP_LO, SP_LEN) == 0 && a.ret == b.ret && memcmp(&a.out, &b.out, sizeof(Hit)) == 0); /* the two models agree */
    FT_CHECK(memcmp(ps1ram + TS_AREA, area_before, TS_AREA_LEN) == 0); /* the scene is only read */
    FT_CHECK(memcmp(ps1ram + REC_WIN, rec_before, REC_WLEN) == 0);     /* so is the record */

    n_cases++;
    if (a.ret) {
        n_hit++;
        n_mov += a.probe_mov;
        n_pos += !a.probe_mov;
        n_sub += a.hit_sub > 0;
        n_sub0 += a.hit_sub == 0;
        n_cell0 += a.hit_cellpos == 0;
        n_cell1 += a.hit_cellpos > 0;
    } else {
        n_miss++;
    }
    n_edge += a.rej_edge;
    n_skip += a.skipped;
    n_neg += a.neg_tile;
    n_alt += a.alt_list;
    n_floor += a.sub_floor;
    n_rej += a.box_rej;
    n_vec += c.vec_on;
    memcpy(Map_box_tests, old_table, sizeof(old_table));
}

void functest_Map_trigger_lookup(void) {
    int i;
    s16 old_table[1025];
    u8 old_sc[SP_LEN], old_area[TS_AREA_LEN], old_rec[REC_WLEN];

    pc_r4_install(&r4_t);
    memcpy(old_table, D_80092348, sizeof(old_table));
    memcpy(old_sc, g_scratch + SP_LO, SP_LEN);
    memcpy(old_area, ps1ram + TS_AREA, TS_AREA_LEN);
    memcpy(old_rec, ps1ram + REC_WIN, REC_WLEN);
    for (i = 0; i <= 1024; i++)
        D_80092348[i] = (s16)lround(4096.0 * sin((double)i * 2.0 * M_PI / 4096.0));
    for (i = 0; i < 3000; i++)
        run_case(0);
    for (i = 0; i < 1500; i++)
        run_case(1); /* positions in and out of the grid */
    spy_on = 1;
    for (i = 0; i < 1500; i++)
        run_case(0); /* the spy row: the PC arm's second argument is the probe copy's address */
    spy_on = 0;
    FT_CHECK(n_spy > 100 && n_spy_bad == 0);
    /* every named case was reached (the by-construction walk counts them) */
    FT_CHECK(n_hit > 100 && n_miss > 100);
    FT_CHECK(n_mov > 20 && n_pos > 20);   /* both probes */
    FT_CHECK(n_sub > 10 && n_sub0 > 10);  /* a later sub-part and the first */
    FT_CHECK(n_cell0 > 10 && n_cell1 > 5); /* the last listed cell and an earlier one */
    FT_CHECK(n_edge > 10);                /* a probe on a box edge is rejected (strict tests) */
    FT_CHECK(n_skip > 10 && n_neg > 10 && n_alt > 10 && n_floor > 10 && n_rej > 10 && n_vec > 10);
    memcpy(D_80092348, old_table, sizeof(old_table));
    memcpy(g_scratch + SP_LO, old_sc, SP_LEN);
    memcpy(ps1ram + TS_AREA, old_area, TS_AREA_LEN);
    memcpy(ps1ram + REC_WIN, old_rec, REC_WLEN);
    pc_r4_install(NULL);
}
