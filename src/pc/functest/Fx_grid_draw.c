/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, table placements, masks and expected values derived by hand from the asm (the rows by a second, independent derivation). */
/* Equivalence test of the FUNCTIONAL `Fx_grid_draw` (src/main/game_80064060.c, 1,040 bytes, entry 1 of the screen-effect handler table Screen_fx_handlers, START-L2-CROSS's stop, m7-userpath45): the handler of an
 * EffectRec (include/gamehelpers.h) that draws a grid of item sprites from a table of 16-byte FxItemEntry and links the chain into the display buffer's ordering table. The asm is Fx_grid_draw.s of the
 * matching build's split, in the order of its accesses (r = the record, tb = the word r+8, a PS1 address of the entries; S = the word at scratchpad +0x70):
 *
 *   - the head packet at S: [S+4] = 0xE100000C, [S] = 0x02000000, [S+8] = 0, [S] = ((S+0x28) & 0xFFFFFF) | 0x02000000; the sprites are 0x28 bytes apart, p = S + 0x28 at first;
 *   - for each entry e (the first one always, the next only while its signed halfword at +0 is not negative, i.e. while its byte +1 is not): cell = the byte e+0, f = the signed halfword e+2;
 *     [p] = ((p+0x28) & 0xFFFFFF) | 0x04000000, [p+4] = 0x64808080, [p+8] = (cell % 6 * 0x2C + (s16)e[4] + 0x22) | ((cell / 6 * 0x28 + (s16)e[6] + 0x3C) << 16) (the low part not masked: a negative
 *     one fills the high half with ones), [p+0x10] = e[0xC]; then a = Sce_flag_test(f), b = Sce_flag_test(f + 1), c = Sce_flag_test(f + 2), sum = a + b + c (always three calls), the mode m = the SIGNED
 *     byte e+1, and a texture word t into [p+0xC] with the sprite kept (p += 0x28), or no texture and the sprite dropped (overwritten by the next, its other stores stay):
 *       0: a != 0 -> e[8]; else the fallback 0x3C484080;  13: a != 0 -> e[8]; else dropped;
 *       1: sum != 0 -> e[8], else the fallback;  2: sum != 0 -> e[8], else dropped;  3: sum != 0 -> e[8] + (sum - 1) * 8, else dropped;  4: sum != 0 -> e[8] + ((sum - 1) << 5), else the fallback;
 *       5, 7: n = the byte Game_start_count (5) or Game_start_count_limit (7); a != 0 and n >= 10 -> e[8] + (n / 10) * 8, else dropped;  6, 8: n likewise (6: C1B8C, 8: C1B8D); a != 0 -> e[8] + (n % 10) * 8, else dropped;
 *       9..12: n = (signed byte Player_headgear_setting | Player_start_setting_flags & 2 | Player_start_setting_flags & 1 | signed byte D_800B531C); a != 0 and n != 0 -> e[8], else dropped;  any other mode (negative, 14 and up): dropped;
 *   - the link: last = p - 0x28; tag = [last]; i = the SIGNED byte r+5; db = D_80098934; ot = [db + 0x70 + 4 i]; [last] = (tag & 0xFF000000) | (ot & 0xFFFFFF); then r+5 and the table word are
 *     read AGAIN; the scratchpad word +0x70 = p; [db + 0x70 + 4 i] = (the word & 0xFF000000) | (S & 0xFFFFFF).
 *
 * The one callee is Sce_flag_test (the scene flag query), replaced by a recording stand-in through ft_hook_Sce_flag_test: it answers fv[n & 63] and logs n, so the arguments and their order are checked.
 * The chain, the record, the table and the display buffer sit apart from each other and from the globals (the game never overlaps them either).
 * Expectations: (1) the literal rows (hand-derived words): the complete image (the whole RAM and scratchpad) = the entry image plus exactly the row's stores, for the C and for `model()` (the asm in its
 * order of access), plus the call log; the far-store controls (RAM +0x1F0010, scratchpad +0x1F00) must be rejected; (2) the model against the C on seeded random cases (1 to 12 entries, every cell
 * byte and mode byte, random offsets, answers of the flag query from -2 to 3, the globals at their edges, signed slot bytes): the whole images and the call logs equal; (3) the flawed models F_*
 * (each reads, tests or stores the way a careless reading of the asm would), each differing from the C on at least three runs. Tag words are made on local temporaries only through the libgpu
 * accessors (tagword.h, C6). */
#include "chain.h"
#include "fullmem.h"

#include "gamehelpers.h"
#include "memmap.h"
#include "psyq/libgpu.h"
#include "scene.h"
#include "tagword.h"
#include "wraps.h"

_Static_assert(FT_SAME_TYPE(Fx_grid_draw, KindFn), "Fx_grid_draw vs the screen-effect handler type KindFn");
_Static_assert(FT_SAME_TYPE(Fx_grid_draw, void(EffectRec *)), "Fx_grid_draw vs void(EffectRec *)");

#define OFF_DBP 0x00098934u /* D_80098934 */
#define OFF_C8C 0x000C1B8Cu /* Game_start_count */
#define OFF_C8D 0x000C1B8Du /* Game_start_count_limit */
#define OFF_31A 0x000B531Au /* Player_headgear_setting */
#define OFF_31B 0x000B531Bu /* Player_start_setting_flags */
#define OFF_31C 0x000B531Cu /* D_800B531C */
#define OT_BASE 0x70u       /* the ordering table of the display buffer */
#define SCR_PTR 0x70u       /* the scratchpad's primitive pointer */
#define STEP 0x28u          /* the distance of two packets */
#define FALLBACK 0x3C484080u
#define ROW_START 0x00124000u
#define ROW_REC 0x00123000u
#define ROW_TBL 0x00125000u
#define DB0 0x001E0000u
#define FLAG0 0x100u        /* the rows' flag numbers: 0x100 + 4 * entry */
#define MAXUNDO 4000u
#define MAXENT 12u
#define MAXCALL 128u
#define CASES 2400u
#define FLAWED_CASES 400u

#define PS1(off) ((u32)PS1_KSEG0_BASE | (off))
#define RO(addr) ((addr) & 0x1FFFFFu)

/* the deliberately flawed models */
enum {
    F_NONE,
    F_CELL_DIV5,    /* cell / 5 */
    F_COL_43,       /* the column step 0x2B */
    F_ROW_41,       /* the row step 0x29 */
    F_X_21,         /* x offset 0x21 */
    F_Y_3B,         /* y offset 0x3B */
    F_NO_DX,        /* dx not added */
    F_NO_DY,        /* dy not added */
    F_DX_U16,       /* dx as an unsigned halfword */
    F_X_MASK,       /* x masked to 16 bits (a negative one no longer clobbers the y) */
    F_CELL_S8,      /* the cell byte signed */
    F_SWAP_XY,      /* x in the high half */
    F_MODE_U7,      /* the mode byte & 0x7F (a negative first entry becomes a mode) */
    F_MODE_MASK,    /* the mode & 0xF */
    F_END_GT,       /* the loop goes on while the next halfword is > 0 */
    F_FIRST_CHECK,  /* the end test before the first entry too */
    F_M0_NOFB,      /* mode 0 without its flag: dropped */
    F_M0_SUM,       /* mode 0 tests the sum */
    F_M13_FB,       /* mode 13 without its flag: the fallback */
    F_M1_FIRST,     /* mode 1 tests the first answer */
    F_M1_NOFB,      /* mode 1 sum 0: dropped */
    F_M2_FIRST,     /* mode 2 tests the first answer */
    F_M3_NOM1,      /* mode 3: sum * 8 */
    F_M3_STEP4,     /* mode 3: (sum - 1) * 4 */
    F_M3_FIRST,     /* mode 3 tests the first answer */
    F_M4_SHIFT4,    /* mode 4: << 4 */
    F_M4_NOM1,      /* mode 4: sum << 5 */
    F_M4_NOFB,      /* mode 4 sum 0: dropped */
    F_M5_LT9,       /* mode 5: n >= 9 */
    F_M5_DIV9,      /* mode 5: n / 9 */
    F_M5_NOFLAG,    /* mode 5 ignores its flag */
    F_M5_SWAP,      /* modes 5 and 7 take the other counter */
    F_M6_MOD9,      /* mode 6: n % 9 */
    F_M6_SWAP,      /* modes 6 and 8 take the other counter */
    F_M6_LT10,      /* mode 6 also needs n >= 10 */
    F_M9_BIT7,      /* mode 9 tests bit 7 only */
    F_M10_BIT1,     /* mode 10 tests bit 1 */
    F_M11_BIT2,     /* mode 11 tests bit 2 */
    F_M12_FROM_A,   /* mode 12 reads Player_headgear_setting */
    F_M9_NOFLAG,    /* modes 9..12 ignore their flag */
    F_SUM2,         /* the sum of the first two answers only */
    F_SUM_ABS,      /* the sum of the answers' magnitudes */
    F_FLAG_PLUS,    /* the three queries f, f + 1, f + 3 */
    F_FLAG_U16,     /* the flag number as an unsigned halfword */
    F_CALLS_LAZY,   /* the queries only when the mode needs them (mode 5..12 only the first) */
    F_KEEP_ADV,     /* a dropped sprite advances too */
    F_FB_WORD,      /* the fallback 0x3C484081 */
    F_CODE,         /* the colour word 0x65808080 */
    F_LEN5,         /* the sprite tag length 5 */
    F_HEAD_CODE,    /* 0xE100000D */
    F_HEAD_NO_ZERO, /* [S+8] not cleared */
    F_HEAD_LEN3,    /* the head tag length 3 */
    F_SIZE_SKIP,    /* the size word not copied */
    F_OT_IDX_U8,    /* the slot index unsigned */
    F_OT_IDX0,      /* the slot index 0 */
    F_TAG_HEAD,     /* the chain's last tag taken from the head packet */
    F_OT_END,       /* the ordering table word gets the end, not the start */
    F_SCR_START,    /* the scratchpad pointer set to the start */
    F_NO_SCR,       /* the scratchpad pointer not updated */
    F_TEX_NOADD,    /* modes 3..8: the offset not added */
    F_NFLAW
};
static int flaw;
#define FL(n) (flaw == (n))

typedef struct {
    u8 cell;
    s8 mode;
    s16 flag, dx, dy;
    u32 tex, size;
} Ent;

typedef struct {
    u32 start, rec, tbl, db; /* RAM offsets */
    s8 slot;
    u32 ot;                  /* the ordering table word of the slot */
    u8 b8c, b8d, b31a, b31b, b31c;
    unsigned n;              /* entries before the terminator */
    Ent e[MAXENT + 1];
    s32 fv[64];              /* the flag query's answers */
} Case;

typedef struct {
    unsigned iters, kept, dropped, kept_m[16], dropped_m[16], fallback, neg_first, many, sumzero_flag, negsum, clobber, negy, wrap;
    int aborted;
} Stat;

static Case cur;
static FmImg im_base, im_entry, im_m, im_c, im_want;
static unsigned fx_fail, rej[F_NFLAW], flawruns[F_NFLAW], n_far, n_far_ok, n_cases, n_bad, n_calls_bad;
static Stat tot;

/* the flag query stand-ins: the C's (hooked) and the model's */
static s32 fv_now[64];
static u32 clog[MAXCALL], mlog[MAXCALL];
static unsigned ncl, nml;
static s32 hook_flag(u32 n) {
    if (ncl < MAXCALL)
        clog[ncl] = n;
    ncl++;
    return fv_now[n & 63];
}
static s32 model_flag(u32 n) {
    if (nml < MAXCALL)
        mlog[nml] = n;
    nml++;
    return fv_now[n & 63];
}

static u32 rd32(u32 off) {
    u32 v;

    memcpy(&v, ps1ram + off, 4);
    return v;
}
static u32 rd16(u32 off) {
    u16 v;

    memcpy(&v, ps1ram + off, 2);
    return v;
}
static u32 rd8(u32 off) {
    return ps1ram[off];
}
static u32 rds32(u32 off) {
    u32 v;

    memcpy(&v, g_scratch + off, 4);
    return v;
}

/* the model's stores are logged with the old word, so a flawed run can be undone without reloading the 2 MiB image */
typedef struct {
    int scr;
    u32 off, old;
} Undo;
static Undo ulog[MAXUNDO];
static unsigned un;
static int ulog_on;
static unsigned undo_over;
static Undo good[MAXUNDO];
static unsigned ngood;

static void log_old(int scr, u32 off) {
    if (!ulog_on)
        return;
    if (un >= MAXUNDO) {
        undo_over++;
        return;
    }
    ulog[un].scr = scr;
    ulog[un].off = off & ~3u;
    ulog[un].old = scr ? rds32(off & ~3u) : rd32(off & ~3u);
    un++;
}
static void w32(u32 off, u32 v) {
    log_old(0, off);
    memcpy(ps1ram + off, &v, 4);
}
static void ws32(u32 off, u32 v) {
    log_old(1, off);
    memcpy(g_scratch + off, &v, 4);
}
static void undo_all(void) {
    while (un > 0) {
        un--;
        if (ulog[un].scr)
            memcpy(g_scratch + ulog[un].off, &ulog[un].old, 4);
        else
            memcpy(ps1ram + ulog[un].off, &ulog[un].old, 4);
    }
}

/* ---- the model: the asm in its order of access ---- */
static s32 qabs(s32 v) {
    return v < 0 ? -v : v;
}

static void model(Stat *st) {
    u32 tbl = RO(rd32(cur.rec + 8));
    u32 start = rds32(SCR_PTR);
    u32 a1 = start + STEP, p, last, tag, ot, db, ent, otw;
    s32 mi, mi1;
    unsigned guard = 0;

    st->aborted = 0;
    w32(RO(start) + 4, FL(F_HEAD_CODE) ? 0xE100000Du : 0xE100000Cu);
    w32(RO(start), tw_make(2, 0));
    if (!FL(F_HEAD_NO_ZERO))
        w32(RO(start) + 8, 0);
    w32(RO(start), tw_make(FL(F_HEAD_LEN3) ? 3 : 2, a1));
    p = a1;
    ent = tbl;
    if (!(FL(F_FIRST_CHECK) && (s16)rd16(ent) < 0)) {
        do {
            u32 h = rd16(ent);
            s32 cell = FL(F_CELL_S8) ? (s32)(s8)h : (s32)(h & 0xFF);
            s32 m = FL(F_MODE_U7) ? (s32)((h >> 8) & 0x7F) : (s32)(s8)(h >> 8);
            u32 fl = FL(F_FLAG_U16) ? rd16(ent + 2) : (u32)(s32)(s16)rd16(ent + 2);
            s32 dx = FL(F_DX_U16) ? (s32)rd16(ent + 4) : (s32)(s16)rd16(ent + 4);
            s32 dy = (s32)(s16)rd16(ent + 6);
            s32 x, y, a, b, c, sum, n = 0;
            u32 pos, t = 0, tx;
            int keep = 1;

            if (++guard > 64) {
                st->aborted = 1;
                return;
            }
            if (FL(F_MODE_MASK))
                m &= 0xF;
            w32(RO(p), tw_make(FL(F_LEN5) ? 5 : 4, p + STEP));
            w32(RO(p) + 4, FL(F_CODE) ? 0x65808080u : 0x64808080u);
            x = (cell % 6) * (FL(F_COL_43) ? 0x2B : 0x2C) + (FL(F_NO_DX) ? 0 : dx) + (FL(F_X_21) ? 0x21 : 0x22);
            y = (FL(F_CELL_DIV5) ? cell / 5 : cell / 6) * (FL(F_ROW_41) ? 0x29 : 0x28) + (FL(F_NO_DY) ? 0 : dy) + (FL(F_Y_3B) ? 0x3B : 0x3C);
            if (FL(F_X_MASK))
                x &= 0xFFFF;
            pos = FL(F_SWAP_XY) ? ((u32)y | ((u32)x << 16)) : ((u32)x | ((u32)y << 16));
            w32(RO(p) + 8, pos);
            if (!FL(F_SIZE_SKIP))
                w32(RO(p) + 0x10, rd32(ent + 12));
            a = model_flag(fl);
            if (FL(F_CALLS_LAZY) && m >= 5 && m <= 12) {
                b = c = 0;
            } else {
                b = model_flag(fl + 1);
                c = model_flag(fl + (FL(F_FLAG_PLUS) ? 3u : 2u));
            }
            sum = (s32)((u32)a + (u32)b + (u32)c);
            if (FL(F_SUM2))
                sum = (s32)((u32)a + (u32)b);
            if (FL(F_SUM_ABS))
                sum = qabs(a) + qabs(b) + qabs(c);
            tx = rd32(ent + 8);
            switch (m) {
            case 0:
                if (FL(F_M0_SUM) ? sum != 0 : a != 0)
                    t = tx;
                else if (FL(F_M0_NOFB))
                    keep = 0;
                else
                    t = FALLBACK;
                break;
            case 13:
                if (a != 0)
                    t = tx;
                else if (FL(F_M13_FB))
                    t = FALLBACK;
                else
                    keep = 0;
                break;
            case 1:
                if (FL(F_M1_FIRST) ? a != 0 : sum != 0)
                    t = tx;
                else if (FL(F_M1_NOFB))
                    keep = 0;
                else
                    t = FALLBACK;
                break;
            case 2:
                if (FL(F_M2_FIRST) ? a != 0 : sum != 0)
                    t = tx;
                else
                    keep = 0;
                break;
            case 3:
                if (FL(F_M3_FIRST) ? a != 0 : sum != 0) {
                    t = tx + (FL(F_TEX_NOADD) ? 0u : FL(F_M3_NOM1) ? (u32)sum * 8u : ((u32)sum - 1u) * (FL(F_M3_STEP4) ? 4u : 8u));
                    if (sum < 1)
                        st->negsum++;
                } else {
                    keep = 0;
                }
                break;
            case 4:
                if (sum != 0) {
                    t = tx + (FL(F_TEX_NOADD) ? 0u : FL(F_M4_NOM1) ? (u32)sum << 5 : ((u32)sum - 1u) << (FL(F_M4_SHIFT4) ? 4 : 5));
                    if (sum < 1)
                        st->negsum++;
                } else if (FL(F_M4_NOFB)) {
                    keep = 0;
                } else {
                    t = FALLBACK;
                }
                break;
            case 5:
            case 7:
                n = ((m == 5) != FL(F_M5_SWAP)) ? (s32)rd8(OFF_C8C) : (s32)rd8(OFF_C8D);
                if ((FL(F_M5_NOFLAG) || a != 0) && n >= (FL(F_M5_LT9) ? 9 : 10))
                    t = tx + (FL(F_TEX_NOADD) ? 0u : (u32)(n / (FL(F_M5_DIV9) ? 9 : 10)) * 8u);
                else
                    keep = 0;
                break;
            case 6:
            case 8:
                n = ((m == 6) != FL(F_M6_SWAP)) ? (s32)rd8(OFF_C8C) : (s32)rd8(OFF_C8D);
                if (a != 0 && (!FL(F_M6_LT10) || n >= 10))
                    t = tx + (FL(F_TEX_NOADD) ? 0u : (u32)(n % (FL(F_M6_MOD9) ? 9 : 10)) * 8u);
                else
                    keep = 0;
                break;
            case 9:
            case 10:
            case 11:
            case 12:
                if (m == 9)
                    n = FL(F_M9_BIT7) ? (s32)(rd8(OFF_31A) & 0x80u) : (s32)(s8)rd8(OFF_31A);
                else if (m == 10)
                    n = (s32)(rd8(OFF_31B) & (FL(F_M10_BIT1) ? 1u : 2u));
                else if (m == 11)
                    n = (s32)(rd8(OFF_31B) & (FL(F_M11_BIT2) ? 2u : 1u));
                else
                    n = FL(F_M12_FROM_A) ? (s32)(s8)rd8(OFF_31A) : (s32)(s8)rd8(OFF_31C);
                if ((FL(F_M9_NOFLAG) || a != 0) && n != 0)
                    t = tx;
                else
                    keep = 0;
                break;
            default:
                keep = 0;
                break;
            }
            if (FL(F_FB_WORD) && t == FALLBACK)
                t = FALLBACK + 1;
            if (keep)
                w32(RO(p) + 0xC, t);
            if (keep || FL(F_KEEP_ADV))
                p += STEP;
            st->iters++;
            if (keep) {
                st->kept++;
                st->kept_m[m & 15]++;
                st->fallback += t == FALLBACK;
            } else {
                st->dropped++;
                st->dropped_m[m & 15]++;
            }
            if (m < 0 && st->iters == 1)
                st->neg_first++;
            if (cell >= 42 && dx < -0x100)
                st->clobber++;
            if (dy + (cell / 6) * 0x28 + 0x3C < 0)
                st->negy++;
            ent += 16;
        } while (FL(F_END_GT) ? (s16)rd16(ent) > 0 : (s16)rd16(ent) >= 0);
    }
    last = p - STEP;
    tag = rd32(RO(FL(F_TAG_HEAD) ? start : last));
    mi = FL(F_OT_IDX_U8) ? (s32)rd8(cur.rec + 5) : (s32)(s8)rd8(cur.rec + 5);
    if (FL(F_OT_IDX0))
        mi = 0;
    mi1 = mi;
    db = RO(rd32(OFF_DBP));
    ot = rd32(db + OT_BASE + 4 * (u32)mi);
    w32(RO(FL(F_TAG_HEAD) ? start : last), tw_relink(tag, ot));
    mi = FL(F_OT_IDX_U8) ? (s32)rd8(cur.rec + 5) : (s32)(s8)rd8(cur.rec + 5);
    if (FL(F_OT_IDX0))
        mi = 0;
    (void)mi1;
    otw = rd32(db + OT_BASE + 4 * (u32)mi);
    if (!FL(F_NO_SCR))
        ws32(SCR_PTR, FL(F_SCR_START) ? start : p);
    w32(db + OT_BASE + 4 * (u32)mi, tw_link_to(otw, FL(F_OT_END) ? p : start));
}

/* ---- running both ---- */
static void put_ent(u32 at, const Ent *e) {
    u16 h;

    ps1ram[at] = e->cell;
    ps1ram[at + 1] = (u8)e->mode;
    h = (u16)e->flag;
    memcpy(ps1ram + at + 2, &h, 2);
    h = (u16)e->dx;
    memcpy(ps1ram + at + 4, &h, 2);
    h = (u16)e->dy;
    memcpy(ps1ram + at + 6, &h, 2);
    memcpy(ps1ram + at + 8, &e->tex, 4);
    memcpy(ps1ram + at + 12, &e->size, 4);
}

static void setup_case(const Case *c) {
    unsigned i;
    u32 v, otat;

    fm_load(&im_base);
    ps1ram[c->rec + 5] = (u8)c->slot;
    v = PS1(c->tbl);
    memcpy(ps1ram + c->rec + 8, &v, 4);
    for (i = 0; i <= c->n; i++)
        put_ent(c->tbl + 16 * i, &c->e[i]);
    ps1ram[OFF_C8C] = c->b8c;
    ps1ram[OFF_C8D] = c->b8d;
    ps1ram[OFF_31A] = c->b31a;
    ps1ram[OFF_31B] = c->b31b;
    ps1ram[OFF_31C] = c->b31c;
    v = PS1(c->db);
    memcpy(ps1ram + OFF_DBP, &v, 4);
    v = PS1(c->start);
    memcpy(g_scratch + SCR_PTR, &v, 4);
    otat = c->db + OT_BASE + 4 * (u32)(s32)c->slot;
    memcpy(ps1ram + otat, &c->ot, 4);
    memcpy(fv_now, c->fv, sizeof(fv_now));
}

/* the aborted flag: the model ran away (a garbled table), the case is dropped */
static int run_both(const Case *c, Stat *st) {
    cur = *c;
    setup_case(c);
    fm_save(&im_entry);
    memset(st, 0, sizeof(*st));
    un = 0;
    nml = 0;
    ulog_on = 1;
    model(st);
    ulog_on = 0;
    if (st->aborted) {
        undo_all();
        return 0;
    }
    fm_save(&im_m);
    memcpy(good, ulog, sizeof(Undo) * un);
    ngood = un;
    un = 0;
    fm_load(&im_entry);
    ncl = 0;
    ft_hook_Sce_flag_test = hook_flag;
    Fx_grid_draw(PS1_P(EffectRec, PS1(c->rec)));
    ft_hook_Sce_flag_test = NULL;
    fm_save(&im_c);
    fm_load(&im_entry);
    return 1;
}

/* the call logs of the C and of the (good) model must agree: same count, same arguments in the same order */
static int calls_agree(void) {
    unsigned k;

    if (ncl != nml || ncl > MAXCALL)
        return 0;
    for (k = 0; k < ncl; k++)
        if (clog[k] != mlog[k])
            return 0;
    return 1;
}

static int run_flawed(int f) {
    Stat junk;
    unsigned k, keep_ncl = nml, i;
    u32 keep_log[MAXCALL];
    int diff = 0;

    memcpy(keep_log, mlog, sizeof(keep_log));
    flaw = f;
    memset(&junk, 0, sizeof(junk));
    un = 0;
    nml = 0;
    ulog_on = 1;
    model(&junk);
    ulog_on = 0;
    flaw = F_NONE;
    if (junk.aborted)
        diff = 1; /* a runaway where the C stops is a difference too */
    if (nml != ncl)
        diff = 1;
    for (i = 0; i < nml && i < ncl && i < MAXCALL && !diff; i++)
        diff = mlog[i] != clog[i];
    for (k = 0; k < un && !diff; k++) {
        u32 live, want;

        if (ulog[k].scr) {
            memcpy(&live, g_scratch + ulog[k].off, 4);
            memcpy(&want, im_c.scr + ulog[k].off, 4);
        } else {
            memcpy(&live, ps1ram + ulog[k].off, 4);
            memcpy(&want, im_c.ram + ulog[k].off, 4);
        }
        diff = live != want;
    }
    for (k = 0; k < ngood && !diff; k++) {
        u32 live, want;

        if (good[k].scr) {
            memcpy(&live, g_scratch + good[k].off, 4);
            memcpy(&want, im_c.scr + good[k].off, 4);
        } else {
            memcpy(&live, ps1ram + good[k].off, 4);
            memcpy(&want, im_c.ram + good[k].off, 4);
        }
        diff = live != want;
    }
    undo_all();
    memcpy(mlog, keep_log, sizeof(keep_log));
    nml = keep_ncl;
    flawruns[f]++;
    if (diff)
        rej[f]++;
    return diff;
}

/* ---- the literal rows ---- */
typedef struct {
    u8 cell;
    s8 mode;
    s16 dx, dy;
    u32 tex, size;
} REnt;
typedef struct {
    u32 rel, v;
} Wd; /* a word of the image: ROW_START + rel */
typedef struct {
    const char *name;
    s8 slot;
    u32 ot;
    unsigned n;
    REnt e[3];
    s32 fv[12]; /* the answers for the flags 0x100 + 4 * entry + 0..2 */
    u8 g[5];    /* Game_start_count, Game_start_count_limit, Player_headgear_setting, Player_start_setting_flags, D_800B531C */
    Wd w[24];
    u32 end_rel;
    u32 ot_v;
} Row;

static const Row rows[] = {
    {"mode 0 with its flag: the entry's texture word (cell 7: column 1, row 1)", 2, 0x07123456, 1, {{7, 0, 16, 32, 0x11111111, 0x22222222}}, {1, 0, 0}, {0, 0, 0, 0, 0},
     {{0x00, 0x02124028}, {0x04, 0xE100000C}, {0x08, 0x00000000}, {0x28, 0x04123456}, {0x2C, 0x64808080}, {0x30, 0x0084005E}, {0x34, 0x11111111}, {0x38, 0x22222222}}, 0x50, 0x07124000},
    {"mode 0 without its flag: the fallback texture word 0x3C484080", 2, 0x07123456, 1, {{0, 0, 0, 0, 0x11111111, 0x22222222}}, {0, 1, 1}, {0, 0, 0, 0, 0},
     {{0x00, 0x02124028}, {0x04, 0xE100000C}, {0x08, 0x00000000}, {0x28, 0x04123456}, {0x2C, 0x64808080}, {0x30, 0x003C0022}, {0x34, 0x3C484080}, {0x38, 0x22222222}}, 0x50, 0x07124000},
    {"mode 13 with its flag", 2, 0x07123456, 1, {{1, 13, 0, 0, 0x11111111, 0x22222222}}, {1, 0, 0}, {0, 0, 0, 0, 0},
     {{0x00, 0x02124028}, {0x04, 0xE100000C}, {0x08, 0x00000000}, {0x28, 0x04123456}, {0x2C, 0x64808080}, {0x30, 0x003C004E}, {0x34, 0x11111111}, {0x38, 0x22222222}}, 0x50, 0x07124000},
    {"mode 13 without its flag: skipped (the head is the last packet)", 2, 0x07123456, 1, {{1, 13, 0, 0, 0x11111111, 0x22222222}}, {0, 1, 1}, {0, 0, 0, 0, 0},
     {{0x00, 0x02123456}, {0x04, 0xE100000C}, {0x08, 0x00000000}, {0x28, 0x04124050}, {0x2C, 0x64808080}, {0x30, 0x003C004E}, {0x38, 0x22222222}}, 0x28, 0x07124000},
    {"mode 1: the sum of the three flags is 1", 2, 0x07123456, 1, {{2, 1, 0, 0, 0x11111111, 0x22222222}}, {0, 0, 1}, {0, 0, 0, 0, 0},
     {{0x00, 0x02124028}, {0x04, 0xE100000C}, {0x08, 0x00000000}, {0x28, 0x04123456}, {0x2C, 0x64808080}, {0x30, 0x003C007A}, {0x34, 0x11111111}, {0x38, 0x22222222}}, 0x50, 0x07124000},
    {"mode 1: the sum is 0: the fallback", 2, 0x07123456, 1, {{2, 1, 0, 0, 0x11111111, 0x22222222}}, {0, 0, 0}, {0, 0, 0, 0, 0},
     {{0x00, 0x02124028}, {0x04, 0xE100000C}, {0x08, 0x00000000}, {0x28, 0x04123456}, {0x2C, 0x64808080}, {0x30, 0x003C007A}, {0x34, 0x3C484080}, {0x38, 0x22222222}}, 0x50, 0x07124000},
    {"mode 2: the sum is 0: skipped", 2, 0x07123456, 1, {{3, 2, 0, 0, 0x11111111, 0x22222222}}, {0, 0, 0}, {0, 0, 0, 0, 0},
     {{0x00, 0x02123456}, {0x04, 0xE100000C}, {0x08, 0x00000000}, {0x28, 0x04124050}, {0x2C, 0x64808080}, {0x30, 0x003C00A6}, {0x38, 0x22222222}}, 0x28, 0x07124000},
    {"mode 2: the sum is 2: the entry's texture word", 2, 0x07123456, 1, {{3, 2, 0, 0, 0x11111111, 0x22222222}}, {1, 0, 1}, {0, 0, 0, 0, 0},
     {{0x00, 0x02124028}, {0x04, 0xE100000C}, {0x08, 0x00000000}, {0x28, 0x04123456}, {0x2C, 0x64808080}, {0x30, 0x003C00A6}, {0x34, 0x11111111}, {0x38, 0x22222222}}, 0x50, 0x07124000},
    {"mode 3: the sum is 3: the texture word + 2 * 8", 2, 0x07123456, 1, {{4, 3, 0, 0, 0x11111111, 0x22222222}}, {1, 1, 1}, {0, 0, 0, 0, 0},
     {{0x00, 0x02124028}, {0x04, 0xE100000C}, {0x08, 0x00000000}, {0x28, 0x04123456}, {0x2C, 0x64808080}, {0x30, 0x003C00D2}, {0x34, 0x11111121}, {0x38, 0x22222222}}, 0x50, 0x07124000},
    {"mode 3: the sum is 1: the texture word + 0", 2, 0x07123456, 1, {{4, 3, 0, 0, 0x11111111, 0x22222222}}, {0, 1, 0}, {0, 0, 0, 0, 0},
     {{0x00, 0x02124028}, {0x04, 0xE100000C}, {0x08, 0x00000000}, {0x28, 0x04123456}, {0x2C, 0x64808080}, {0x30, 0x003C00D2}, {0x34, 0x11111111}, {0x38, 0x22222222}}, 0x50, 0x07124000},
    {"mode 3: the sum is 0: skipped", 2, 0x07123456, 1, {{4, 3, 0, 0, 0x11111111, 0x22222222}}, {0, 0, 0}, {0, 0, 0, 0, 0},
     {{0x00, 0x02123456}, {0x04, 0xE100000C}, {0x08, 0x00000000}, {0x28, 0x04124050}, {0x2C, 0x64808080}, {0x30, 0x003C00D2}, {0x38, 0x22222222}}, 0x28, 0x07124000},
    {"mode 4: the sum is 2: the texture word + 1 * 32", 2, 0x07123456, 1, {{5, 4, 0, 0, 0x11111111, 0x22222222}}, {1, 1, 0}, {0, 0, 0, 0, 0},
     {{0x00, 0x02124028}, {0x04, 0xE100000C}, {0x08, 0x00000000}, {0x28, 0x04123456}, {0x2C, 0x64808080}, {0x30, 0x003C00FE}, {0x34, 0x11111131}, {0x38, 0x22222222}}, 0x50, 0x07124000},
    {"mode 4: the sum is 3: the texture word + 2 * 32", 2, 0x07123456, 1, {{5, 4, 0, 0, 0x11111111, 0x22222222}}, {1, 1, 1}, {0, 0, 0, 0, 0},
     {{0x00, 0x02124028}, {0x04, 0xE100000C}, {0x08, 0x00000000}, {0x28, 0x04123456}, {0x2C, 0x64808080}, {0x30, 0x003C00FE}, {0x34, 0x11111151}, {0x38, 0x22222222}}, 0x50, 0x07124000},
    {"mode 4: the sum is 0: the fallback", 2, 0x07123456, 1, {{5, 4, 0, 0, 0x11111111, 0x22222222}}, {0, 0, 0}, {0, 0, 0, 0, 0},
     {{0x00, 0x02124028}, {0x04, 0xE100000C}, {0x08, 0x00000000}, {0x28, 0x04123456}, {0x2C, 0x64808080}, {0x30, 0x003C00FE}, {0x34, 0x3C484080}, {0x38, 0x22222222}}, 0x50, 0x07124000},
    {"mode 5, count Game_start_count 37, flag 1: the texture word + 3 * 8", 2, 0x07123456, 1, {{6, 5, 0, 0, 0x11111111, 0x22222222}}, {1, 0, 0}, {37, 99, 0, 0, 0},
     {{0x00, 0x02124028}, {0x04, 0xE100000C}, {0x08, 0x00000000}, {0x28, 0x04123456}, {0x2C, 0x64808080}, {0x30, 0x00640022}, {0x34, 0x11111129}, {0x38, 0x22222222}}, 0x50, 0x07124000},
    {"mode 5, count 9: skipped (below 10)", 2, 0x07123456, 1, {{6, 5, 0, 0, 0x11111111, 0x22222222}}, {1, 0, 0}, {9, 99, 0, 0, 0},
     {{0x00, 0x02123456}, {0x04, 0xE100000C}, {0x08, 0x00000000}, {0x28, 0x04124050}, {0x2C, 0x64808080}, {0x30, 0x00640022}, {0x38, 0x22222222}}, 0x28, 0x07124000},
    {"mode 5, count 255, no flag: skipped", 2, 0x07123456, 1, {{6, 5, 0, 0, 0x11111111, 0x22222222}}, {0, 1, 1}, {255, 99, 0, 0, 0},
     {{0x00, 0x02123456}, {0x04, 0xE100000C}, {0x08, 0x00000000}, {0x28, 0x04124050}, {0x2C, 0x64808080}, {0x30, 0x00640022}, {0x38, 0x22222222}}, 0x28, 0x07124000},
    {"mode 7 takes Game_start_count_limit (99): the texture word + 9 * 8", 2, 0x07123456, 1, {{6, 7, 0, 0, 0x11111111, 0x22222222}}, {1, 0, 0}, {37, 99, 0, 0, 0},
     {{0x00, 0x02124028}, {0x04, 0xE100000C}, {0x08, 0x00000000}, {0x28, 0x04123456}, {0x2C, 0x64808080}, {0x30, 0x00640022}, {0x34, 0x11111159}, {0x38, 0x22222222}}, 0x50, 0x07124000},
    {"mode 6, count Game_start_count 37: the texture word + 7 * 8", 2, 0x07123456, 1, {{8, 6, 0, 0, 0x11111111, 0x22222222}}, {1, 0, 0}, {37, 99, 0, 0, 0},
     {{0x00, 0x02124028}, {0x04, 0xE100000C}, {0x08, 0x00000000}, {0x28, 0x04123456}, {0x2C, 0x64808080}, {0x30, 0x0064007A}, {0x34, 0x11111149}, {0x38, 0x22222222}}, 0x50, 0x07124000},
    {"mode 6, count 5 (below 10 still draws): the texture word + 5 * 8", 2, 0x07123456, 1, {{8, 6, 0, 0, 0x11111111, 0x22222222}}, {1, 0, 0}, {5, 99, 0, 0, 0},
     {{0x00, 0x02124028}, {0x04, 0xE100000C}, {0x08, 0x00000000}, {0x28, 0x04123456}, {0x2C, 0x64808080}, {0x30, 0x0064007A}, {0x34, 0x11111139}, {0x38, 0x22222222}}, 0x50, 0x07124000},
    {"mode 8 takes Game_start_count_limit (99): the texture word + 9 * 8", 2, 0x07123456, 1, {{8, 8, 0, 0, 0x11111111, 0x22222222}}, {1, 0, 0}, {37, 99, 0, 0, 0},
     {{0x00, 0x02124028}, {0x04, 0xE100000C}, {0x08, 0x00000000}, {0x28, 0x04123456}, {0x2C, 0x64808080}, {0x30, 0x0064007A}, {0x34, 0x11111159}, {0x38, 0x22222222}}, 0x50, 0x07124000},
    {"mode 6 without its flag: skipped", 2, 0x07123456, 1, {{8, 6, 0, 0, 0x11111111, 0x22222222}}, {0, 1, 1}, {37, 99, 0, 0, 0},
     {{0x00, 0x02123456}, {0x04, 0xE100000C}, {0x08, 0x00000000}, {0x28, 0x04124050}, {0x2C, 0x64808080}, {0x30, 0x0064007A}, {0x38, 0x22222222}}, 0x28, 0x07124000},
    {"mode 9: Player_headgear_setting = 0x80 (a negative byte, nonzero): kept", 2, 0x07123456, 1, {{9, 9, 0, 0, 0x11111111, 0x22222222}}, {1, 0, 0}, {0, 0, 128, 0, 0},
     {{0x00, 0x02124028}, {0x04, 0xE100000C}, {0x08, 0x00000000}, {0x28, 0x04123456}, {0x2C, 0x64808080}, {0x30, 0x006400A6}, {0x34, 0x11111111}, {0x38, 0x22222222}}, 0x50, 0x07124000},
    {"mode 9: Player_headgear_setting = 0: skipped", 2, 0x07123456, 1, {{9, 9, 0, 0, 0x11111111, 0x22222222}}, {1, 0, 0}, {0, 0, 0, 255, 255},
     {{0x00, 0x02123456}, {0x04, 0xE100000C}, {0x08, 0x00000000}, {0x28, 0x04124050}, {0x2C, 0x64808080}, {0x30, 0x006400A6}, {0x38, 0x22222222}}, 0x28, 0x07124000},
    {"mode 10: Player_start_setting_flags = 1 (bit 2 clear): skipped", 2, 0x07123456, 1, {{9, 10, 0, 0, 0x11111111, 0x22222222}}, {1, 0, 0}, {0, 0, 255, 1, 255},
     {{0x00, 0x02123456}, {0x04, 0xE100000C}, {0x08, 0x00000000}, {0x28, 0x04124050}, {0x2C, 0x64808080}, {0x30, 0x006400A6}, {0x38, 0x22222222}}, 0x28, 0x07124000},
    {"mode 10: Player_start_setting_flags = 2: kept", 2, 0x07123456, 1, {{9, 10, 0, 0, 0x11111111, 0x22222222}}, {1, 0, 0}, {0, 0, 0, 2, 0},
     {{0x00, 0x02124028}, {0x04, 0xE100000C}, {0x08, 0x00000000}, {0x28, 0x04123456}, {0x2C, 0x64808080}, {0x30, 0x006400A6}, {0x34, 0x11111111}, {0x38, 0x22222222}}, 0x50, 0x07124000},
    {"mode 11: Player_start_setting_flags = 2 (bit 1 clear): skipped", 2, 0x07123456, 1, {{9, 11, 0, 0, 0x11111111, 0x22222222}}, {1, 0, 0}, {0, 0, 255, 2, 255},
     {{0x00, 0x02123456}, {0x04, 0xE100000C}, {0x08, 0x00000000}, {0x28, 0x04124050}, {0x2C, 0x64808080}, {0x30, 0x006400A6}, {0x38, 0x22222222}}, 0x28, 0x07124000},
    {"mode 11: Player_start_setting_flags = 1: kept", 2, 0x07123456, 1, {{9, 11, 0, 0, 0x11111111, 0x22222222}}, {1, 0, 0}, {0, 0, 0, 1, 0},
     {{0x00, 0x02124028}, {0x04, 0xE100000C}, {0x08, 0x00000000}, {0x28, 0x04123456}, {0x2C, 0x64808080}, {0x30, 0x006400A6}, {0x34, 0x11111111}, {0x38, 0x22222222}}, 0x50, 0x07124000},
    {"mode 12: D_800B531C = 0xFF: kept", 2, 0x07123456, 1, {{10, 12, 0, 0, 0x11111111, 0x22222222}}, {1, 0, 0}, {0, 0, 0, 0, 255},
     {{0x00, 0x02124028}, {0x04, 0xE100000C}, {0x08, 0x00000000}, {0x28, 0x04123456}, {0x2C, 0x64808080}, {0x30, 0x006400D2}, {0x34, 0x11111111}, {0x38, 0x22222222}}, 0x50, 0x07124000},
    {"mode 12: D_800B531C = 0 but flag 1: skipped", 2, 0x07123456, 1, {{10, 12, 0, 0, 0x11111111, 0x22222222}}, {1, 0, 0}, {255, 255, 255, 255, 0},
     {{0x00, 0x02123456}, {0x04, 0xE100000C}, {0x08, 0x00000000}, {0x28, 0x04124050}, {0x2C, 0x64808080}, {0x30, 0x006400D2}, {0x38, 0x22222222}}, 0x28, 0x07124000},
    {"mode 9 without its flag: skipped", 2, 0x07123456, 1, {{9, 9, 0, 0, 0x11111111, 0x22222222}}, {0, 1, 1}, {0, 0, 128, 0, 0},
     {{0x00, 0x02123456}, {0x04, 0xE100000C}, {0x08, 0x00000000}, {0x28, 0x04124050}, {0x2C, 0x64808080}, {0x30, 0x006400A6}, {0x38, 0x22222222}}, 0x28, 0x07124000},
    {"mode 14 is not special: skipped", 2, 0x07123456, 1, {{1, 14, 0, 0, 0x11111111, 0x22222222}}, {1, 1, 1}, {0, 0, 0, 0, 0},
     {{0x00, 0x02123456}, {0x04, 0xE100000C}, {0x08, 0x00000000}, {0x28, 0x04124050}, {0x2C, 0x64808080}, {0x30, 0x003C004E}, {0x38, 0x22222222}}, 0x28, 0x07124000},
    {"mode 127: skipped", 2, 0x07123456, 1, {{1, 127, 0, 0, 0x11111111, 0x22222222}}, {1, 1, 1}, {0, 0, 0, 0, 0},
     {{0x00, 0x02123456}, {0x04, 0xE100000C}, {0x08, 0x00000000}, {0x28, 0x04124050}, {0x2C, 0x64808080}, {0x30, 0x003C004E}, {0x38, 0x22222222}}, 0x28, 0x07124000},
    {"a negative mode in the first entry: skipped (still processed once)", 2, 0x07123456, 1, {{1, -1, 0, 0, 0x11111111, 0x22222222}}, {1, 1, 1}, {0, 0, 0, 0, 0},
     {{0x00, 0x02123456}, {0x04, 0xE100000C}, {0x08, 0x00000000}, {0x28, 0x04124050}, {0x2C, 0x64808080}, {0x30, 0x003C004E}, {0x38, 0x22222222}}, 0x28, 0x07124000},
    {"cell 255 (column 3, row 42) with a negative dx: the sign bits clobber the y", 2, 0x07123456, 1, {{255, 0, -256, 16, 0x11111111, 0x22222222}}, {1, 0, 0}, {0, 0, 0, 0, 0},
     {{0x00, 0x02124028}, {0x04, 0xE100000C}, {0x08, 0x00000000}, {0x28, 0x04123456}, {0x2C, 0x64808080}, {0x30, 0xFFFFFFA6}, {0x34, 0x11111111}, {0x38, 0x22222222}}, 0x50, 0x07124000},
    {"cell 41 with a negative dy: the high halfword is negative", 2, 0x07123456, 1, {{41, 0, 5, -128, 0x11111111, 0x22222222}}, {1, 0, 0}, {0, 0, 0, 0, 0},
     {{0x00, 0x02124028}, {0x04, 0xE100000C}, {0x08, 0x00000000}, {0x28, 0x04123456}, {0x2C, 0x64808080}, {0x30, 0x00AC0103}, {0x34, 0x11111111}, {0x38, 0x22222222}}, 0x50, 0x07124000},
    {"a skipped entry is overwritten by the next", 2, 0x07123456, 2, {{1, 2, 0, 0, 0x11111111, 0x22222222}, {2, 0, 3, 4, 0xAAAA0001, 0xAAAA0002}}, {0, 0, 0, 0, 1, 0, 0, 0}, {0, 0, 0, 0, 0},
     {{0x00, 0x02124028}, {0x04, 0xE100000C}, {0x08, 0x00000000}, {0x28, 0x04123456}, {0x2C, 0x64808080}, {0x30, 0x0040007D}, {0x34, 0xAAAA0001}, {0x38, 0xAAAA0002}}, 0x50, 0x07124000},
    {"three entries: kept, skipped, kept", 2, 0x07123456, 3, {{0, 0, 1, 1, 0x11111111, 0x22222222}, {1, 2, 2, 2, 0xAAAA0001, 0xAAAA0002}, {2, 0, 3, 3, 0xBBBB0001, 0xBBBB0002}}, {1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0}, {0, 0, 0, 0, 0},
     {{0x00, 0x02124028}, {0x04, 0xE100000C}, {0x08, 0x00000000}, {0x28, 0x04124050}, {0x2C, 0x64808080}, {0x30, 0x003D0023}, {0x34, 0x11111111}, {0x38, 0x22222222}, {0x50, 0x04123456}, {0x54, 0x64808080}, {0x58, 0x003F007D}, {0x5C, 0xBBBB0001}, {0x60, 0xBBBB0002}}, 0x78, 0x07124000},
    {"the slot byte -1 (a signed byte)", -1, 0x07123456, 1, {{0, 0, 0, 0, 0x11111111, 0x22222222}}, {1, 0, 0}, {0, 0, 0, 0, 0},
     {{0x00, 0x02124028}, {0x04, 0xE100000C}, {0x08, 0x00000000}, {0x28, 0x04123456}, {0x2C, 0x64808080}, {0x30, 0x003C0022}, {0x34, 0x11111111}, {0x38, 0x22222222}}, 0x50, 0x07124000},
    {"the slot byte 7", 7, 0x07123456, 1, {{0, 0, 0, 0, 0x11111111, 0x22222222}}, {1, 0, 0}, {0, 0, 0, 0, 0},
     {{0x00, 0x02124028}, {0x04, 0xE100000C}, {0x08, 0x00000000}, {0x28, 0x04123456}, {0x2C, 0x64808080}, {0x30, 0x003C0022}, {0x34, 0x11111111}, {0x38, 0x22222222}}, 0x50, 0x07124000},
    {"the slot byte -128", -128, 0x07123456, 1, {{0, 0, 0, 0, 0x11111111, 0x22222222}}, {1, 0, 0}, {0, 0, 0, 0, 0},
     {{0x00, 0x02124028}, {0x04, 0xE100000C}, {0x08, 0x00000000}, {0x28, 0x04123456}, {0x2C, 0x64808080}, {0x30, 0x003C0022}, {0x34, 0x11111111}, {0x38, 0x22222222}}, 0x50, 0x07124000},
    {"the ordering table word's high byte is kept, the chain's tag keeps its length", 3, 0xF8ABCDEF, 1, {{0, 0, 0, 0, 0x11111111, 0x22222222}}, {1, 0, 0}, {0, 0, 0, 0, 0},
     {{0x00, 0x02124028}, {0x04, 0xE100000C}, {0x08, 0x00000000}, {0x28, 0x04ABCDEF}, {0x2C, 0x64808080}, {0x30, 0x003C0022}, {0x34, 0x11111111}, {0x38, 0x22222222}}, 0x50, 0xF8124000},
};

static void put(FmImg *im, u32 off, u32 v) {
    memcpy(im->ram + off, &v, 4);
}

static void fill_row_case(const Row *r, Case *c) {
    unsigned i;

    memset(c, 0, sizeof(*c));
    c->start = ROW_START;
    c->rec = ROW_REC;
    c->tbl = ROW_TBL;
    c->db = DB0;
    c->slot = r->slot;
    c->ot = r->ot;
    c->b8c = r->g[0];
    c->b8d = r->g[1];
    c->b31a = r->g[2];
    c->b31b = r->g[3];
    c->b31c = r->g[4];
    c->n = r->n;
    for (i = 0; i < r->n; i++) {
        c->e[i].cell = r->e[i].cell;
        c->e[i].mode = r->e[i].mode;
        c->e[i].flag = (s16)(FLAG0 + 4 * i);
        c->e[i].dx = r->e[i].dx;
        c->e[i].dy = r->e[i].dy;
        c->e[i].tex = r->e[i].tex;
        c->e[i].size = r->e[i].size;
    }
    c->e[r->n].cell = 0x77;
    c->e[r->n].mode = -1;
    c->e[r->n].flag = 0x77;
    c->e[r->n].tex = c->e[r->n].size = 0xDEADBEEFu;
    for (i = 0; i < 64; i++)
        c->fv[i] = i < 12 ? r->fv[i] : 0x55;
}

static void count_far(void) {
    n_far_ok += (unsigned)fm_far_controls(&im_want, &im_c, &im_m, &n_far);
}

static int row_run(const Row *r, unsigned idx) {
    static Stat st;
    Case c;
    unsigned k;
    int ok, f;

    fill_row_case(r, &c);
    ok = run_both(&c, &st);
    fm_copy(&im_want, &im_entry);
    for (k = 0; k < sizeof(r->w) / sizeof(r->w[0]); k++)
        if (r->w[k].rel != 0 || r->w[k].v != 0 || k == 0)
            put(&im_want, ROW_START + r->w[k].rel, r->w[k].v);
    put(&im_want, DB0 + OT_BASE + 4 * (u32)(s32)r->slot, r->ot_v);
    memcpy(im_want.scr + SCR_PTR, &(u32){PS1(ROW_START + r->end_rel)}, 4);
    ok = ok && !fm_cmp(r->name, "the C", &im_want, &im_c) && !fm_cmp(r->name, "the model", &im_want, &im_m);
    /* the queries: three per entry, f, f + 1, f + 2, in the table's order */
    ok = ok && ncl == 3 * r->n && nml == ncl;
    for (k = 0; ok && k < 3 * r->n; k++)
        ok = clog[k] == FLAG0 + 4 * (k / 3) + k % 3 && mlog[k] == clog[k];
    if (!ok) {
        fx_fail++;
        fprintf(stderr, "Fx_grid_draw: row %u (%s) failed\n", idx + 1, r->name);
    }
    FT_CHECK(ok);
    count_far();
    for (f = F_NONE + 1; f < F_NFLAW; f++)
        run_flawed(f);
    return ok;
}

/* ---- the random cases ---- */
static u32 pick_off(u32 lo, u32 hi) {
    return lo + (rng() % ((hi - lo) / 4)) * 4;
}

static u8 pick_byte(void) {
    switch (rng() % 10) {
    case 0:
    case 1:
    case 2:
        return (u8)rnd(0, 12);
    case 3: {
        static const u8 edge[] = {9, 10, 11, 19, 20, 21, 99, 100, 127, 128, 255};
        return edge[rng() % sizeof(edge)];
    }
    default:
        return (u8)rng();
    }
}

static u8 pick_mask_byte(void) {
    switch (rng() % 10) {
    case 0:
    case 1:
    case 2:
    case 3:
        return 0;
    case 4:
        return 1;
    case 5:
        return 2;
    case 6:
        return 3;
    case 7:
        return 0x80;
    case 8:
        return 0xFF;
    default:
        return (u8)rng();
    }
}

static s32 pick_answer(int plain) {
    u32 r = rng() % 100;

    if (r < 45)
        return 0;
    if (r < 85 || plain)
        return 1;
    if (r < 90)
        return 2;
    if (r < 95)
        return -1;
    if (r < 98)
        return 3;
    return -2;
}

static s16 pick_delta(void) {
    switch (rng() % 4) {
    case 0:
        return (s16)rnd(-32768, 32767);
    case 1:
        return (s16)rnd(-0x400, 0x400);
    default:
        return (s16)rnd(-0x80, 0x80);
    }
}

static void gen_case(Case *c) {
    unsigned i;
    int plain = rng() % 4 == 0;

    memset(c, 0, sizeof(*c));
    c->start = pick_off(0x130000u, 0x138000u);
    c->tbl = pick_off(0x150000u, 0x158000u);
    c->rec = pick_off(0x170000u, 0x171000u);
    c->db = pick_off(0x1A0000u, 0x1A8000u);
    c->slot = (s8)rnd(-128, 127);
    c->ot = rng();
    c->b8c = pick_byte();
    c->b8d = pick_byte();
    c->b31a = pick_mask_byte();
    c->b31b = pick_mask_byte();
    c->b31c = pick_mask_byte();
    c->n = rng() % 4 == 0 ? (unsigned)rnd(1, 2) : (unsigned)rnd(1, MAXENT);
    for (i = 0; i < 64; i++)
        c->fv[i] = pick_answer(plain);
    for (i = 0; i <= c->n; i++) {
        Ent *e = &c->e[i];

        e->cell = (u8)(rng() % 8 == 0 ? 0 : rng() % 10 < 6 ? rnd(0, 41) : rnd(0, 255));
        e->flag = (s16)(rng() % 2 ? rnd(-32768, 32767) : rnd(0x100, 0x13F));
        e->dx = pick_delta();
        e->dy = pick_delta();
        e->tex = rng();
        e->size = rng();
        if (i == c->n)
            e->mode = (s8)rnd(-128, -1);
        else if (i == 0 && rng() % 12 == 0)
            e->mode = (s8)rnd(-128, -1);
        else if (rng() % 10 < 8)
            e->mode = (s8)rnd(0, 13);
        else
            e->mode = (s8)rnd(0, 127);
    }
}

static void run_case(void) {
    static Stat st;
    Case c;
    int ok, f, agree;
    unsigned m;

    gen_case(&c);
    if (!run_both(&c, &st)) {
        n_bad++;
        return;
    }
    agree = calls_agree();
    ok = fm_equal(&im_c, &im_m) && agree;
    if (!agree)
        n_calls_bad++;
    if (!ok) {
        fprintf(stderr, "Fx_grid_draw: random case %u (n %u start 0x%X rec 0x%X tbl 0x%X): the C and the model differ (calls agree: %d)\n", n_cases, c.n, c.start, c.rec, c.tbl, agree);
        (void)fm_cmp("random case", "the C", &im_m, &im_c);
        n_bad++;
    }
    FT_CHECK(ok);
    tot.iters += st.iters;
    tot.kept += st.kept;
    tot.dropped += st.dropped;
    for (m = 0; m < 16; m++) {
        tot.kept_m[m] += st.kept_m[m];
        tot.dropped_m[m] += st.dropped_m[m];
    }
    tot.fallback += st.fallback;
    tot.neg_first += st.neg_first;
    tot.many += c.n > 5;
    tot.negsum += st.negsum;
    tot.clobber += st.clobber;
    tot.negy += st.negy;
    if (n_cases % 16 == 0) {
        fm_copy(&im_want, &im_m);
        count_far();
    }
    if (n_cases < FLAWED_CASES)
        for (f = F_NONE + 1; f < F_NFLAW; f++)
            run_flawed(f);
    n_cases++;
}

void functest_Fx_grid_draw(void) {
    static FmImg saved;
    unsigned i, nrows = (unsigned)(sizeof(rows) / sizeof(rows[0]));
    int f;

    fm_save(&saved);
    fm_pattern();
    fm_save(&im_base);
    for (i = 0; i < nrows; i++)
        row_run(&rows[i], i);
    FT_CHECK(fx_fail == 0);
    FT_CHECK(n_far == 2 * nrows && n_far_ok == n_far);
    ch_seed(0x6430Cu);
    while (n_cases < CASES)
        run_case();
    if (getenv("FT_COUNTS") != NULL) {
        fprintf(stderr, "8006430C counts: cases %u bad %u calls_bad %u iters %u kept %u dropped %u fallback %u neg_first %u many %u negsum %u clobber %u negy %u far %u\n", n_cases, n_bad, n_calls_bad, tot.iters,
                tot.kept, tot.dropped, tot.fallback, tot.neg_first, tot.many, tot.negsum, tot.clobber, tot.negy, n_far);
        for (i = 0; i < 16; i++)
            fprintf(stderr, "8006430C mode %u: kept %u dropped %u\n", i, tot.kept_m[i], tot.dropped_m[i]);
    }
    FT_CHECK(n_bad == 0 && n_calls_bad == 0);
    FT_CHECK(undo_over == 0);
    for (i = 0; i <= 13; i++)
        FT_CHECK(tot.kept_m[i] > 30);
    for (i = 2; i <= 13; i++)
        if (i != 4)
            FT_CHECK(tot.dropped_m[i] > 30 || i == 1);
    FT_CHECK(tot.dropped_m[14 & 15] > 30 && tot.fallback > 200 && tot.neg_first > 50 && tot.many > 500 && tot.negsum > 20 && tot.clobber > 20 && tot.negy > 200);
    FT_CHECK(n_far > 150 && n_far_ok == n_far);
    for (f = F_NONE + 1; f < F_NFLAW; f++) {
        if (rej[f] < 3)
            fprintf(stderr, "Fx_grid_draw: the flawed model %d was rejected only %u times in %u runs\n", f, rej[f], flawruns[f]);
        FT_CHECK(rej[f] >= 3);
    }
    printf("Fx_grid_draw: %u rows + %u cases; %u far-store controls (all rejected); flawed models rejected:", nrows, n_cases, n_far);
    for (f = F_NONE + 1; f < F_NFLAW; f++)
        printf(" %u/%u", rej[f], flawruns[f]);
    printf("\n");
    fm_load(&saved);
}
