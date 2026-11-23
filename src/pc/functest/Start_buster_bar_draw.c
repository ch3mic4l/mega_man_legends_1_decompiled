/* DATA-OK: test fixtures, not game data. The hex literals are RAM placements, halfwords and words derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `Start_buster_bar_draw` (src/main/game_8005ECE0.c, 444 bytes, a START-DOWN cell draw, m7-userpath39): Start_buster_bar_draw(x, y, value, flag). The asm is Start_buster_bar_draw.s of the
 * matching build's split (the stack store of s0 below the stack pointer is no data of the game and not modelled). In its order, with p = the word at scratchpad +0x70:
 *
 *   - quad 1 at p (a POLY_FT4, 0x28 bytes): [p] = 0x09000000 | ((p + 0x28) & 0xFFFFFF), [p+4] = 0x2C808080, x0 = x2 = x, x1 = x3 = x + value, y0 = y1 = y, y2 = y3 = y + 8 (all halfwords: the low
 *     16 bits of the 32-bit sums), uv 0x9048 / 0x9049 / 0x9848 / 0x9849 (corners 0 .. 3), +0xE = 0x3E83, +0x16 = 0xC;
 *   - quad 2 at p + 0x28 the same, x0 = x2 = x + value, x1 = x3 = x + value + 4, uv 0x904C / 0x9050 / 0x984C / 0x9850;
 *   - when flag != 0 (the whole word) and value == 0x58: a sprite at p + 0x50: [+0] = 0x04000000 | link to the next 0x28 bytes, [+4] = 0x64808080, x = x + 0x18, y = y (halfwords), [+0xC] = 0x3E82F828,
 *     [+0x10] = 0x80028;
 *   - then the tail (cellquad.h): the last tag word (end - 0x28) gets the link of the table head, scratchpad +0x70 = end, the table head gets the link to p; both through the display buffer D_80098934.
 *
 * Expectations: the literal rows below (complete expected images: the entry image plus exactly the row's words; the far-store controls), the model against the C on 4000 seeded cases (the whole RAM and
 * scratchpad compared; the table word apart, on the last tag, the first tag, the second tag), the flawed models, each rejected at least three times. */
#include "cellquad.h"

_Static_assert(FT_SAME_TYPE(Start_buster_bar_draw, void(s32, s32, s32, s32)), "Start_buster_bar_draw vs the cell draw's signature");

#define S 0x00130000u
#define DB 0x001E0000u
#define OT0 0x07654321u

enum {
    F_SPR_ANY = CQ_F_TAIL + 1, /* the sprite when flag != 0, whatever the value */
    F_SPR_VAL,                 /* the sprite when value == 0x58, whatever the flag */
    F_SPR_FLAG1,               /* flag == 1 instead of != 0 */
    F_WIDTH_PLUS1,             /* the second quad starts at x + value + 1 */
    F_Y_PLUS7,                 /* the lower corners at y + 7 */
    F_SPR_X10,                 /* the sprite at x + 0x10 */
    F_LEN8,                    /* the first quad's tag length 8 */
    F_UV_SWAP,                 /* quad 1's corners 1 and 2 swapped */
    F_X_NARROW8,               /* the x halfwords narrowed to 8 bits */
    F_NFLAW
};
static const char *const flawname[F_NFLAW] = {NULL, "table head to the end", "scratchpad to the start", "last tag read before the stores", "last tag linked to the start", "table head stored raw",
                                              "sprite whenever the flag is set", "sprite whenever the value is 0x58", "flag == 1", "second quad at x + value + 1", "lower corners at y + 7",
                                              "sprite at x + 0x10", "tag length 8", "corners 1 and 2 swapped", "x narrowed to 8 bits"};
enum { C_SPR, C_FLAG_NOVAL, C_VAL_NOFLAG, C_NEITHER, C_NEGX, C_FLAG1_SPR, C_WIDE, C_N };
static const char *const classname[C_N] = {"sprite", "flag, other value", "0x58, no flag", "neither", "negative x", "flag 1 with sprite", "wide coordinate"};

static u32 chain_bytes(const CqCase *c) {
    return (c->a[3] != 0 && c->a[2] == 0x58) ? 0x78 : 0x50;
}

static void model(const CqCase *c, int flaw, unsigned *cls) {
    u32 x = (u32)c->a[0], y = (u32)c->a[1], value = (u32)c->a[2], flag = (u32)c->a[3];
    u32 start = PS1(c->start), p = start, o;
    int spr = flaw == F_SPR_ANY ? flag != 0 : flaw == F_SPR_VAL ? value == 0x58 : flaw == F_SPR_FLAG1 ? (flag == 1 && value == 0x58) : (flag != 0 && value == 0x58);
    u32 end = start + (u32)(spr ? 0x78 : 0x50);
    u32 early = cq_r32(RO(end - 0x28));
    u32 xv = x + value, xl = flaw == F_WIDTH_PLUS1 ? x + value + 1 : x + value;
    u32 yl = flaw == F_Y_PLUS7 ? y + 7 : y + 8;
    u32 xs = flaw == F_X_NARROW8 ? (x & 0xFF) : x;

    if (flag != 0 && value == 0x58)
        *cls |= 1u << C_SPR;
    if (flag != 0 && value != 0x58)
        *cls |= 1u << C_FLAG_NOVAL;
    if (flag == 0 && value == 0x58)
        *cls |= 1u << C_VAL_NOFLAG;
    if (flag == 0 && value != 0x58)
        *cls |= 1u << C_NEITHER;
    if ((s32)x < 0)
        *cls |= 1u << C_NEGX;
    if (flag == 1 && value == 0x58)
        *cls |= 1u << C_FLAG1_SPR;
    if ((s32)x > 0x7FFF || (s32)x < -0x8000 || (s32)y > 0x7FFF || (s32)y < -0x8000)
        *cls |= 1u << C_WIDE;
    o = RO(p);
    cq_w32(o, tw_make(flaw == F_LEN8 ? 8 : 9, p + 0x28));
    cq_w16(o + 0x18, xs);
    cq_w16(o + 0x8, xs);
    cq_w16(o + 0xC, 0x9048);
    cq_w16(o + 0x14, flaw == F_UV_SWAP ? 0x9848 : 0x9049);
    cq_w16(o + 0x1C, flaw == F_UV_SWAP ? 0x9049 : 0x9848);
    cq_w32(o + 4, 0x2C808080);
    cq_w16(o + 0x20, xv);
    cq_w16(o + 0x10, xv);
    cq_w16(o + 0x12, y);
    cq_w16(o + 0xA, y);
    cq_w16(o + 0x22, yl);
    cq_w16(o + 0x1A, yl);
    cq_w16(o + 0x16, 0xC);
    cq_w16(o + 0xE, 0x3E83);
    cq_w16(o + 0x24, 0x9849);
    p += 0x28;
    o = RO(p);
    cq_w32(o, tw_make(9, p + 0x28));
    cq_w16(o + 0xC, 0x904C);
    cq_w16(o + 0x14, 0x9050);
    cq_w16(o + 0x1C, 0x984C);
    cq_w32(o + 4, 0x2C808080);
    cq_w16(o + 0x18, xl);
    cq_w16(o + 0x8, xl);
    cq_w16(o + 0x20, x + value + 4);
    cq_w16(o + 0x10, x + value + 4);
    cq_w16(o + 0x12, y);
    cq_w16(o + 0xA, y);
    cq_w16(o + 0x22, yl);
    cq_w16(o + 0x1A, yl);
    cq_w16(o + 0x16, 0xC);
    cq_w16(o + 0xE, 0x3E83);
    cq_w16(o + 0x24, 0x9850);
    p += 0x28;
    if (spr) {
        o = RO(p);
        cq_w32(o, tw_make(4, p + 0x28));
        cq_w32(o + 4, 0x64808080);
        cq_w16(o + 8, flaw == F_SPR_X10 ? x + 0x10 : x + 0x18);
        cq_w16(o + 0xA, y);
        cq_w32(o + 0xC, 0x3E82F828);
        cq_w32(o + 0x10, 0x80028);
        p += 0x28;
    }
    cq_tail(start, p, flaw, early);
}

static void call(const CqCase *c) {
    Start_buster_bar_draw(c->a[0], c->a[1], c->a[2], c->a[3]);
}

static s32 rv(void) {
    return rng() % 8 == 0 ? rnd(-0x30000, 0x30000) : rnd(-0x200, 0x400);
}
static void pick(CqCase *c) {
    c->a[0] = rv();
    c->a[1] = rv();
    switch (rng() % 4) {
    case 0:
    case 1:
        c->a[2] = 0x58;
        break;
    case 2:
        c->a[2] = 0x58 + rnd(-2, 2);
        break;
    default:
        c->a[2] = rv();
        break;
    }
    switch (rng() % 5) {
    case 0:
    case 1:
        c->a[3] = 0;
        break;
    case 2:
        c->a[3] = 1;
        break;
    case 3:
        c->a[3] = rnd(-3, 3);
        break;
    default:
        c->a[3] = (s32)rng();
        break;
    }
}

/* the rows: x, y, value, flag; the placement; the words */
static const CqW w_plain[] = {
    CQ_QUAD(S, 0x09130028, 0xA4, 0x9E, 0x9048, 0xC4, 0x9E, 0x9049, 0xA4, 0xA6, 0x9848, 0xC4, 0xA6, 0x9849),
    CQ_QUAD(S + 0x28, 0x09654321, 0xC4, 0x9E, 0x904C, 0xC8, 0x9E, 0x9050, 0xC4, 0xA6, 0x984C, 0xC8, 0xA6, 0x9850),
    CQ_SCRP(PS1(S + 0x50)),
    CQ_OTW(DB, 0x07130000),
};
static const CqW w_spr[] = {
    CQ_QUAD(S, 0x09130028, 0xA4, 0xB2, 0x9048, 0xFC, 0xB2, 0x9049, 0xA4, 0xBA, 0x9848, 0xFC, 0xBA, 0x9849),
    CQ_QUAD(S + 0x28, 0x09130050, 0xFC, 0xB2, 0x904C, 0x100, 0xB2, 0x9050, 0xFC, 0xBA, 0x984C, 0x100, 0xBA, 0x9850),
    CQ_SPR(S + 0x50, 0x04654321, 0xBC, 0xB2, 0x3E82F828, 0x80028),
    CQ_SCRP(PS1(S + 0x78)),
    CQ_OTW(DB, 0x07130000),
};
static const CqW w_flag_only[] = {
    CQ_QUAD(S, 0x09130028, 0xA4, 0xB2, 0x9048, 0xFC, 0xB2, 0x9049, 0xA4, 0xBA, 0x9848, 0xFC, 0xBA, 0x9849),
    CQ_QUAD(S + 0x28, 0x09654321, 0xFC, 0xB2, 0x904C, 0x100, 0xB2, 0x9050, 0xFC, 0xBA, 0x984C, 0x100, 0xBA, 0x9850),
    CQ_SCRP(PS1(S + 0x50)),
    CQ_OTW(DB, 0x07130000),
};
static const CqW w_flag3[] = {
    CQ_QUAD(S, 0x09130028, 0xA4, 0xC6, 0x9048, 0xD4, 0xC6, 0x9049, 0xA4, 0xCE, 0x9848, 0xD4, 0xCE, 0x9849),
    CQ_QUAD(S + 0x28, 0x09654321, 0xD4, 0xC6, 0x904C, 0xD8, 0xC6, 0x9050, 0xD4, 0xCE, 0x984C, 0xD8, 0xCE, 0x9850),
    CQ_SCRP(PS1(S + 0x50)),
    CQ_OTW(DB, 0x07130000),
};
static const CqW w_wide[] = {
    CQ_QUAD(S, 0x09130028, 0xFFF0, 0x0005, 0x9048, 0x0048, 0x0005, 0x9049, 0xFFF0, 0x000D, 0x9848, 0x0048, 0x000D, 0x9849),
    CQ_QUAD(S + 0x28, 0x09130050, 0x0048, 0x0005, 0x904C, 0x004C, 0x0005, 0x9050, 0x0048, 0x000D, 0x984C, 0x004C, 0x000D, 0x9850),
    CQ_SPR(S + 0x50, 0x04654321, 0x0008, 0x0005, 0x3E82F828, 0x80028),
    CQ_SCRP(PS1(S + 0x78)),
    CQ_OTW(DB, 0x07130000),
};
/* the table word is the second quad's tag (the last tag): the tail writes it back, then the head */
static const CqW w_on_last[] = {
    CQ_QUAD(S, 0x09130028, 0xA4, 0x9E, 0x9048, 0xC4, 0x9E, 0x9049, 0xA4, 0xA6, 0x9848, 0xC4, 0xA6, 0x9849),
    CQ_QUAD(S + 0x28, 0x09130000, 0xC4, 0x9E, 0x904C, 0xC8, 0x9E, 0x9050, 0xC4, 0xA6, 0x984C, 0xC8, 0xA6, 0x9850),
    CQ_SCRP(PS1(S + 0x50)),
};
/* the table word is the first quad's tag: the last tag takes its link (the second quad), the head then links to the first quad */
static const CqW w_on_first[] = {
    CQ_QUAD(S, 0x09130000, 0xA4, 0x9E, 0x9048, 0xC4, 0x9E, 0x9049, 0xA4, 0xA6, 0x9848, 0xC4, 0xA6, 0x9849),
    CQ_QUAD(S + 0x28, 0x09130028, 0xC4, 0x9E, 0x904C, 0xC8, 0x9E, 0x9050, 0xC4, 0xA6, 0x984C, 0xC8, 0xA6, 0x9850),
    CQ_SCRP(PS1(S + 0x50)),
};
/* the table word is the second quad's tag, the sprite is the last: the sprite takes the second quad's link, the head then links to the first quad */
static const CqW w_on_second[] = {
    CQ_QUAD(S, 0x09130028, 0xA4, 0xB2, 0x9048, 0xFC, 0xB2, 0x9049, 0xA4, 0xBA, 0x9848, 0xFC, 0xBA, 0x9849),
    CQ_QUAD(S + 0x28, 0x09130000, 0xFC, 0xB2, 0x904C, 0x100, 0xB2, 0x9050, 0xFC, 0xBA, 0x984C, 0x100, 0xBA, 0x9850),
    CQ_SPR(S + 0x50, 0x04130050, 0xBC, 0xB2, 0x3E82F828, 0x80028),
    CQ_SCRP(PS1(S + 0x78)),
};

#define ROW(nm, x, y, v, f, pl, dbv, w) {nm, {{x, y, v, f}, S, dbv, OT0, pl}, w, CQ_N(w)}
static const CqRow rows[] = {
    ROW("plain, no flag", 0xA4, 0x9E, 0x20, 0, 0, DB, w_plain),
    ROW("flag and 0x58: the sprite", 0xA4, 0xB2, 0x58, 1, 0, DB, w_spr),
    ROW("0x58 without the flag", 0xA4, 0xB2, 0x58, 0, 0, DB, w_flag_only),
    ROW("flag 3, other value", 0xA4, 0xC6, 0x30, 3, 0, DB, w_flag3),
    ROW("wide coordinates narrowed, flag 2", 0x1FFF0, 0x20005, 0x58, 2, 0, DB, w_wide),
    ROW("table word on the last tag", 0xA4, 0x9E, 0x20, 0, 1, S + 0x28 - CQ_OT, w_on_last),
    ROW("table word on the first tag", 0xA4, 0x9E, 0x20, 0, 2, S - CQ_OT, w_on_first),
    ROW("table word on the second tag, sprite last", 0xA4, 0xB2, 0x58, 1, 3, S + 0x28 - CQ_OT, w_on_second),
};

static const CqSpec spec = {"Start_buster_bar_draw", call, model, chain_bytes, pick, F_NFLAW - 1, flawname, C_N, classname, {100, 100, 100, 100, 100, 100, 100}};

void functest_Start_buster_bar_draw(void) {
    cq_run(&spec, rows, CQ_N(rows), 0x61C50u);
}
