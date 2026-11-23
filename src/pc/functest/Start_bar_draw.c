/* DATA-OK: test fixtures, not game data. The hex literals are RAM placements, halfwords and words derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `Start_bar_draw` (src/main/game_8005ECE0.c, 548 bytes, an L2+START cell draw, m7-userpath39): Start_bar_draw(x, y, value, which). The asm is Start_bar_draw.s of the
 * matching build's split (the three stack stores below the stack pointer are no data of the game and not modelled). With p = the word at scratchpad +0x70, row = y + 2 * which, col = (8 * which + 0x90) << 8,
 * col2 = (8 * which + 0x95) << 8, in the order of the asm:
 *
 *   - quad 1 at p (a POLY_FT4, 0x28 bytes): [p] = 0x09000000 | ((p + 0x28) & 0xFFFFFF), [p+4] = 0x2C808080, x0 = x2 = x, x1 = x3 = x + value + 6, y0 = y1 = row, y2 = y3 = row + 5 (halfwords: the low 16 bits of
 *     the 32-bit sums), uv (col | 0x60), (col | 0x61), (col2 | 0x60), (col2 | 0x61) (corners 0 .. 3), +0xE = 0x3E83, +0x16 = 0xC;
 *   - quad 2 at p + 0x28 the same, x0 = x2 = x + value + 6, x1 = x3 = x + value + 10, uv (col | 0x6F), (col | 0x73), (col2 | 0x6F), (col2 | 0x73);
 *   - when which == 0 and ((y == 0x46 and value == 0x28) or (y != 0x46 and value == 0x46)) (the 32-bit compares): a sprite at p + 0x50: [+0] = 0x04000000 | link to the next 0x28 bytes, [+4] = 0x64808080,
 *     x = x + 0x18 when value == 0x46 else x + 0xA, y = y (halfwords), [+0xC] = 0x3E82F028, [+0x10] = 0x60018;
 *   - then the tail (cellquad.h).
 *
 * Expectations as for Start_buster_bar_draw.c: literal rows with complete expected images and far-store controls, the model against the C on 4000 seeded cases, the flawed models each rejected at least three times. */
#include "cellquad.h"

_Static_assert(FT_SAME_TYPE(Start_bar_draw, void(s32, s32, s32, s32)), "Start_bar_draw vs the cell draw's signature");

#define S 0x00130000u
#define DB 0x001E0000u
#define OT0 0x07654321u

enum {
    F_SPR_NOWHICH = CQ_F_TAIL + 1, /* the which == 0 test dropped */
    F_SPR_Y16,                     /* y compared as a halfword */
    F_SPR_ANY_Y,                   /* y not tested: value 0x28 or 0x46 */
    F_SPR_AND,                     /* value == 0x28 and y == 0x46 only */
    F_SPRX_SWAP,                   /* the sprite's x offsets swapped */
    F_ROW_NOWHICH,                 /* row = y + which */
    F_COL_MUL4,                    /* col = (4 * which + 0x90) << 8 */
    F_COL2_90,                     /* col2 from 0x90 */
    F_X2_7,                        /* the second quad at x + value + 7 */
    F_T0_8,                        /* the second quad's right edge at x + value + 8 */
    F_LOW_4,                       /* the lower edge at row + 4 */
    F_NFLAW
};
static const char *const flawname[F_NFLAW] = {NULL, "table head to the end", "scratchpad to the start", "last tag read before the stores", "last tag linked to the start", "table head stored raw",
                                              "sprite without the which test", "y compared as a halfword", "sprite on the value alone", "sprite on value 0x28 and y 0x46 only", "sprite x offsets swapped",
                                              "row = y + which", "col from which * 4", "col2 from 0x90", "second quad at +7", "right edge at +8", "lower edge at row + 4"};
enum { C_SPR28, C_SPR46, C_Y46V46, C_WHICH_COND, C_PLAIN, C_NEGWHICH, C_WIDE, C_Y46_OTHER, C_N };
static const char *const classname[C_N] = {"sprite y 0x46 value 0x28", "sprite value 0x46", "y 0x46 value 0x46", "which with the sprite condition", "which 0 plain", "negative which", "wide coordinate",
                                           "y 0x46 other value"};

static int cond(s32 y, s32 value) {
    return (y == 0x46 && value == 0x28) || (y != 0x46 && value == 0x46);
}
static u32 chain_bytes(const CqCase *c) {
    return (c->a[3] == 0 && cond(c->a[1], c->a[2])) ? 0x78 : 0x50;
}

static void model(const CqCase *c, int flaw, unsigned *cls) {
    u32 x = (u32)c->a[0], y = (u32)c->a[1], value = (u32)c->a[2], which = (u32)c->a[3];
    u32 start = PS1(c->start), p = start, o;
    int spr, right;
    u32 end, early, row, col, col2, t1, t0, low;

    if (flaw == F_SPR_NOWHICH)
        spr = cond(c->a[1], c->a[2]);
    else if (flaw == F_SPR_Y16)
        spr = which == 0 && (((s16)y == 0x46 && value == 0x28) || ((s16)y != 0x46 && value == 0x46));
    else if (flaw == F_SPR_ANY_Y)
        spr = which == 0 && (value == 0x28 || value == 0x46);
    else if (flaw == F_SPR_AND)
        spr = which == 0 && y == 0x46 && value == 0x28;
    else
        spr = which == 0 && cond(c->a[1], c->a[2]);
    end = start + (u32)(spr ? 0x78 : 0x50);
    early = cq_r32(RO(end - 0x28));
    row = flaw == F_ROW_NOWHICH ? y + which : y + which * 2;
    col = ((flaw == F_COL_MUL4 ? which * 4 : which * 8) + 0x90) << 8;
    col2 = ((flaw == F_COL2_90 ? which * 8 + 0x90 : which * 8 + 0x95)) << 8;
    t1 = flaw == F_X2_7 ? x + value + 7 : x + value + 6;
    t0 = flaw == F_T0_8 ? x + value + 8 : x + value + 10;
    low = flaw == F_LOW_4 ? row + 4 : row + 5;
    right = value == 0x46;

    if (which == 0 && y == 0x46 && value == 0x28)
        *cls |= 1u << C_SPR28;
    if (which == 0 && y != 0x46 && value == 0x46)
        *cls |= 1u << C_SPR46;
    if (which == 0 && y == 0x46 && value == 0x46)
        *cls |= 1u << C_Y46V46;
    if (which != 0 && cond(c->a[1], c->a[2]))
        *cls |= 1u << C_WHICH_COND;
    if (which == 0 && !cond(c->a[1], c->a[2]))
        *cls |= 1u << C_PLAIN;
    if ((s32)which < 0)
        *cls |= 1u << C_NEGWHICH;
    if ((s32)x > 0x7FFF || (s32)x < -0x8000 || (s32)y > 0x7FFF || (s32)y < -0x8000)
        *cls |= 1u << C_WIDE;
    if (which == 0 && y == 0x46 && value != 0x28 && value != 0x46)
        *cls |= 1u << C_Y46_OTHER;
    o = RO(p);
    cq_w32(o, tw_make(9, p + 0x28));
    cq_w16(o + 0x18, x);
    cq_w16(o + 0x8, x);
    cq_w16(o + 0xC, col | 0x60);
    cq_w16(o + 0x14, col | 0x61);
    cq_w16(o + 0x1C, col2 | 0x60);
    cq_w32(o + 4, 0x2C808080);
    cq_w16(o + 0x20, t1);
    cq_w16(o + 0x10, t1);
    cq_w16(o + 0x12, row);
    cq_w16(o + 0xA, row);
    cq_w16(o + 0x22, low);
    cq_w16(o + 0x1A, low);
    cq_w16(o + 0x16, 0xC);
    cq_w16(o + 0xE, 0x3E83);
    cq_w16(o + 0x24, col2 | 0x61);
    p += 0x28;
    o = RO(p);
    cq_w16(o + 0xC, col | 0x6F);
    cq_w32(o, tw_make(9, p + 0x28));
    cq_w32(o + 4, 0x2C808080);
    cq_w16(o + 0x18, t1);
    cq_w16(o + 0x8, t1);
    cq_w16(o + 0x20, t0);
    cq_w16(o + 0x10, t0);
    cq_w16(o + 0x12, row);
    cq_w16(o + 0xA, row);
    cq_w16(o + 0x22, low);
    cq_w16(o + 0x1A, low);
    cq_w16(o + 0x16, 0xC);
    cq_w16(o + 0xE, 0x3E83);
    cq_w16(o + 0x14, col | 0x73);
    cq_w16(o + 0x1C, col2 | 0x6F);
    cq_w16(o + 0x24, col2 | 0x73);
    p += 0x28;
    if (spr) {
        o = RO(p);
        cq_w32(o, tw_make(4, p + 0x28));
        cq_w32(o + 4, 0x64808080);
        if (flaw == F_SPRX_SWAP ? !right : right)
            cq_w16(o + 8, x + 0x18);
        else
            cq_w16(o + 8, x + 0xA);
        cq_w16(o + 0xA, y);
        cq_w32(o + 0xC, 0x3E82F028);
        cq_w32(o + 0x10, 0x60018);
        p += 0x28;
    }
    cq_tail(start, p, flaw, early);
}

static void call(const CqCase *c) {
    Start_bar_draw(c->a[0], c->a[1], c->a[2], c->a[3]);
}

static s32 rv(void) {
    return rng() % 8 == 0 ? rnd(-0x30000, 0x30000) : rnd(-0x200, 0x400);
}
static void pick(CqCase *c) {
    c->a[0] = rv();
    switch (rng() % 6) {
    case 0:
    case 1:
        c->a[1] = 0x46;
        break;
    case 2:
        c->a[1] = 0x46 + 0x10000 * rnd(-2, 2);
        break;
    case 3:
        c->a[1] = 0x46 + rnd(-2, 2);
        break;
    default:
        c->a[1] = rv();
        break;
    }
    switch (rng() % 5) {
    case 0:
        c->a[2] = 0x28;
        break;
    case 1:
    case 2:
        c->a[2] = 0x46;
        break;
    case 3:
        c->a[2] = 0x28 + rnd(-2, 2) + (rng() % 2 ? 0x1E : 0);
        break;
    default:
        c->a[2] = rv();
        break;
    }
    switch (rng() % 8) {
    case 0:
        c->a[3] = 1;
        break;
    case 1:
        c->a[3] = rnd(-40, 40);
        break;
    default:
        c->a[3] = 0;
        break;
    }
}

/* the rows: x, y, value, which; the placement; the words */
static const CqW w_plain[] = {
    CQ_QUAD(S, 0x09130028, 0xCB, 0x28, 0x9060, 0xF1, 0x28, 0x9061, 0xCB, 0x2D, 0x9560, 0xF1, 0x2D, 0x9561),
    CQ_QUAD(S + 0x28, 0x09654321, 0xF1, 0x28, 0x906F, 0xF5, 0x28, 0x9073, 0xF1, 0x2D, 0x956F, 0xF5, 0x2D, 0x9573),
    CQ_SCRP(PS1(S + 0x50)),
    CQ_OTW(DB, 0x07130000),
};
static const CqW w_which1[] = {
    CQ_QUAD(S, 0x09130028, 0xCB, 0x2A, 0x9860, 0xF1, 0x2A, 0x9861, 0xCB, 0x2F, 0x9D60, 0xF1, 0x2F, 0x9D61),
    CQ_QUAD(S + 0x28, 0x09654321, 0xF1, 0x2A, 0x986F, 0xF5, 0x2A, 0x9873, 0xF1, 0x2F, 0x9D6F, 0xF5, 0x2F, 0x9D73),
    CQ_SCRP(PS1(S + 0x50)),
    CQ_OTW(DB, 0x07130000),
};
static const CqW w_which2[] = {
    CQ_QUAD(S, 0x09130028, 0x0A, 0x14, 0xA060, 0x30, 0x14, 0xA061, 0x0A, 0x19, 0xA560, 0x30, 0x19, 0xA561),
    CQ_QUAD(S + 0x28, 0x09654321, 0x30, 0x14, 0xA06F, 0x34, 0x14, 0xA073, 0x30, 0x19, 0xA56F, 0x34, 0x19, 0xA573),
    CQ_SCRP(PS1(S + 0x50)),
    CQ_OTW(DB, 0x07130000),
};
/* which -19 (the boundary where the texture rows turn negative): row y - 38, col = (-152 + 0x90) << 8 = -0x800, col2 = (-152 + 0x95) << 8 = -0x300, narrowed to 0xF800 / 0xFD00 */
static const CqW w_whichm19[] = {
    CQ_QUAD(S, 0x09130028, 0xCB, 0x2A, 0xF860, 0xF1, 0x2A, 0xF861, 0xCB, 0x2F, 0xFD60, 0xF1, 0x2F, 0xFD61),
    CQ_QUAD(S + 0x28, 0x09654321, 0xF1, 0x2A, 0xF86F, 0xF5, 0x2A, 0xF873, 0xF1, 0x2F, 0xFD6F, 0xF5, 0x2F, 0xFD73),
    CQ_SCRP(PS1(S + 0x50)),
    CQ_OTW(DB, 0x07130000),
};
/* y 0x46, value 0x28: the sprite at x + 0xA */
static const CqW w_spr28[] = {
    CQ_QUAD(S, 0x09130028, 0xCB, 0x46, 0x9060, 0xF9, 0x46, 0x9061, 0xCB, 0x4B, 0x9560, 0xF9, 0x4B, 0x9561),
    CQ_QUAD(S + 0x28, 0x09130050, 0xF9, 0x46, 0x906F, 0xFD, 0x46, 0x9073, 0xF9, 0x4B, 0x956F, 0xFD, 0x4B, 0x9573),
    CQ_SPR(S + 0x50, 0x04654321, 0xD5, 0x46, 0x3E82F028, 0x60018),
    CQ_SCRP(PS1(S + 0x78)),
    CQ_OTW(DB, 0x07130000),
};
/* y 0x32, value 0x46: the sprite at x + 0x18 */
static const CqW w_spr46[] = {
    CQ_QUAD(S, 0x09130028, 0xCB, 0x32, 0x9060, 0x117, 0x32, 0x9061, 0xCB, 0x37, 0x9560, 0x117, 0x37, 0x9561),
    CQ_QUAD(S + 0x28, 0x09130050, 0x117, 0x32, 0x906F, 0x11B, 0x32, 0x9073, 0x117, 0x37, 0x956F, 0x11B, 0x37, 0x9573),
    CQ_SPR(S + 0x50, 0x04654321, 0xE3, 0x32, 0x3E82F028, 0x60018),
    CQ_SCRP(PS1(S + 0x78)),
    CQ_OTW(DB, 0x07130000),
};
/* y 0x46, value 0x46: no sprite (the y 0x46 branch wants value 0x28) */
static const CqW w_y46v46[] = {
    CQ_QUAD(S, 0x09130028, 0xCB, 0x46, 0x9060, 0x117, 0x46, 0x9061, 0xCB, 0x4B, 0x9560, 0x117, 0x4B, 0x9561),
    CQ_QUAD(S + 0x28, 0x09654321, 0x117, 0x46, 0x906F, 0x11B, 0x46, 0x9073, 0x117, 0x4B, 0x956F, 0x11B, 0x4B, 0x9573),
    CQ_SCRP(PS1(S + 0x50)),
    CQ_OTW(DB, 0x07130000),
};
/* which 1 with the sprite condition (y 0x46, value 0x28): no sprite; row 0x48, uv from 0x98 / 0x9D */
static const CqW w_which1_cond[] = {
    CQ_QUAD(S, 0x09130028, 0xCB, 0x48, 0x9860, 0xF9, 0x48, 0x9861, 0xCB, 0x4D, 0x9D60, 0xF9, 0x4D, 0x9D61),
    CQ_QUAD(S + 0x28, 0x09654321, 0xF9, 0x48, 0x986F, 0xFD, 0x48, 0x9873, 0xF9, 0x4D, 0x9D6F, 0xFD, 0x4D, 0x9D73),
    CQ_SCRP(PS1(S + 0x50)),
    CQ_OTW(DB, 0x07130000),
};
/* y 0x20046 (not 0x46 as a word), value 0x46: the sprite at x + 0x18, every halfword narrowed */
static const CqW w_wide[] = {
    CQ_QUAD(S, 0x09130028, 0xFFF0, 0x0046, 0x9060, 0x003C, 0x0046, 0x9061, 0xFFF0, 0x004B, 0x9560, 0x003C, 0x004B, 0x9561),
    CQ_QUAD(S + 0x28, 0x09130050, 0x003C, 0x0046, 0x906F, 0x0040, 0x0046, 0x9073, 0x003C, 0x004B, 0x956F, 0x0040, 0x004B, 0x9573),
    CQ_SPR(S + 0x50, 0x04654321, 0x0008, 0x0046, 0x3E82F028, 0x60018),
    CQ_SCRP(PS1(S + 0x78)),
    CQ_OTW(DB, 0x07130000),
};
static const CqW w_on_last[] = {
    CQ_QUAD(S, 0x09130028, 0xCB, 0x28, 0x9060, 0xF1, 0x28, 0x9061, 0xCB, 0x2D, 0x9560, 0xF1, 0x2D, 0x9561),
    CQ_QUAD(S + 0x28, 0x09130000, 0xF1, 0x28, 0x906F, 0xF5, 0x28, 0x9073, 0xF1, 0x2D, 0x956F, 0xF5, 0x2D, 0x9573),
    CQ_SCRP(PS1(S + 0x50)),
};
static const CqW w_on_first[] = {
    CQ_QUAD(S, 0x09130000, 0xCB, 0x28, 0x9060, 0xF1, 0x28, 0x9061, 0xCB, 0x2D, 0x9560, 0xF1, 0x2D, 0x9561),
    CQ_QUAD(S + 0x28, 0x09130028, 0xF1, 0x28, 0x906F, 0xF5, 0x28, 0x9073, 0xF1, 0x2D, 0x956F, 0xF5, 0x2D, 0x9573),
    CQ_SCRP(PS1(S + 0x50)),
};
static const CqW w_on_second[] = {
    CQ_QUAD(S, 0x09130028, 0xCB, 0x46, 0x9060, 0xF9, 0x46, 0x9061, 0xCB, 0x4B, 0x9560, 0xF9, 0x4B, 0x9561),
    CQ_QUAD(S + 0x28, 0x09130000, 0xF9, 0x46, 0x906F, 0xFD, 0x46, 0x9073, 0xF9, 0x4B, 0x956F, 0xFD, 0x4B, 0x9573),
    CQ_SPR(S + 0x50, 0x04130050, 0xD5, 0x46, 0x3E82F028, 0x60018),
    CQ_SCRP(PS1(S + 0x78)),
};

#define ROW(nm, x, y, v, wh, pl, dbv, w) {nm, {{x, y, v, wh}, S, dbv, OT0, pl}, w, CQ_N(w)}
static const CqRow rows[] = {
    ROW("which 0, plain", 0xCB, 0x28, 0x20, 0, 0, DB, w_plain),
    ROW("which 1", 0xCB, 0x28, 0x20, 1, 0, DB, w_which1),
    ROW("which 2", 0x0A, 0x10, 0x20, 2, 0, DB, w_which2),
    ROW("which -19 (negative texture rows)", 0xCB, 0x50, 0x20, -19, 0, DB, w_whichm19),
    ROW("y 0x46 value 0x28: the sprite at x + 0xA", 0xCB, 0x46, 0x28, 0, 0, DB, w_spr28),
    ROW("y 0x32 value 0x46: the sprite at x + 0x18", 0xCB, 0x32, 0x46, 0, 0, DB, w_spr46),
    ROW("y 0x46 value 0x46: no sprite", 0xCB, 0x46, 0x46, 0, 0, DB, w_y46v46),
    ROW("which 1 with the sprite condition: no sprite", 0xCB, 0x46, 0x28, 1, 0, DB, w_which1_cond),
    ROW("wide coordinates narrowed", 0x1FFF0, 0x20046, 0x46, 0, 0, DB, w_wide),
    ROW("table word on the last tag", 0xCB, 0x28, 0x20, 0, 1, S + 0x28 - CQ_OT, w_on_last),
    ROW("table word on the first tag", 0xCB, 0x28, 0x20, 0, 2, S - CQ_OT, w_on_first),
    ROW("table word on the second tag, sprite last", 0xCB, 0x46, 0x28, 0, 3, S + 0x28 - CQ_OT, w_on_second),
};

static const CqSpec spec = {"Start_bar_draw", call, model, chain_bytes, pick, F_NFLAW - 1, flawname, C_N, classname, {100, 100, 50, 50, 100, 40, 100, 50}};

void functest_Start_bar_draw(void) {
    cq_run(&spec, rows, CQ_N(rows), 0x61A2Cu);
}
