/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, table placements, masks and expected values derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `Start_status_strip_draw` (src/main/game_8005ECE0.c, 540 bytes, the START screen's status strip, m7-userpath32): one chain of primitives built from the
 * scratchpad's primitive pointer and linked into a display buffer's ordering table. The asm is Start_status_strip_draw.s of the matching build's split (no argument), in the order of its accesses:
 *
 *   - start = the word at scratchpad +0x70 (a PS1 address); last = the signed halfword Player_life_max (the gauge maximum), hp = the signed halfword Player_life, both read before any store;
 *   - the head packet: [start+4] = 0xE100000D, [start+0] = 0x02000000, [start+8] = 0, then [start+0] = ((start+0x14) & 0xFFFFFF) | 0x02000000;
 *   - n = (last - 1) >> 4 (arithmetic); for i = 0..n (none when n < 0) the sprite at start + 0x14 + 0x14 * i: [+0] = ((p+0x14) & 0xFFFFFF) | 0x04000000, [+8] = (0x31 + 5 i) | 0x240000,
 *     [+4] = 0x64808080, [+0x10] = 0x80008, [+0xC] = the texture word: y = 16 i; y < hp: (y < hp - 16 or hp & 15 == 0) 0x3E75B870 (full) else 0x3E75B878 (part-filled); else 0x3E75B880 (empty);
 *   - three calls of Start_strip_digits_draw(prim, xy, value, flags), each prim the previous result: (the end of the sprites, 0x2400A4, the word Game_zenny read after the sprites, 0x306),
 *     (r1, 0x240106, Game_play_frames / 108000 read after the first call (unsigned), 2), (r2, 0x24011A, (Game_play_frames / 1800) % 60 read again after the second call, 2); r3 = the last result;
 *   - then: tag = [r3 - 0x14]; db = D_80098934; the scratchpad word +0x70 = r3; ot = [db + 0x78]; [r3 - 0x14] = (tag & 0xFF000000) | (ot & 0xFFFFFF); [db + 0x78] = (the word again & 0xFF000000)
 *     | (start & 0xFFFFFF). The registers are s0 = start (saved over the calls), the rest scratch.
 *
 * Start_strip_digits_draw is a **recording double** (wraps.h: ft_hook_Start_strip_digits_draw; a FUNCTEST_DOUBLES entry: the functest-only copy of the unit has it weakened and wraps.c defines it; the model calls the hook directly). At its
 * **entry** it logs the four arguments and the whole RAM and scratchpad, which (in the C's run) must equal what the model's run had at the same call (the stores of the head, the sprites,
 * the earlier doubles), so a store before a call that the asm makes later (or the other way), a stray store and a wrong argument are all seen at the call. It then "draws" k digits: the
 * primitive m of the call j gets the tag ((prim + 0x14 (m+1)) & 0xFFFFFF) | 0x04000000 and the words 0xD0000000 | j << 16 | m << 8 | w (w = 1..4), returns prim + 0x14 k, and **changes
 * what the asm reads afterwards**: after the first call Game_play_frames may become a scripted value, after the second again, after the third D_80098934 may point at another buffer; after every
 * call the scratchpad word +0x70 becomes a junk address (a C that read the start again after the calls would link it). So a read hoisted above a call, or repeated, is seen.
 *
 * Expectations: (1) the literal rows `rows` (hand-derived words, calls and links): the complete image (the whole RAM and scratchpad) = the entry image plus exactly the row's stores, for the C
 * and for `model()` (the asm in its order of access), and the call log literal; the far-store controls (RAM +0x1F0010, scratchpad +0x1F00, applied to both results) must be rejected; (2) the
 * model against the C on seeded random cases (chains of 0 to 2047 sprites, every texture branch, the 16-bit and the unsigned edges of the frame counter, the digit calls advancing 0..3 primitives,
 * and placements that overlay the chain on Game_zenny, Game_play_frames, Player_life and Player_life_max so that the order of reads and stores is observed): the whole images, the call logs
 * and the images at each call's entry equal; (3) the flawed models F_* (each reads, tests or stores the way a careless reading of the asm would), each differing from the C on at least three
 * runs. */
#include "chain.h"
#include "fullmem.h"

#include "gamehelpers.h"
#include "memmap.h"
#include "psyq/libgpu.h"
#include "tagword.h"
#include "wraps.h"

/* the strip drawer takes nothing and returns nothing (include/gamehelpers.h); the number drawer it calls is the shared declaration, and so are the hook type and the test's stand-in */
_Static_assert(FT_SAME_TYPE(Start_status_strip_draw, void(void)), "Start_status_strip_draw vs void(void)");
_Static_assert(FT_SAME_TYPE(Start_strip_digits_draw, u32(u32, u32, s32, s32)), "Start_strip_digits_draw vs the number drawer's signature");
_Static_assert(FT_SAME_TYPE(FtNumDraw, Start_strip_digits_draw), "FtNumDraw vs Start_strip_digits_draw");

#define OFF_MAX 0x000B5260u    /* Player_life_max (halfword) */
#define OFF_LIFE 0x000B521Eu   /* Player_life (halfword) */
#define OFF_ZENNY 0x000C1B2Cu  /* Game_zenny */
#define OFF_FRAMES 0x000C1B1Cu /* Game_play_frames */
#define OFF_DBP 0x00098934u    /* D_80098934 */
#define OT_OFF 0x78u           /* the ordering table word of the display buffer */
#define SCR_PTR 0x70u          /* the scratchpad's primitive pointer */
#define ROW_START 0x00124000u
#define DB0 0x001E0000u
#define DB1 0x001E1000u
#define MAXUNDO 24000u
#define TMIN (-0x7FFFFFFF - 1)

#define PS1(off) ((u32)PS1_KSEG0_BASE | (off))
#define RO(addr) ((addr) & 0x1FFFFFu)

/* the deliberately flawed models */
enum {
    F_NONE,
    F_MAX_UNSIGNED,   /* the gauge maximum read as an unsigned halfword */
    F_NO_MINUS1,      /* n = last >> 4 */
    F_DIV_TRUNC,      /* n = (last - 1) / 16 (rounds towards zero) */
    F_LOOP_LT,        /* i < n */
    F_GUARD_GT,       /* the loop only for n > 0 */
    F_UV_LE,          /* y <= hp */
    F_UV_NO_ALIGN,    /* no (hp & 15) == 0 clause */
    F_UV_NO_MINUS,    /* only the (hp & 15) == 0 clause for the full texture, no y < hp - 16 */
    F_UV_SWAP,        /* the full and part-filled words swapped */
    F_X_STEP4,        /* x advances by 4 */
    F_X_START,        /* x starts at 0x30 */
    F_FLAGS1,         /* the first call's flags 0x206 */
    F_XY_SWAP,        /* the second call at the first's position */
    F_ZENNY_EARLY,    /* Game_zenny read before the sprites */
    F_ZENNY_U16,      /* only the low halfword of Game_zenny */
    F_HOURS_DIV,      /* hours = frames / 107999 */
    F_MIN_DIV,        /* minutes from frames / 1799 */
    F_MIN_NO_MOD,     /* no % 60 */
    F_FRAMES_EARLY,   /* Game_play_frames read once, before the first call */
    F_FRAMES_ONCE,    /* the minutes from the value read for the hours */
    F_PRIM_REUSE,     /* the second call gets the first call's argument again */
    F_NO_SCR_STORE,   /* the scratchpad pointer not updated */
    F_SCR_START,      /* the scratchpad pointer set to the start */
    F_START_REREAD,   /* the start read again from the scratchpad for the link */
    F_DBP_EARLY,      /* D_80098934 read before the calls */
    F_OT_PRIM,        /* the ordering table word gets the end, not the start */
    F_TAG_HEAD,       /* the chain's last tag taken from the head packet */
    F_HEAD_NO_ZERO,   /* [start+8] not cleared */
    F_HEAD_NO_LINK,   /* the head tag keeps 0x02000000 */
    F_SPR_CODE,       /* the sprite's colour word 0x65808080 */
    F_SPR_WH,         /* the size word 0x90008 */
    F_LEN3,           /* the sprite tag length 3 */
    F_LINK_SELF,      /* the sprite link points at the sprite itself */
    F_NFLAW
};
static int flaw;
#define FL(n) (flaw == (n))

typedef struct {
    u32 k[3];           /* the digit primitives each call draws */
    int fr0_on, fr1_on; /* Game_play_frames becomes fr0 after the first call, fr1 after the second */
    u32 fr0, fr1;
    int dbp_on;         /* D_80098934 becomes PS1(db1) after the third call */
} Script;

typedef struct {
    u32 start;          /* RAM offset of the chain */
    s32 max, life;      /* the halfwords */
    u32 zenny, frames;
    u32 db, db1;        /* the display buffers (RAM offsets), before and after the third call */
    u32 ot0, ot1;       /* their ordering table words */
    Script sc;
    int place;          /* 0 clear, 1 zenny, 2 frames, 3 life, 4 max overlaid by the chain (D_80098934 cannot be: no word of the chain is a valid address) */
} Case;

typedef struct {
    unsigned n;
    u32 prim[3], xy[3];
    s32 value[3], flags[3];
} Log;

typedef struct {
    unsigned nospr, onespr, manyspr, full, part, empty, align, kpos, k0, fr0, fr1, dbp, place[5], hrs_big, min_wrap;
} Stat;

static Log lg;
static Script sc;
static u32 sc_db1; /* the buffer D_80098934 points at after the third call, when the script says so */
static int snapmode; /* 0 none, 1 save the images at the doubles' entry, 2 compare with them */
static unsigned entry_bad, n_entry_checks;
static FmImg im_base, im_entry, im_m, im_c, im_want, im_now;
static FmImg snap[3];

static u32 rd32(u32 off) {
    u32 v;

    memcpy(&v, ps1ram + off, 4);
    return v;
}
static u32 rds(u32 off) {
    u32 v;

    memcpy(&v, g_scratch + off, 4);
    return v;
}
static s32 rd_s16(u32 off) {
    s16 v;

    memcpy(&v, ps1ram + off, 2);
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

static void log_old(int scr, u32 off) {
    if (!ulog_on)
        return;
    if (un >= MAXUNDO) {
        undo_over++;
        return;
    }
    ulog[un].scr = scr;
    ulog[un].off = off;
    ulog[un].old = scr ? rds(off) : rd32(off);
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

/* ---- the double of Start_strip_digits_draw ---- */
static u32 hook_num(u32 prim, u32 xy, s32 value, s32 flags) {
    unsigned j = lg.n++;
    u32 k, m, w;

    if (j >= 3)
        return prim;
    lg.prim[j] = prim;
    lg.xy[j] = xy;
    lg.value[j] = value;
    lg.flags[j] = flags;
    if (snapmode == 1) {
        fm_save(&snap[j]);
    } else if (snapmode == 2) {
        fm_save(&im_now);
        n_entry_checks++;
        if (!fm_equal(&im_now, &snap[j])) {
            if (entry_bad == 0)
                (void)fm_cmp("Start_status_strip_draw", "the image at a call's entry", &snap[j], &im_now);
            entry_bad++;
        }
    }
    k = sc.k[j];
    for (m = 0; m < k; m++) {
        u32 p = RO(prim) + 0x14 * m;

        w32(p, tw_make(4, prim + 0x14 * (m + 1)));
        for (w = 1; w < 5; w++)
            w32(p + 4 * w, 0xD0000000u | (j << 16) | (m << 8) | w);
    }
    if (j == 0 && sc.fr0_on)
        w32(OFF_FRAMES, sc.fr0);
    if (j == 1 && sc.fr1_on)
        w32(OFF_FRAMES, sc.fr1);
    if (j == 2 && sc.dbp_on)
        w32(OFF_DBP, PS1(sc_db1));
    ws32(SCR_PTR, ((u32)PS1_KSEG0_BASE | 0x00F0F0A0u) + j);
    return prim + 0x14 * k;
}

_Static_assert(FT_SAME_TYPE(hook_num, Start_strip_digits_draw), "the test's stand-in vs Start_strip_digits_draw");

/* ---- the model: the asm in its order of access ---- */
static u32 mulhi(u32 a, u32 b) {
    return (u32)(((unsigned long long)a * b) >> 32);
}

static void model(Stat *st) {
    u32 start = rds(SCR_PTR);
    s32 last = FL(F_MAX_UNSIGNED) ? (s32)(u16)rd_s16(OFF_MAX) : rd_s16(OFF_MAX);
    s32 hp = rd_s16(OFF_LIFE);
    s32 n, i;
    u32 p, r1, r2, r3, tag, db, ot, zenny = 0, frames0 = 0, frames, hours, mins, t0, dbp_early = 0;

    if (FL(F_ZENNY_EARLY))
        zenny = rd32(OFF_ZENNY);
    if (FL(F_FRAMES_EARLY))
        frames0 = rd32(OFF_FRAMES);
    if (FL(F_DBP_EARLY))
        dbp_early = rd32(OFF_DBP);
    w32(RO(start) + 4, 0xE100000Du);
    w32(RO(start) + 0, tw_make(2, 0));
    if (!FL(F_HEAD_NO_ZERO))
        w32(RO(start) + 8, 0);
    if (!FL(F_HEAD_NO_LINK))
        w32(RO(start) + 0, tw_make(2, start + 0x14));
    n = FL(F_NO_MINUS1) ? (last >> 4) : FL(F_DIV_TRUNC) ? (last - 1) / 16 : ((last - 1) >> 4);
    p = start + 0x14;
    if (n < 0)
        st->nospr++;
    else if (n == 0)
        st->onespr++;
    else
        st->manyspr++;
    if (FL(F_GUARD_GT) ? n > 0 : n >= 0) {
        for (i = 0; FL(F_LOOP_LT) ? i < n : i <= n; i++) {
            s32 y = i * 16;
            u32 uv, x = (FL(F_X_START) ? 0x30u : 0x31u) + (FL(F_X_STEP4) ? 4u : 5u) * (u32)i;
            int full = FL(F_UV_NO_MINUS) ? ((hp & 0xF) == 0) : FL(F_UV_NO_ALIGN) ? (y < hp - 0x10) : (y < hp - 0x10 || (hp & 0xF) == 0);

            if (FL(F_UV_LE) ? y <= hp : y < hp) {
                uv = full ? (FL(F_UV_SWAP) ? 0x3E75B878u : 0x3E75B870u) : (FL(F_UV_SWAP) ? 0x3E75B870u : 0x3E75B878u);
                if (full) {
                    st->full++;
                    if (y >= hp - 0x10)
                        st->align++;
                } else {
                    st->part++;
                }
            } else {
                uv = 0x3E75B880u;
                st->empty++;
            }
            w32(RO(p) + 0, tw_make(FL(F_LEN3) ? 3 : 4, FL(F_LINK_SELF) ? p : p + 0x14));
            w32(RO(p) + 8, x | 0x240000u);
            w32(RO(p) + 4, FL(F_SPR_CODE) ? 0x65808080u : 0x64808080u);
            w32(RO(p) + 0x10, FL(F_SPR_WH) ? 0x90008u : 0x80008u);
            w32(RO(p) + 0xC, uv);
            p += 0x14;
        }
    }
    if (!FL(F_ZENNY_EARLY))
        zenny = rd32(OFF_ZENNY);
    r1 = hook_num(p, 0x2400A4u, FL(F_ZENNY_U16) ? (s32)(u16)zenny : (s32)zenny, FL(F_FLAGS1) ? 0x206 : 0x306);
    frames = FL(F_FRAMES_EARLY) ? frames0 : rd32(OFF_FRAMES);
    hours = mulhi(frames >> 5, 0x26D60DDu) >> 5;
    if (FL(F_HOURS_DIV))
        hours = frames / 107999u;
    if (hours > 1000)
        st->hrs_big++;
    r2 = hook_num(FL(F_PRIM_REUSE) ? p : r1, FL(F_XY_SWAP) ? 0x2400A4u : 0x240106u, (s32)hours, 2);
    if (!FL(F_FRAMES_ONCE) && !FL(F_FRAMES_EARLY))
        frames = rd32(OFF_FRAMES);
    t0 = FL(F_MIN_DIV) ? frames / 1799u : (mulhi(frames, 0x91A2B3C5u) >> 10);
    mins = FL(F_MIN_NO_MOD) ? t0 : t0 - 60 * (mulhi(t0, 0x88888889u) >> 5);
    if (t0 >= 60)
        st->min_wrap++;
    r3 = hook_num(r2, 0x24011Au, (s32)mins, 2);
    tag = rd32(RO(r3 - 0x14));
    db = FL(F_DBP_EARLY) ? dbp_early : rd32(OFF_DBP);
    if (!FL(F_NO_SCR_STORE))
        ws32(SCR_PTR, FL(F_SCR_START) ? start : r3);
    ot = rd32(RO(db) + OT_OFF);
    if (FL(F_TAG_HEAD))
        w32(RO(start), tw_relink(rd32(RO(start)), ot));
    else
        w32(RO(r3 - 0x14), tw_relink(tag, ot));
    if (FL(F_START_REREAD))
        start = rds(SCR_PTR);
    ot = rd32(RO(db) + OT_OFF);
    w32(RO(db) + OT_OFF, tw_link_to(ot, FL(F_OT_PRIM) ? r3 : start));
}

/* ---- running both ---- */
static Log log_m, log_c, log_f;
static unsigned fx_fail, rej[F_NFLAW], flawruns[F_NFLAW], n_far, n_far_ok, n_cases, n_bad;
static Stat tot;
static Undo good[MAXUNDO];
static unsigned ngood;

static void setup_case(const Case *c) {
    u16 h;

    fm_load(&im_base);
    h = (u16)c->max;
    memcpy(ps1ram + OFF_MAX, &h, 2);
    h = (u16)c->life;
    memcpy(ps1ram + OFF_LIFE, &h, 2);
    memcpy(ps1ram + OFF_ZENNY, &c->zenny, 4);
    memcpy(ps1ram + OFF_FRAMES, &c->frames, 4);
    {
        u32 v = PS1(c->db);

        memcpy(ps1ram + OFF_DBP, &v, 4);
        v = PS1(c->start);
        memcpy(g_scratch + SCR_PTR, &v, 4);
    }
    memcpy(ps1ram + c->db + OT_OFF, &c->ot0, 4);
    memcpy(ps1ram + c->db1 + OT_OFF, &c->ot1, 4);
    sc = c->sc;
    sc_db1 = c->db1;
}

static void run_both(const Case *c, Stat *st) {
    unsigned bad0;

    setup_case(c);
    fm_save(&im_entry);
    memset(&lg, 0, sizeof(lg));
    memset(st, 0, sizeof(*st));
    un = 0;
    ulog_on = 1;
    snapmode = 1;
    model(st);
    snapmode = 0;
    ulog_on = 0;
    log_m = lg;
    fm_save(&im_m);
    memcpy(good, ulog, sizeof(Undo) * un);
    ngood = un;
    un = 0;
    fm_load(&im_entry);
    memset(&lg, 0, sizeof(lg));
    ft_hook_Start_strip_digits_draw = hook_num;
    bad0 = entry_bad;
    snapmode = 2;
    Start_status_strip_draw();
    snapmode = 0;
    ft_hook_Start_strip_digits_draw = NULL;
    log_c = lg;
    fm_save(&im_c);
    fm_load(&im_entry);
    if (entry_bad != bad0)
        n_bad++;
}

static int same_log(const Log *a, const Log *b) {
    return memcmp(a, b, sizeof(Log)) == 0;
}

static void run_flawed(int f) {
    Stat junk;
    unsigned k;
    int diff;

    flaw = f;
    memset(&lg, 0, sizeof(lg));
    memset(&junk, 0, sizeof(junk));
    un = 0;
    ulog_on = 1;
    model(&junk);
    ulog_on = 0;
    flaw = F_NONE;
    log_f = lg;
    diff = !same_log(&log_f, &log_c);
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
    flawruns[f]++;
    if (diff)
        rej[f]++;
}

/* ---- the literal rows ---- */
typedef struct {
    u32 rel, v;
} Wd; /* a word of the chain: start + rel */
typedef struct {
    const char *name;
    s32 max, life;
    u32 zenny, frames, ot0, ot1;
    Script sc;
    Wd w[24];
    u32 call_rel[3]; /* the prim argument of each call: start + rel */
    s32 value[3];
    u32 end_rel;     /* the scratchpad pointer at the end */
    u32 ot_db;       /* the buffer whose ordering table word is rewritten */
    u32 ot_v;
    int frames_end;  /* the frame counter at the end (0: unchanged) */
    int dbp_end;     /* D_80098934 at the end: DB1 (0: unchanged) */
} Row;

#define NS {{0, 0, 0}, 0, 0, 0, 0, 0}
static const Row rows[] = {
    {"no sprite (maximum 0)", 0, 0x10, 123456, 0, 0x07123456, 0, NS,
     {{0x00, 0x02123456}, {0x04, 0xE100000D}, {0x08, 0}}, {0x14, 0x14, 0x14}, {123456, 0, 0}, 0x14, DB0, 0x07124000, 0, 0},
    {"two sprites, the second part-filled", 0x20, 0x18, 0, 217805, 0x07123456, 0, NS,
     {{0x00, 0x02124014}, {0x04, 0xE100000D}, {0x08, 0},
      {0x14, 0x04124028}, {0x18, 0x64808080}, {0x1C, 0x00240031}, {0x20, 0x3E75B870}, {0x24, 0x00080008},
      {0x28, 0x04123456}, {0x2C, 0x64808080}, {0x30, 0x00240036}, {0x34, 0x3E75B878}, {0x38, 0x00080008}},
     {0x3C, 0x3C, 0x3C}, {0, 2, 1}, 0x3C, DB0, 0x07124000, 0, 0},
    {"hp a multiple of 16: full, full, empty", 0x30, 0x20, 999999, 647999, 0x07123456, 0, NS,
     {{0x00, 0x02124014}, {0x04, 0xE100000D}, {0x08, 0},
      {0x14, 0x04124028}, {0x18, 0x64808080}, {0x1C, 0x00240031}, {0x20, 0x3E75B870}, {0x24, 0x00080008},
      {0x28, 0x0412403C}, {0x2C, 0x64808080}, {0x30, 0x00240036}, {0x34, 0x3E75B870}, {0x38, 0x00080008},
      {0x3C, 0x04123456}, {0x40, 0x64808080}, {0x44, 0x0024003B}, {0x48, 0x3E75B880}, {0x4C, 0x00080008}},
     {0x50, 0x50, 0x50}, {999999, 5, 59}, 0x50, DB0, 0x07124000, 0, 0},
    {"hp above the maximum, one sprite", 0x10, 0x100, 1, 108000, 0x07123456, 0, NS,
     {{0x00, 0x02124014}, {0x04, 0xE100000D}, {0x08, 0},
      {0x14, 0x04123456}, {0x18, 0x64808080}, {0x1C, 0x00240031}, {0x20, 0x3E75B870}, {0x24, 0x00080008}},
     {0x28, 0x28, 0x28}, {1, 1, 0}, 0x28, DB0, 0x07124000, 0, 0},
    {"negative hp, the largest counter", 0x11, -5, 0x7FFFFFFF, 0xFFFFFFFFu, 0x07123456, 0, NS,
     {{0x00, 0x02124014}, {0x04, 0xE100000D}, {0x08, 0},
      {0x14, 0x04124028}, {0x18, 0x64808080}, {0x1C, 0x00240031}, {0x20, 0x3E75B880}, {0x24, 0x00080008},
      {0x28, 0x04123456}, {0x2C, 0x64808080}, {0x30, 0x00240036}, {0x34, 0x3E75B880}, {0x38, 0x00080008}},
     {0x3C, 0x3C, 0x3C}, {0x7FFFFFFF, 39768, 12}, 0x3C, DB0, 0x07124000, 0, 0},
    {"negative maximum", 0x8000, 0x40, 0xFFFFFFFFu, 59, 0x07123456, 0, NS,
     {{0x00, 0x02123456}, {0x04, 0xE100000D}, {0x08, 0}}, {0x14, 0x14, 0x14}, {-1, 0, 0}, 0x14, DB0, 0x07124000, 0, 0},
    {"the digit calls advance the chain", 0x10, 8, 5, 131072, 0x07123456, 0, {{1, 0, 2}, 0, 0, 0, 0, 0},
     {{0x00, 0x02124014}, {0x04, 0xE100000D}, {0x08, 0},
      {0x14, 0x04124028}, {0x18, 0x64808080}, {0x1C, 0x00240031}, {0x20, 0x3E75B878}, {0x24, 0x00080008},
      {0x28, 0x0412403C}, {0x2C, 0xD0000001}, {0x30, 0xD0000002}, {0x34, 0xD0000003}, {0x38, 0xD0000004},
      {0x3C, 0x04124050}, {0x40, 0xD0020001}, {0x44, 0xD0020002}, {0x48, 0xD0020003}, {0x4C, 0xD0020004},
      {0x50, 0x04123456}, {0x54, 0xD0020101}, {0x58, 0xD0020102}, {0x5C, 0xD0020103}, {0x60, 0xD0020104}},
     {0x28, 0x3C, 0x3C}, {5, 1, 12}, 0x64, DB0, 0x07124000, 0, 0},
    {"the counter and the buffer change between the calls", 0x10, 0x10, 0, 100, 0x07123456, 0x05ABCDEF, {{0, 0, 0}, 1, 1, 219600, 342000, 1},
     {{0x00, 0x02124014}, {0x04, 0xE100000D}, {0x08, 0},
      {0x14, 0x04ABCDEF}, {0x18, 0x64808080}, {0x1C, 0x00240031}, {0x20, 0x3E75B870}, {0x24, 0x00080008}},
     {0x28, 0x28, 0x28}, {0, 2, 10}, 0x28, DB1, 0x05124000, 342000, 1},
};

static const u32 call_xy[3] = {0x2400A4, 0x240106, 0x24011A};
static const s32 call_flags[3] = {0x306, 2, 2};

static void put(FmImg *im, u32 off, u32 v) {
    memcpy(im->ram + off, &v, 4);
}

static void count_far(void) {
    n_far_ok += (unsigned)fm_far_controls(&im_want, &im_c, &im_m, &n_far);
}

static int row_run(const Row *r, unsigned idx) {
    static Stat st;
    Case c;
    unsigned k;
    int ok, f;

    memset(&c, 0, sizeof(c));
    c.start = ROW_START;
    c.max = r->max;
    c.life = r->life;
    c.zenny = r->zenny;
    c.frames = r->frames;
    c.db = DB0;
    c.db1 = DB1;
    c.ot0 = r->ot0;
    c.ot1 = r->ot1 != 0 ? r->ot1 : 0x03000000u;
    c.sc = r->sc;
    run_both(&c, &st);
    fm_copy(&im_want, &im_entry);
    for (k = 0; k < sizeof(r->w) / sizeof(r->w[0]); k++)
        if (r->w[k].rel != 0 || r->w[k].v != 0 || k == 0)
            put(&im_want, ROW_START + r->w[k].rel, r->w[k].v);
    put(&im_want, r->ot_db + OT_OFF, r->ot_v);
    memcpy(im_want.scr + SCR_PTR, &(u32){PS1(ROW_START + r->end_rel)}, 4);
    if (r->frames_end != 0)
        put(&im_want, OFF_FRAMES, (u32)r->frames_end);
    if (r->dbp_end != 0)
        put(&im_want, OFF_DBP, PS1(DB1));
    ok = !fm_cmp(r->name, "the C", &im_want, &im_c) && !fm_cmp(r->name, "the model", &im_want, &im_m);
    ok = ok && log_c.n == 3 && log_m.n == 3 && same_log(&log_c, &log_m);
    for (k = 0; ok && k < 3; k++)
        ok = log_c.prim[k] == PS1(ROW_START + r->call_rel[k]) && log_c.xy[k] == call_xy[k] && log_c.value[k] == r->value[k] && log_c.flags[k] == call_flags[k];
    ok = ok && entry_bad == 0;
    if (!ok) {
        fx_fail++;
        fprintf(stderr, "Start_status_strip_draw: row %u (%s) failed (calls C %u model %u; C prims %08X %08X %08X values %d %d %d)\n", idx + 1, r->name, log_c.n, log_m.n, log_c.prim[0], log_c.prim[1],
                log_c.prim[2], log_c.value[0], log_c.value[1], log_c.value[2]);
    }
    FT_CHECK(ok);
    count_far();
    for (f = F_NONE + 1; f < F_NFLAW; f++)
        run_flawed(f);
    return ok;
}

/* ---- the random cases ---- */
static s32 pick_max(void) {
    static const s32 edge[] = {0x10, 0x11, 0x0F, 0x01, 0x20, 0x21, 0x8000, 0xFFFF, 0x31, 0x1F};
    u32 r = rng() % 20;

    if (r < 4)
        return rnd(-40, 0x70);
    if (r < 8)
        return rnd(1, 0x30);
    if (r < 12)
        return edge[rng() % (sizeof(edge) / sizeof(edge[0]))];
    if (r < 19)
        return rnd(0, 0x200);
    return 0x7FFF;
}

static s32 pick_life(s32 max) {
    static const s32 edge[] = {0x7FFF, -0x8000, -1, 0x10, 0x0F, 0x11, 0x100};
    s32 m = (s16)max;

    switch (rng() % 8) {
    case 0: return m;
    case 1: return m - 1;
    case 2: return m + 1;
    case 3: return m & ~15;
    case 4: return (m & ~15) + 16;
    case 5: return rnd(-20, m + 40);
    case 6: return 0;
    default: return edge[rng() % (sizeof(edge) / sizeof(edge[0]))];
    }
}

static u32 pick_counter(void) {
    static const u32 edge[] = {0, 1, 1799, 1800, 1801, 107999, 108000, 108001, 0xFFFFFFFFu, 0x7FFFFFFFu, 0x7FFFFFFFu + 1u, 0xA4CB7Fu};
    u32 r = rng() % 6;

    if (r == 0)
        return edge[rng() % (sizeof(edge) / sizeof(edge[0]))];
    if (r == 1)
        return 108000u * (rng() % 40) + (rng() % 3) - 1u;
    if (r == 2)
        return 1800u * (rng() % 2000) + (rng() % 3) - 1u;
    if (r == 3)
        return rng() % 5000000u;
    {
        u32 any_word = rng();

        return any_word;
    }
}

static s32 pick_zenny(void) {
    static const s32 edge[] = {0, 1, -1, 999999, 1000000, 0x7FFFFFFF, TMIN, 123456, 0x10000, 0xFFFF};
    return rng() % 3 == 0 ? edge[rng() % (sizeof(edge) / sizeof(edge[0]))] : (s32)rng();
}

static int in_range(u32 lo, u32 hi, u32 a, u32 b) {
    return lo < b && a < hi;
}

/* the chain [lo, hi) leaves every input and the two buffers' ordering table words alone */
static int clear_of_inputs(u32 lo, u32 hi, const Case *c) {
    return !in_range(lo, hi, OFF_DBP, OFF_DBP + 4) && !in_range(lo, hi, OFF_LIFE & ~3u, (OFF_LIFE & ~3u) + 4) && !in_range(lo, hi, OFF_MAX & ~3u, (OFF_MAX & ~3u) + 4) &&
           !in_range(lo, hi, OFF_ZENNY, OFF_ZENNY + 4) && !in_range(lo, hi, OFF_FRAMES, OFF_FRAMES + 4) && !in_range(lo, hi, c->db, c->db + 0x80) && !in_range(lo, hi, c->db1, c->db1 + 0x80);
}

static void gen_case(Case *c) {
    static const u32 dbs[] = {0x001E0000u, 0x001E1000u, 0x00110000u, 0x00002000u, 0x001A0000u};
    static const u32 targets[] = {0, OFF_ZENNY, OFF_FRAMES, OFF_LIFE, OFF_MAX};
    s32 n, tries;
    u32 bytes, widx;
    int kind;

    memset(c, 0, sizeof(*c));
    c->max = pick_max();
    c->life = pick_life(c->max);
    c->zenny = (u32)pick_zenny();
    c->frames = pick_counter();
    c->db = dbs[rng() % 5];
    do
        c->db1 = dbs[rng() % 5];
    while (c->db1 == c->db);
    c->ot0 = rng();
    c->ot1 = rng();
    {
        static const u32 kk[] = {0, 0, 1, 2, 3};
        int j;

        for (j = 0; j < 3; j++)
            c->sc.k[j] = kk[rng() % 5];
        c->sc.fr0_on = rng() % 2;
        c->sc.fr1_on = rng() % 2;
        c->sc.fr0 = pick_counter();
        c->sc.fr1 = pick_counter();
        c->sc.dbp_on = rng() % 2;
    }
    n = ((s32)(s16)c->max - 1) >> 4;
    bytes = 4u * (5u * (u32)(n >= 0 ? n + 2 : 1) + 50u);
    kind = rng() % 4 == 0 ? 1 + (int)(rng() % 4) : 0;
    if (kind != 0) {
        u32 t = targets[kind], start;

        if (n < 0 || rng() % 4 == 0)
            widx = rng() % 3;
        else
            widx = 5 + 5 * (rng() % (u32)(n + 1)) + rng() % 5;
        start = (t & ~3u) - 4 * widx;
        if ((s32)start >= 0x1000 && start + bytes <= 0x1F0000u) {
            c->start = start;
            c->place = kind;
            return;
        }
    }
    for (tries = 0; tries < 200; tries++) {
        u32 s = (0x2000u + rng() % (0x1EC000u - bytes)) & ~3u;

        if (clear_of_inputs(s, s + bytes, c)) {
            c->start = s;
            c->place = 0;
            return;
        }
    }
    c->start = 0x00124000u;
    c->place = 0;
}

static void run_case(void) {
    static Stat st;
    Case c;
    int ok, f;

    gen_case(&c);
    run_both(&c, &st);
    ok = fm_equal(&im_c, &im_m) && same_log(&log_c, &log_m);
    if (!ok) {
        fprintf(stderr, "Start_status_strip_draw: random case %u (max %d life %d place %d start 0x%X): the C and the model differ\n", n_cases, c.max, c.life, c.place, c.start);
        (void)fm_cmp("random case", "the C", &im_m, &im_c);
        n_bad++;
    }
    FT_CHECK(ok);
    tot.nospr += st.nospr;
    tot.onespr += st.onespr;
    tot.manyspr += st.manyspr;
    tot.full += st.full;
    tot.part += st.part;
    tot.empty += st.empty;
    tot.align += st.align;
    tot.hrs_big += st.hrs_big;
    tot.min_wrap += st.min_wrap;
    tot.place[c.place]++;
    tot.kpos += (c.sc.k[0] != 0) + (c.sc.k[1] != 0) + (c.sc.k[2] != 0);
    tot.k0 += (c.sc.k[0] == 0) + (c.sc.k[1] == 0) + (c.sc.k[2] == 0);
    tot.fr0 += c.sc.fr0_on && c.sc.fr0 != c.frames;
    tot.fr1 += c.sc.fr1_on && c.sc.fr1 != c.frames;
    tot.dbp += c.sc.dbp_on;
    if (n_cases % 16 == 0) {
        fm_copy(&im_want, &im_m);
        count_far();
    }
    for (f = F_NONE + 1; f < F_NFLAW; f++)
        run_flawed(f);
    n_cases++;
}

void functest_Start_status_strip_draw(void) {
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
    ch_seed(0x61E0Cu);
    for (i = 0; i < 1500; i++)
        run_case();
    if (getenv("FT_COUNTS") != NULL)
        fprintf(stderr,
                "80061E0C counts: cases %u none %u one %u many %u full %u part %u empty %u align %u kpos %u k0 %u fr0 %u fr1 %u dbp %u place %u/%u/%u/%u/%u hrs_big %u min_wrap %u entry checks %u\n",
                n_cases, tot.nospr, tot.onespr, tot.manyspr, tot.full, tot.part, tot.empty, tot.align, tot.kpos, tot.k0, tot.fr0, tot.fr1, tot.dbp, tot.place[0], tot.place[1],
                tot.place[2], tot.place[3], tot.place[4], tot.hrs_big, tot.min_wrap, n_entry_checks);
    FT_CHECK(n_bad == 0);
    FT_CHECK(undo_over == 0);
    FT_CHECK(tot.nospr > 40 && tot.onespr > 40 && tot.manyspr > 200 && tot.full > 500 && tot.part > 500 && tot.empty > 500 && tot.align > 30);
    FT_CHECK(tot.kpos > 800 && tot.k0 > 800 && tot.fr0 > 200 && tot.fr1 > 200 && tot.dbp > 400);
    FT_CHECK(tot.place[1] > 20 && tot.place[2] > 20 && tot.place[3] > 20 && tot.place[4] > 20);
    FT_CHECK(n_far > 90 && n_far_ok == n_far);
    for (f = F_NONE + 1; f < F_NFLAW; f++) {
        if (rej[f] < 3)
            fprintf(stderr, "Start_status_strip_draw: the flawed model %d was rejected only %u times in %u runs\n", f, rej[f], flawruns[f]);
        FT_CHECK(rej[f] >= 3);
    }
    printf("Start_status_strip_draw: %u rows + %u cases; %u far-store controls (all rejected); %u entry-image checks; flawed models rejected:", nrows, n_cases, n_far, n_entry_checks);
    for (f = F_NONE + 1; f < F_NFLAW; f++)
        printf(" %u/%u", rej[f], flawruns[f]);
    printf("\n");
    ft_hook_Start_strip_digits_draw = NULL;
    fm_load(&saved);
}
