/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, table placements, masks and expected values derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `func_800640F0` (src/main/game_80064060.c, 540 bytes, a screen-effect handler that draws a table of sprites, m7-userpath33): the handler of an
 * EffectRec (include/gamehelpers.h; the 12-byte record at Screen_fx_slot) that builds one primitive chain from the scratchpad's primitive pointer and links it into the display buffer's ordering
 * table. The asm is func_800640F0.s of the matching build's split, in the order of its accesses (r = the record, tb = the word r+8, a PS1 address of 16-byte entries):
 *
 *   - tb = the word r+8; start = the word at scratchpad +0x70;
 *   - the head packet: [start+0] = 0x02000000, then param = the SIGNED byte r+4 (read after that store), [start+0] = ((start+0x14) & 0xFFFFFF) | 0x02000000, [start+8] = 0,
 *     [start+4] = 0xE1000000 | param (the sign-extended byte, so a negative one sets the high bits);
 *   - for each entry e of the table (the first one always, the next one only while its halfword at +0 is not negative, i.e. while its byte +1 is not): the sprite at p (p = start + 0x14 at first):
 *     [p+0] = ((p+0x14) & 0xFFFFFF) | 0x04000000, [p+4] = 0x64808080, [p+8] = e[4], [p+0xC] = e[8], [p+0x10] = e[0xC]; then the mode m = the SIGNED byte e+1 (read after the stores):
 *     m = 1: the sprite is kept unless the scratchpad halfword +2 has bit 0x10; m = 2: kept when ((D_800C1B1C / 15) % 60) is even; m = 3: g = the signed halfword D_800B5260; when g >= 0x51
 *     d = ((g - 0x41) >> 4) * 5 is taken off the byte [p+0xC] (wrapping, the rest of the word kept) and added to the halfword [p+0x10] (wrapping); any other m: kept. A kept sprite advances p by 0x14, a skipped
 *     one is overwritten by the next (its stores stay in memory); then e += 0x10 and the loop goes on while the halfword at the new e is >= 0;
 *   - the link: last = p - 0x14; tag = [last]; i = the SIGNED byte r+5; db = D_80098934; ot = [db + 0x70 + 4 i]; [last] = (tag & 0xFF000000) | (ot & 0xFFFFFF); then r+5 and the ordering table word
 *     are read AGAIN; the scratchpad word +0x70 = p; [db + 0x70 + 4 i] = (the word & 0xFF000000) | (start & 0xFFFFFF).
 *
 * There is no callee. Expectations: (1) the literal rows `rows` (hand-derived words): the complete image (the whole RAM and scratchpad) = the entry image plus exactly the row's stores, for the C and
 * for `model()` (the asm in its order of access); the far-store controls (RAM +0x1F0010, scratchpad +0x1F00, applied to both results) must be rejected; (2) the model against the C on seeded random cases
 * (tables of 1 to 40 entries, every mode byte, the pad bit, the frame counter at its edges, the gauge from -0x8000 to 0x7FFF, the signed parameter and slot bytes, and placements that overlay the chain on
 * the record's bytes +4/+5, the entries' data words, D_800C1B1C, D_800B5260 and the ordering table word so that the order of reads and stores is observed): the whole images equal; (3) the flawed models
 * F_* (each reads, tests or stores the way a careless reading of the asm would), each differing from the C on at least three runs.
 *
 * The chain over the record (m7-userpath33 r2): the record's table word is read first and the C holds it, so a chain over the record's words +4/+5/+8 is a valid placement (random kind 1, no longer
 * rejected over +8); three literal rows `ovrows` give the whole image for the reviewer's case (record at the chain + 0x10: the slot byte is the first sprite's tag byte, 0x02 before the tail's relink and 1
 * after it, so the table word of the second access is slot 1's, 0x09120200, where F_OT_CACHED gives 0x07120200), the record under the head packet and the table word under the first sprite's tag; a
 * directed sweep puts the record at every word around chains of 1 to 3 entries (the first or the last sprite skipped too) with eight chained table slots; the accepted counts of every placement kind
 * and of the changed slot byte / table word / record stores are asserted. Tag words are made on local temporaries only through the libgpu accessors (tagword.h, C6). */
#include "chain.h"
#include "fullmem.h"

#include "gamehelpers.h"
#include "memmap.h"
#include "psyq/libgpu.h"
#include "tagword.h"
#include "wraps.h"

/* the handler type and the record the strip handler takes are the shared ones (include/gamehelpers.h) */
_Static_assert(FT_SAME_TYPE(func_800640F0, KindFn), "func_800640F0 vs the screen-effect handler type KindFn");
_Static_assert(FT_SAME_TYPE(func_800640F0, void(EffectRec *)), "func_800640F0 vs void(EffectRec *)");

#define OFF_MAX 0x000B5260u    /* D_800B5260 (halfword) */
#define OFF_FRAMES 0x000C1B1Cu /* D_800C1B1C */
#define OFF_DBP 0x00098934u    /* D_80098934 */
#define OT_BASE 0x70u          /* the ordering table of the display buffer */
#define SCR_PTR 0x70u          /* the scratchpad's primitive pointer */
#define SCR_PAD 2u             /* the scratchpad's pad halfword */
#define ROW_START 0x00124000u
#define ROW_REC 0x00123000u
#define ROW_TBL 0x00125000u
#define DB0 0x001E0000u
#define MAXUNDO 24000u
#define MAXENT 40u
#define ITER_CAP 3000u

#define PS1(off) ((u32)PS1_KSEG0_BASE | (off))
#define RO(addr) ((addr) & 0x1FFFFFu)

/* the deliberately flawed models */
enum {
    F_NONE,
    F_PARAM_U,       /* the parameter byte unsigned */
    F_HEAD_NO_ZERO,  /* [start+8] not cleared */
    F_HEAD_LEN3,     /* the head tag length 3 */
    F_HEAD_NO_LINK,  /* the head tag keeps 0x02000000 */
    F_HEAD_CODE,     /* 0xE0 instead of 0xE1 */
    F_CODE,          /* the sprite colour word 0x65808080 */
    F_LEN5,          /* the sprite tag length 5 */
    F_LINK_SELF,     /* the sprite links to itself (an unmasked link cannot be made through the 24-bit accessor) */
    F_COPY_SWAP,     /* the words +8 and +0xC swapped */
    F_COPY_NO3,      /* the word +0x10 not copied */
    F_PAD_INV,       /* mode 1: the pad bit test inverted */
    F_PAD_BIT20,     /* mode 1: bit 0x20 */
    F_PAD_BYTE,      /* mode 1: the low byte of the halfword only (bit 0x10 of the byte at +2 of the other byte) */
    F_M2_DIV16,      /* mode 2: / 16 */
    F_M2_ODD,        /* mode 2: kept when odd */
    F_M2_MOD61,      /* mode 2: % 61 */
    F_M2_MOD45,      /* mode 2: % 45 */
    F_M2_DIV30,      /* mode 2: / 30 */
    F_M2_S32,        /* mode 2: the counter as a signed word */
    F_M3_GT20,       /* mode 3: g > 0x20 (negative steps for 0x21..0x40) */
    F_M3_GT51,       /* mode 3: g > 0x51 */
    F_M3_STEP4,      /* mode 3: d * 4 */
    F_M3_SHIFT3,     /* mode 3: >> 3 */
    F_M3_BASE40,     /* mode 3: g - 0x40 */
    F_M3_U_PLUS,     /* mode 3: the byte gets + d */
    F_M3_W_MINUS,    /* mode 3: the halfword gets - d */
    F_M3_G_U16,      /* mode 3: g an unsigned halfword */
    F_M3_NO_W,       /* mode 3: the halfword unchanged */
    F_M3_NO_U,       /* mode 3: the byte unchanged */
    F_M3_U_WORD,     /* mode 3: d taken off the whole word */
    F_M3_W_CARRY,    /* mode 3: the halfword add carries into the high half (a 32-bit add) */
    F_M_U8,          /* the mode byte read unsigned (a negative one never matches anyway; 129..131 would be 1..3 with a mask: here mask 0x7F) */
    F_M_MASK3,       /* the mode compared with & 3 */
    F_SKIP_ADV,      /* a skipped sprite advances too */
    F_KEEP_ALWAYS,   /* every sprite kept */
    F_FIRST_CHECK,   /* the end test before the first entry too */
    F_END_GT,        /* the loop goes on while the next halfword is > 0 */
    F_END_U8,        /* the end test on the unsigned byte +1 (never ends) with the cap */
    F_END_LOW,       /* the end test on the byte +0 */
    F_ENT_STEP20,    /* the entry step 0x14 */
    F_MODE_EARLY,    /* the mode read before the sprite stores */
    F_OT_IDX_U8,     /* the slot index unsigned */
    F_OT_IDX0,       /* the slot index 0 */
    F_OT_IDX_PLUS1,  /* the slot index + 1 */
    F_TAG_HEAD,      /* the chain's last tag taken from the head packet */
    F_OT_END,        /* the ordering table word gets the end, not the start */
    F_NO_SCR,        /* the scratchpad pointer not updated */
    F_SCR_START,     /* the scratchpad pointer set to the start */
    F_SCR_PLUS,      /* the scratchpad pointer + 0x14 */
    F_START_REREAD,  /* the start read again from the scratchpad for the link */
    F_TAG_NOMASK,    /* the last tag keeps its address (the ordering table word not merged) */
    F_OT_CACHED,     /* the table word of the second access is the first access' word (the slot byte is still read again) */
    F_IDX_CACHED,    /* the slot byte of the second access is the first access' byte */
    F_TBL_LATE,      /* the record's table word read after the head packet is stored, not first */
    F_NFLAW
};
static int flaw;
#define FL(n) (flaw == (n))

typedef struct {
    u8 b0;
    s8 mode;
    u32 w1, w2, w3;
} Ent;

typedef struct {
    u32 start, rec, tbl, db; /* RAM offsets */
    u32 otaddr;              /* the ordering table word, RAM offset */
    s8 param, midx;
    u16 pad;
    u32 frames;
    s32 gauge;
    u32 ot;
    unsigned n;              /* entries before the terminator */
    Ent e[MAXENT + 1];
    u32 otw[8];              /* all eight slots of the ordering table, when have_otw */
    int have_otw;
    int place;               /* 0 clear, 1 the record's bytes +4/+5, 2 an entry's data, 3 frames, 4 gauge, 5 the ordering table word */
} Case;

typedef struct {
    unsigned place[7], iters, kept, skipped, m0, m1, m1skip, m2, m2skip, m3, m3adj, m3wrap, neg_first, neg_param, neg_idx, head_last, many, idx_chg, ot_chg, rec4w, rec8w, k1_rec4, k1_rec8, k1_idx, sw_cases, sw_idx, sw_ot, sw_rec4, sw_rec8;
    int aborted;
} Stat;

static Case cur;
static FmImg im_base, im_entry, im_m, im_c, im_want;
static unsigned fx_fail, rej[F_NFLAW], flawruns[F_NFLAW], n_far, n_far_ok, n_cases, n_bad, n_skipped_cases;
static Stat tot;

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
static u32 rds16(u32 off) {
    u16 v;

    memcpy(&v, g_scratch + off, 2);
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
static void w16(u32 off, u32 v) {
    u16 h = (u16)v;

    log_old(0, off);
    memcpy(ps1ram + off, &h, 2);
}
static void w8(u32 off, u32 v) {
    log_old(0, off);
    ps1ram[off] = (u8)v;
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
static void model(Stat *st) {
    u32 tbl = RO(rd32(cur.rec + 8));
    u32 start = rds32(SCR_PTR);
    u32 a1 = start + 0x14, p, last, tag, ot, db, ent, m_early = 0, otw;
    s32 prm, mi, mi1;
    unsigned guard = 0;

    st->aborted = 0;
    w32(RO(start), tw_make(2, 0));
    prm = FL(F_PARAM_U) ? (s32)rd8(cur.rec + 4) : (s32)(s8)rd8(cur.rec + 4);
    if (!FL(F_HEAD_NO_LINK))
        w32(RO(start), tw_make(FL(F_HEAD_LEN3) ? 3 : 2, a1));
    if (!FL(F_HEAD_NO_ZERO))
        w32(RO(start) + 8, 0);
    w32(RO(start) + 4, (FL(F_HEAD_CODE) ? 0xE0000000u : 0xE1000000u) | (u32)prm);
    if (prm < 0)
        st->neg_param++;
    p = a1;
    ent = FL(F_TBL_LATE) ? RO(rd32(cur.rec + 8)) : tbl;
    if (!(FL(F_FIRST_CHECK) && (s16)rd16(ent) < 0)) {
        do {
            s32 m;
            int keep = 1;

            if (++guard > ITER_CAP) {
                st->aborted = 1;
                return;
            }
            if (FL(F_MODE_EARLY))
                m_early = rd8(ent + 1);
            w32(RO(p), tw_make(FL(F_LEN5) ? 5 : 4, FL(F_LINK_SELF) ? p : p + 0x14));
            w32(RO(p) + 4, FL(F_CODE) ? 0x65808080u : 0x64808080u);
            w32(RO(p) + 8, rd32(ent + (FL(F_COPY_SWAP) ? 8 : 4)));
            w32(RO(p) + 0xC, rd32(ent + (FL(F_COPY_SWAP) ? 4 : 8)));
            if (!FL(F_COPY_NO3))
                w32(RO(p) + 0x10, rd32(ent + 12));
            m = FL(F_MODE_EARLY) ? (s32)(s8)m_early : FL(F_M_U8) ? (s32)(rd8(ent + 1) & 0x7F) : (s32)(s8)rd8(ent + 1);
            if (FL(F_M_MASK3))
                m &= 3;
            st->iters++;
            switch (m) {
            case 1: {
                u32 pad = rds16(SCR_PAD);
                int hit = FL(F_PAD_BIT20) ? (pad & 0x20) != 0 : FL(F_PAD_BYTE) ? (pad & 0x1000) != 0 : (pad & 0x10) != 0;

                if (FL(F_PAD_INV))
                    hit = !hit;
                st->m1++;
                if (hit) {
                    keep = 0;
                    st->m1skip++;
                }
                break;
            }
            case 2: {
                u32 fr = rd32(OFF_FRAMES);
                u32 u = FL(F_M2_DIV16) ? fr / 16 : FL(F_M2_DIV30) ? fr / 30 : FL(F_M2_S32) ? (u32)((s32)fr / 15) : fr / 15;
                u32 r = FL(F_M2_MOD61) ? u % 61 : FL(F_M2_MOD45) ? u % 45 : u % 60;
                int odd = (r & 1) != 0;

                if (FL(F_M2_ODD))
                    odd = !odd;
                st->m2++;
                if (odd) {
                    keep = 0;
                    st->m2skip++;
                }
                break;
            }
            case 3: {
                s32 g = FL(F_M3_G_U16) ? (s32)(u16)rd16(OFF_MAX) : (s32)(s16)rd16(OFF_MAX);
                int adj = FL(F_M3_GT20) ? g > 0x20 : FL(F_M3_GT51) ? g > 0x51 : g >= 0x51;

                st->m3++;
                if (adj) {
                    s32 base = FL(F_M3_BASE40) ? 0x40 : 0x41;
                    s32 d = FL(F_M3_SHIFT3) ? ((g - base) >> 3) * 5 : ((g - base) >> 4) * (FL(F_M3_STEP4) ? 4 : 5);
                    u32 u = rd8(RO(p) + 0xC), w = rd16(RO(p) + 0x10), wl;

                    st->m3adj++;
                    if ((u - (u32)d) > 0xFFu && (u32)d > u)
                        st->m3wrap++;
                    if (!FL(F_M3_NO_U)) {
                        if (FL(F_M3_U_WORD))
                            w32(RO(p) + 0xC, rd32(RO(p) + 0xC) - (u32)d);
                        else
                            w8(RO(p) + 0xC, FL(F_M3_U_PLUS) ? u + (u32)d : u - (u32)d);
                    }
                    if (!FL(F_M3_NO_W)) {
                        wl = FL(F_M3_W_MINUS) ? w - (u32)d : w + (u32)d;
                        if (FL(F_M3_W_CARRY))
                            w32(RO(p) + 0x10, rd32(RO(p) + 0x10) + (u32)d);
                        else
                            w16(RO(p) + 0x10, wl);
                    }
                }
                break;
            }
            default:
                st->m0++;
                break;
            }
            if (!keep)
                st->skipped++;
            else
                st->kept++;
            if (keep || FL(F_SKIP_ADV) || FL(F_KEEP_ALWAYS))
                p += 0x14;
            ent += FL(F_ENT_STEP20) ? 0x14 : 0x10;
        } while (FL(F_END_GT) ? (s16)rd16(ent) > 0 : FL(F_END_U8) ? 1 : FL(F_END_LOW) ? (s8)rd8(ent) >= 0 : (s16)rd16(ent) >= 0);
    }
    last = p - 0x14;
    if (last == start)
        st->head_last++;
    tag = rd32(RO(FL(F_TAG_HEAD) ? start : last));
    mi = (s32)(s8)rd8(cur.rec + 5);
    if (FL(F_OT_IDX_U8))
        mi = (s32)rd8(cur.rec + 5);
    if (FL(F_OT_IDX0))
        mi = 0;
    if (FL(F_OT_IDX_PLUS1))
        mi += 1;
    if (mi < 0)
        st->neg_idx++;
    mi1 = mi;
    db = RO(rd32(OFF_DBP));
    ot = rd32(db + OT_BASE + 4 * (u32)mi);
    w32(RO(FL(F_TAG_HEAD) ? start : last), FL(F_TAG_NOMASK) ? tag : tw_relink(tag, ot));
    mi = (s32)(s8)rd8(cur.rec + 5);
    if (FL(F_OT_IDX_U8))
        mi = (s32)rd8(cur.rec + 5);
    if (FL(F_OT_IDX0))
        mi = 0;
    if (FL(F_OT_IDX_PLUS1))
        mi += 1;
    if (FL(F_IDX_CACHED))
        mi = mi1;
    if (mi != mi1)
        st->idx_chg++;
    otw = FL(F_OT_CACHED) ? ot : rd32(db + OT_BASE + 4 * (u32)mi);
    if (otw != ot)
        st->ot_chg++;
    if (!FL(F_NO_SCR))
        ws32(SCR_PTR, FL(F_SCR_START) ? start : FL(F_SCR_PLUS) ? p + 0x14 : p);
    if (FL(F_START_REREAD))
        start = rds32(SCR_PTR);
    w32(db + OT_BASE + 4 * (u32)mi, tw_link_to(otw, FL(F_OT_END) ? p : start));
}

/* ---- running both ---- */
static void setup_case(const Case *c) {
    unsigned i;
    u16 h;
    u32 v;

    fm_load(&im_base);
    ps1ram[c->rec + 4] = (u8)c->param;
    ps1ram[c->rec + 5] = (u8)c->midx;
    v = PS1(c->tbl);
    memcpy(ps1ram + c->rec + 8, &v, 4);
    for (i = 0; i <= c->n; i++) {
        u32 at = c->tbl + 16 * i;

        ps1ram[at] = c->e[i].b0;
        ps1ram[at + 1] = (u8)c->e[i].mode;
        memcpy(ps1ram + at + 4, &c->e[i].w1, 4);
        memcpy(ps1ram + at + 8, &c->e[i].w2, 4);
        memcpy(ps1ram + at + 12, &c->e[i].w3, 4);
    }
    h = (u16)c->gauge;
    memcpy(ps1ram + OFF_MAX, &h, 2);
    memcpy(ps1ram + OFF_FRAMES, &c->frames, 4);
    v = PS1(c->db);
    memcpy(ps1ram + OFF_DBP, &v, 4);
    v = PS1(c->start);
    memcpy(g_scratch + SCR_PTR, &v, 4);
    memcpy(g_scratch + SCR_PAD, &c->pad, 2);
    if (c->have_otw)
        for (i = 0; i < 8; i++)
            memcpy(ps1ram + c->db + OT_BASE + 4 * i, &c->otw[i], 4);
    memcpy(ps1ram + c->otaddr, &c->ot, 4);
}

/* the chain, the head and the terminating entry's mode are all written by the case setup or the model; the aborted flag: the model ran away (a garbled table), the case is dropped */
static int run_both(const Case *c, Stat *st) {
    unsigned k;

    cur = *c;
    setup_case(c);
    fm_save(&im_entry);
    memset(st, 0, sizeof(*st));
    un = 0;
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
    for (k = 0; k < un; k++) {
        st->rec4w += !ulog[k].scr && ulog[k].off == ((c->rec + 4) & ~3u);
        st->rec8w += !ulog[k].scr && ulog[k].off == ((c->rec + 8) & ~3u);
    }
    un = 0;
    fm_load(&im_entry);
    func_800640F0(PS1_P(EffectRec, PS1(c->rec)));
    fm_save(&im_c);
    fm_load(&im_entry);
    return 1;
}

static int run_flawed(int f) {
    Stat junk;
    unsigned k;
    int diff = 0;

    flaw = f;
    memset(&junk, 0, sizeof(junk));
    un = 0;
    ulog_on = 1;
    model(&junk);
    ulog_on = 0;
    flaw = F_NONE;
    if (junk.aborted)
        diff = 1; /* a runaway where the C stops is a difference too */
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
    return diff;
}

/* ---- the literal rows ---- */
typedef struct {
    u32 rel, v;
} Wd; /* a word of the image: ROW_START + rel */
typedef struct {
    const char *name;
    s8 param, midx;
    u16 pad;
    u32 frames;
    s32 gauge;
    u32 ot;
    unsigned n;
    Ent e[4];
    Wd w[16];
    u32 end_rel;
    u32 ot_v;
} Row;

#define PADOFF 0x0000
#define E0(m, a, b, c) {0x5A, (m), (a), (b), (c)}
static const Row rows[] = {
    {"one plain sprite", 0x0D, 2, PADOFF, 0, 0, 0x07123456, 1, {E0(0, 0x11111111, 0x22222222, 0x33333333)},
     {{0x00, 0x02124014}, {0x04, 0xE100000D}, {0x08, 0}, {0x14, 0x04123456}, {0x18, 0x64808080}, {0x1C, 0x11111111}, {0x20, 0x22222222}, {0x24, 0x33333333}}, 0x28, 0x07124000},
    {"mode 1 with the pad bit: skipped", 0x0D, 2, 0x0010, 0, 0, 0x07123456, 1, {E0(1, 0x11111111, 0x22222222, 0x33333333)},
     {{0x00, 0x02123456}, {0x04, 0xE100000D}, {0x08, 0}, {0x14, 0x04124028}, {0x18, 0x64808080}, {0x1C, 0x11111111}, {0x20, 0x22222222}, {0x24, 0x33333333}}, 0x14, 0x07124000},
    {"mode 1 without the pad bit: kept", 0x0D, 2, 0xFFEF, 0, 0, 0x07123456, 1, {E0(1, 0x11111111, 0x22222222, 0x33333333)},
     {{0x00, 0x02124014}, {0x04, 0xE100000D}, {0x08, 0}, {0x14, 0x04123456}, {0x18, 0x64808080}, {0x1C, 0x11111111}, {0x20, 0x22222222}, {0x24, 0x33333333}}, 0x28, 0x07124000},
    {"mode 2, counter 14: 14/15 = 0 even: kept", 0x0D, 2, PADOFF, 14, 0, 0x07123456, 1, {E0(2, 0x11111111, 0x22222222, 0x33333333)},
     {{0x00, 0x02124014}, {0x04, 0xE100000D}, {0x08, 0}, {0x14, 0x04123456}, {0x18, 0x64808080}, {0x1C, 0x11111111}, {0x20, 0x22222222}, {0x24, 0x33333333}}, 0x28, 0x07124000},
    {"mode 2, counter 15: 1 odd: skipped", 0x0D, 2, PADOFF, 15, 0, 0x07123456, 1, {E0(2, 0x11111111, 0x22222222, 0x33333333)},
     {{0x00, 0x02123456}, {0x04, 0xE100000D}, {0x08, 0}, {0x14, 0x04124028}, {0x18, 0x64808080}, {0x1C, 0x11111111}, {0x20, 0x22222222}, {0x24, 0x33333333}}, 0x14, 0x07124000},
    {"mode 2, counter 900: 60 % 60 = 0: kept", 0x0D, 2, PADOFF, 900, 0, 0x07123456, 1, {E0(2, 0x11111111, 0x22222222, 0x33333333)},
     {{0x00, 0x02124014}, {0x04, 0xE100000D}, {0x08, 0}, {0x14, 0x04123456}, {0x18, 0x64808080}, {0x1C, 0x11111111}, {0x20, 0x22222222}, {0x24, 0x33333333}}, 0x28, 0x07124000},
    {"mode 2, counter 915: 61 % 60 = 1: skipped", 0x0D, 2, PADOFF, 915, 0, 0x07123456, 1, {E0(2, 0x11111111, 0x22222222, 0x33333333)},
     {{0x00, 0x02123456}, {0x04, 0xE100000D}, {0x08, 0}, {0x14, 0x04124028}, {0x18, 0x64808080}, {0x1C, 0x11111111}, {0x20, 0x22222222}, {0x24, 0x33333333}}, 0x14, 0x07124000},
    {"mode 2, the largest counter: 53 odd: skipped", 0x0D, 2, PADOFF, 0xFFFFFFFFu, 0, 0x07123456, 1, {E0(2, 0x11111111, 0x22222222, 0x33333333)},
     {{0x00, 0x02123456}, {0x04, 0xE100000D}, {0x08, 0}, {0x14, 0x04124028}, {0x18, 0x64808080}, {0x1C, 0x11111111}, {0x20, 0x22222222}, {0x24, 0x33333333}}, 0x14, 0x07124000},
    {"mode 3, gauge 0x50: unchanged", 0x0D, 2, PADOFF, 0, 0x50, 0x07123456, 1, {E0(3, 0x11111111, 0x3E750040, 0x00080010)},
     {{0x00, 0x02124014}, {0x04, 0xE100000D}, {0x08, 0}, {0x14, 0x04123456}, {0x18, 0x64808080}, {0x1C, 0x11111111}, {0x20, 0x3E750040}, {0x24, 0x00080010}}, 0x28, 0x07124000},
    {"mode 3, gauge 0x51: 5 off the byte, 5 on the halfword", 0x0D, 2, PADOFF, 0, 0x51, 0x07123456, 1, {E0(3, 0x11111111, 0x3E750040, 0x00080010)},
     {{0x00, 0x02124014}, {0x04, 0xE100000D}, {0x08, 0}, {0x14, 0x04123456}, {0x18, 0x64808080}, {0x1C, 0x11111111}, {0x20, 0x3E75003B}, {0x24, 0x00080015}}, 0x28, 0x07124000},
    {"mode 3, gauge 0x61: 10", 0x0D, 2, PADOFF, 0, 0x61, 0x07123456, 1, {E0(3, 0x11111111, 0x3E750040, 0x00080010)},
     {{0x00, 0x02124014}, {0x04, 0xE100000D}, {0x08, 0}, {0x14, 0x04123456}, {0x18, 0x64808080}, {0x1C, 0x11111111}, {0x20, 0x3E750036}, {0x24, 0x0008001A}}, 0x28, 0x07124000},
    {"mode 3, gauge 0x7FFF: 10215, both wrap", 0x0D, 2, PADOFF, 0, 0x7FFF, 0x07123456, 1, {E0(3, 0x11111111, 0x3E750040, 0x00080010)},
     {{0x00, 0x02124014}, {0x04, 0xE100000D}, {0x08, 0}, {0x14, 0x04123456}, {0x18, 0x64808080}, {0x1C, 0x11111111}, {0x20, 0x3E750059}, {0x24, 0x000827F7}}, 0x28, 0x07124000},
    {"mode 3, a negative gauge: unchanged", 0x0D, 2, PADOFF, 0, -5, 0x07123456, 1, {E0(3, 0x11111111, 0x3E750040, 0x00080010)},
     {{0x00, 0x02124014}, {0x04, 0xE100000D}, {0x08, 0}, {0x14, 0x04123456}, {0x18, 0x64808080}, {0x1C, 0x11111111}, {0x20, 0x3E750040}, {0x24, 0x00080010}}, 0x28, 0x07124000},
    {"mode 3, the byte wraps below 0, the halfword wraps past 0xFFFF without a carry", 0x0D, 2, PADOFF, 0, 0x51, 0x07123456, 1, {E0(3, 0x11111111, 0x3E750002, 0x0008FFFE)},
     {{0x00, 0x02124014}, {0x04, 0xE100000D}, {0x08, 0}, {0x14, 0x04123456}, {0x18, 0x64808080}, {0x1C, 0x11111111}, {0x20, 0x3E7500FD}, {0x24, 0x00080003}}, 0x28, 0x07124000},
    {"a skipped sprite is overwritten by the next", 0x0D, 2, 0x0010, 0, 0, 0x07123456, 2, {E0(1, 0x11111111, 0x22222222, 0x33333333), E0(0, 0xAAAA0001, 0xAAAA0002, 0xAAAA0003)},
     {{0x00, 0x02124014}, {0x04, 0xE100000D}, {0x08, 0}, {0x14, 0x04123456}, {0x18, 0x64808080}, {0x1C, 0xAAAA0001}, {0x20, 0xAAAA0002}, {0x24, 0xAAAA0003}}, 0x28, 0x07124000},
    {"two kept sprites (modes 4 and 0x7F are not special)", 0x0D, 2, PADOFF, 0, 0, 0x07123456, 2, {E0(4, 0x11111111, 0x22222222, 0x33333333), E0(0x7F, 0xAAAA0001, 0xAAAA0002, 0xAAAA0003)},
     {{0x00, 0x02124014}, {0x04, 0xE100000D}, {0x08, 0}, {0x14, 0x04124028}, {0x18, 0x64808080}, {0x1C, 0x11111111}, {0x20, 0x22222222}, {0x24, 0x33333333},
      {0x28, 0x04123456}, {0x2C, 0x64808080}, {0x30, 0xAAAA0001}, {0x34, 0xAAAA0002}, {0x38, 0xAAAA0003}}, 0x3C, 0x07124000},
    {"a negative mode in the first entry is still drawn", 0x0D, 2, PADOFF, 0, 0, 0x07123456, 1, {E0(-1, 0x11111111, 0x22222222, 0x33333333)},
     {{0x00, 0x02124014}, {0x04, 0xE100000D}, {0x08, 0}, {0x14, 0x04123456}, {0x18, 0x64808080}, {0x1C, 0x11111111}, {0x20, 0x22222222}, {0x24, 0x33333333}}, 0x28, 0x07124000},
    {"a negative parameter sets the high bits", -128, 2, PADOFF, 0, 0, 0x07123456, 1, {E0(0, 0x11111111, 0x22222222, 0x33333333)},
     {{0x00, 0x02124014}, {0x04, 0xFFFFFF80}, {0x08, 0}, {0x14, 0x04123456}, {0x18, 0x64808080}, {0x1C, 0x11111111}, {0x20, 0x22222222}, {0x24, 0x33333333}}, 0x28, 0x07124000},
    {"the slot index -1 (a signed byte)", 0x0D, -1, PADOFF, 0, 0, 0x07123456, 1, {E0(0, 0x11111111, 0x22222222, 0x33333333)},
     {{0x00, 0x02124014}, {0x04, 0xE100000D}, {0x08, 0}, {0x14, 0x04123456}, {0x18, 0x64808080}, {0x1C, 0x11111111}, {0x20, 0x22222222}, {0x24, 0x33333333}}, 0x28, 0x07124000},
    {"the slot index 7", 0x0D, 7, PADOFF, 0, 0, 0x07123456, 1, {E0(0, 0x11111111, 0x22222222, 0x33333333)},
     {{0x00, 0x02124014}, {0x04, 0xE100000D}, {0x08, 0}, {0x14, 0x04123456}, {0x18, 0x64808080}, {0x1C, 0x11111111}, {0x20, 0x22222222}, {0x24, 0x33333333}}, 0x28, 0x07124000},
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
    c->param = r->param;
    c->midx = r->midx;
    c->pad = r->pad;
    c->frames = r->frames;
    c->gauge = r->gauge;
    c->ot = r->ot;
    c->otaddr = DB0 + OT_BASE + 4 * (u32)(s32)r->midx;
    c->n = r->n;
    for (i = 0; i < r->n; i++)
        c->e[i] = r->e[i];
    c->e[r->n].b0 = 0x77;
    c->e[r->n].mode = -1;
    c->e[r->n].w1 = c->e[r->n].w2 = c->e[r->n].w3 = 0xDEADBEEFu;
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
    put(&im_want, c.otaddr, r->ot_v);
    memcpy(im_want.scr + SCR_PTR, &(u32){PS1(ROW_START + r->end_rel)}, 4);
    ok = ok && !fm_cmp(r->name, "the C", &im_want, &im_c) && !fm_cmp(r->name, "the model", &im_want, &im_m);
    if (!ok) {
        fx_fail++;
        fprintf(stderr, "func_800640F0: row %u (%s) failed\n", idx + 1, r->name);
    }
    FT_CHECK(ok);
    count_far();
    for (f = F_NONE + 1; f < F_NFLAW; f++)
        run_flawed(f);
    return ok;
}

/* ---- the literal rows with the chain over the record (the whole image: the entry image plus exactly these stores) ---- */
#define OV_S 0x00120200u /* the chain's start: the link of its first tag has the byte 0x02 at +1 */
typedef struct {
    const char *name;
    s32 rec_rel;     /* the record's offset from the chain's start */
    s8 param, midx;
    unsigned n;
    Ent e[3];
    u32 otw[8];      /* the eight slots of the ordering table at entry */
    Wd w[16];        /* the stores around the chain: OV_S + rel */
    u32 end_rel;
    unsigned ot_idx; /* the slot that changes */
    u32 ot_v;
    int must_rej[3]; /* flawed models that must differ on this row */
} OvRow;

static const OvRow ovrows[] = {
    /* the reviewer's case: the record's bytes +4/+5 are the first sprite's tag word. The first slot byte is 0x02 (the tag's link 0x120228); the relinked tag 0x04000123 makes it 1; the table word read again
     * is slot 1's. The model that keeps the first word gives 0x07120200 in slot 1. */
    {"the record at the chain + 0x10: the slot byte changes under the tail", 0x10, 0x0D, 2, 1, {E0(0, 0x11111111, 0x22222222, 0x33333333)},
     {0x11000001, 0x09045678, 0x07000123, 0x0C0555AA, 0x13000004, 0x14000005, 0x15000006, 0x16000007},
     {{0x00, 0x02120214}, {0x04, 0xE100000D}, {0x08, 0}, {0x14, 0x04000123}, {0x18, 0x64808080}, {0x1C, 0x11111111}, {0x20, 0x22222222}, {0x24, 0x33333333}}, 0x28, 1, 0x09120200,
     {F_OT_CACHED, F_IDX_CACHED, 0}},
    /* the record under the head packet: its parameter byte is read before the head's stores, its slot byte (0xE100000D's byte 1) after them, and its table word is zeroed by the head after the first access */
    {"the record at the chain start: slot byte from the head's word", 0, 0x0D, 5, 1, {E0(0, 0x11111111, 0x22222222, 0x33333333)},
     {0x0B0ABCDE, 0x21010101, 0x22020202, 0x23030303, 0x24040404, 0x25050505, 0x26060606, 0x27070707},
     {{0x00, 0x02120214}, {0x04, 0xE100000D}, {0x08, 0}, {0x14, 0x040ABCDE}, {0x18, 0x64808080}, {0x1C, 0x11111111}, {0x20, 0x22222222}, {0x24, 0x33333333}}, 0x28, 0, 0x0B120200,
     {F_TBL_LATE, 0, 0}},
    /* the record's table word is the first sprite's tag word: the sprite overwrites it, the second entry is still found */
    {"the record's table word under the first sprite's tag", 0xC, 0x0D, 3, 2, {E0(0, 0x11111111, 0x22222222, 0x33333333), E0(0, 0xAAAA0001, 0xAAAA0002, 0xAAAA0003)},
     {0x11000001, 0x21010101, 0x22020202, 0x0C0555AA, 0x24040404, 0x25050505, 0x26060606, 0x27070707},
     {{0x00, 0x02120214}, {0x04, 0xE100000D}, {0x08, 0}, {0x14, 0x04120228}, {0x18, 0x64808080}, {0x1C, 0x11111111}, {0x20, 0x22222222}, {0x24, 0x33333333},
      {0x28, 0x040555AA}, {0x2C, 0x64808080}, {0x30, 0xAAAA0001}, {0x34, 0xAAAA0002}, {0x38, 0xAAAA0003}}, 0x3C, 3, 0x0C120200,
     {0, 0, 0}},
};

static void fill_ov_case(const OvRow *r, Case *c) {
    unsigned i;

    memset(c, 0, sizeof(*c));
    c->start = OV_S;
    c->rec = (u32)((s32)OV_S + r->rec_rel);
    c->tbl = ROW_TBL;
    c->db = DB0;
    c->param = r->param;
    c->midx = r->midx;
    c->n = r->n;
    for (i = 0; i < r->n; i++)
        c->e[i] = r->e[i];
    c->e[r->n].b0 = 0x77;
    c->e[r->n].mode = -1;
    c->e[r->n].w1 = c->e[r->n].w2 = c->e[r->n].w3 = 0xDEADBEEFu;
    for (i = 0; i < 8; i++)
        c->otw[i] = r->otw[i];
    c->have_otw = 1;
    c->ot = r->otw[(unsigned)r->midx & 7];
    c->otaddr = DB0 + OT_BASE + 4 * (u32)(s32)r->midx;
}

static void ov_row_run(const OvRow *r, unsigned idx) {
    static Stat st;
    Case c;
    unsigned k;
    int ok, f, j;

    fill_ov_case(r, &c);
    ok = run_both(&c, &st);
    fm_copy(&im_want, &im_entry);
    for (k = 0; k < sizeof(r->w) / sizeof(r->w[0]); k++)
        if (r->w[k].rel != 0 || r->w[k].v != 0 || k == 0)
            put(&im_want, OV_S + r->w[k].rel, r->w[k].v);
    put(&im_want, DB0 + OT_BASE + 4 * r->ot_idx, r->ot_v);
    memcpy(im_want.scr + SCR_PTR, &(u32){PS1(OV_S + r->end_rel)}, 4);
    ok = ok && !fm_cmp(r->name, "the C", &im_want, &im_c) && !fm_cmp(r->name, "the model", &im_want, &im_m);
    if (!ok) {
        fx_fail++;
        fprintf(stderr, "func_800640F0: overlap row %u (%s) failed\n", idx + 1, r->name);
    }
    FT_CHECK(ok);
    count_far();
    for (f = F_NONE + 1; f < F_NFLAW; f++) {
        int d = run_flawed(f);

        for (j = 0; j < 3; j++)
            if (r->must_rej[j] == f) {
                if (!d)
                    fprintf(stderr, "func_800640F0: overlap row %u: the flawed model %d was not rejected\n", idx + 1, f);
                FT_CHECK(d);
            }
    }
}

/* ---- the directed sweep: the record at every word around a chain of 1 to 3 entries, with the ordering table slots chained so that a slot byte changed under the tail is another slot ---- */
static void sweep(void) {
    unsigned n, var;
    int j;

    for (n = 1; n <= 3; n++)
        for (var = 0; var < 3; var++)
            for (j = -3; j <= (int)(5 * (n + 2)) + 2; j++) {
                static Stat st;
                Case c;
                unsigned i;
                int ok, f;

                memset(&c, 0, sizeof(c));
                c.start = OV_S;
                c.rec = (u32)((s32)OV_S + 4 * j);
                c.tbl = ROW_TBL;
                c.db = DB0;
                c.param = (s8)(j * 7 - 20);
                c.midx = (s8)(j & 7);
                c.n = n;
                for (i = 0; i <= n; i++) {
                    c.e[i].b0 = (u8)(i + 1);
                    c.e[i].mode = (s8)(i == n ? -1 : 0);
                    c.e[i].w1 = 0x01020304u + 0x01010101u * i;
                    c.e[i].w2 = 0x05060705u + 0x01010101u * i;
                    c.e[i].w3 = 0x00010203u + 0x02020202u * i;
                }
                if (var == 1) {
                    c.e[0].mode = 1; /* the first sprite is skipped (the pad bit) */
                    c.pad = 0x10;
                } else if (var == 2) {
                    c.e[n - 1].mode = 2; /* the last sprite is skipped (15 / 15 = 1, odd) */
                    c.frames = 15;
                }
                for (i = 0; i < 8; i++)
                    c.otw[i] = ((0x10u + i) << 24) | (((i + 3) & 7u) << 8) | (0x20u + i);
                c.have_otw = 1;
                c.ot = c.otw[(unsigned)c.midx & 7];
                c.otaddr = DB0 + OT_BASE + 4 * (u32)(s32)c.midx;
                c.place = 1;
                ok = run_both(&c, &st) && fm_equal(&im_c, &im_m);
                if (!ok) {
                    fprintf(stderr, "func_800640F0: sweep n %u variant %u rec offset %d: the C and the model differ\n", n, var, 4 * j);
                    n_bad++;
                }
                FT_CHECK(ok);
                tot.sw_cases++;
                tot.sw_idx += st.idx_chg != 0;
                tot.sw_ot += st.ot_chg != 0;
                tot.sw_rec4 += st.rec4w != 0;
                tot.sw_rec8 += st.rec8w != 0;
                for (f = F_NONE + 1; f < F_NFLAW; f++)
                    (void)run_flawed(f);
            }
}

/* ---- the random cases ---- */
static s32 pick_gauge(void) {
    static const s32 edge[] = {0x50, 0x51, 0x52, 0x40, 0x41, 0x60, 0x61, 0x7FFF, -0x8000, -1, 0, 0x8000, 0xFFFF, 0x4F, 0x11, 0x71};

    return rng() % 3 == 0 ? edge[rng() % (sizeof(edge) / sizeof(edge[0]))] : rnd(-20, 0x200);
}

static u32 pick_counter(void) {
    static const u32 edge[] = {0, 1, 14, 15, 29, 30, 899, 900, 901, 914, 915, 0xFFFFFFFFu, 0x7FFFFFFFu, 0x7FFFFFFFu + 1u};
    u32 r = rng() % 5;

    if (r == 0)
        return edge[rng() % (sizeof(edge) / sizeof(edge[0]))];
    if (r == 1)
        return 15u * (rng() % 130) + (rng() % 3) - 1u;
    if (r == 2)
        return 15u * 60u * (rng() % 2000) + 15u * (rng() % 3) + (rng() % 2);
    return rng();
}

static s8 pick_mode(void) {
    switch (rng() % 12) {
    case 0: case 1: case 2: return 0;
    case 3: case 4: case 5: return 1;
    case 6: case 7: return 2;
    case 8: case 9: return 3;
    case 10: return (s8)rnd(4, 127);
    default: return (s8)rnd(0, 127);
    }
}

static s8 pick_midx(void) {
    static const s8 edge[] = {-1, -2, -8, 7, 0, 1, 127, -128, 16, 15};

    return rng() % 3 == 0 ? edge[rng() % (sizeof(edge) / sizeof(edge[0]))] : (s8)rnd(0, 7);
}

static int in_range(u32 lo, u32 hi, u32 a, u32 b) {
    return lo < b && a < hi;
}

/* a region that avoids every input of the function and the other regions of the case */
static int clear_of_inputs(u32 lo, u32 hi, const Case *c) {
    return !in_range(lo, hi, OFF_DBP, OFF_DBP + 4) && !in_range(lo, hi, OFF_MAX, OFF_MAX + 4) && !in_range(lo, hi, OFF_FRAMES, OFF_FRAMES + 4) &&
           !in_range(lo, hi, c->otaddr, c->otaddr + 4) && !in_range(lo, hi, c->rec, c->rec + 12) && !in_range(lo, hi, c->tbl, c->tbl + 16 * (c->n + 1));
}

static void gen_case(Case *c) {
    unsigned i, kind, tries;
    u32 bytes, widx, t = 0;
    int ok;

    memset(c, 0, sizeof(*c));
    c->param = (s8)rnd(-128, 127);
    if (rng() % 3 == 0)
        c->param = (s8)rnd(0, 20);
    c->midx = pick_midx();
    c->pad = (u16)(rng() % 3 == 0 ? (rng() % 2 ? 0x10 : 0) : rng());
    c->frames = pick_counter();
    c->gauge = pick_gauge();
    c->ot = rng();
    c->n = rng() % 6 == 0 ? 1 + rng() % MAXENT : 1 + rng() % 5;
    for (i = 0; i <= c->n; i++) {
        c->e[i].b0 = (u8)rng();
        c->e[i].mode = i == c->n ? (s8)(rng() % 3 == 0 ? -128 : -(s32)(1 + rng() % 127)) : pick_mode();
        c->e[i].w1 = rng();
        c->e[i].w2 = rng();
        c->e[i].w3 = rng();
    }
    if (rng() % 8 == 0)
        c->e[0].mode = (s8)(-(s32)(1 + rng() % 127)); /* the first entry is drawn whatever its mode */
    bytes = 0x14u * (c->n + 3);
    kind = rng() % 4 == 0 ? 1 + rng() % 6 : 0;
    for (tries = 0; tries < 400; tries++) {
        u32 db, rec, tbl, start;

        db = (0x3000u + 4 * (rng() % 0x70000u)) & ~3u;
        rec = (0x3000u + 4 * (rng() % 0x70000u)) & ~3u;
        tbl = (0x3000u + 4 * (rng() % 0x70000u)) & ~3u;
        start = (0x3000u + 4 * (rng() % 0x70000u)) & ~3u;
        c->db = db;
        c->otaddr = db + OT_BASE + 4 * (u32)(s32)c->midx;
        if ((s32)c->otaddr < 0x2000 || c->otaddr > 0x1E0000u)
            continue;
        c->rec = rec;
        c->tbl = tbl;
        c->start = start;
        ok = !in_range(rec, rec + 12, tbl, tbl + 16 * (c->n + 1)) && !in_range(c->otaddr, c->otaddr + 4, rec, rec + 12) && !in_range(c->otaddr, c->otaddr + 4, tbl, tbl + 16 * (c->n + 1)) &&
             !in_range(rec, rec + 12, OFF_MAX, OFF_FRAMES + 4) && !in_range(tbl, tbl + 16 * (c->n + 1), OFF_MAX, OFF_MAX + 4) && !in_range(tbl, tbl + 16 * (c->n + 1), OFF_FRAMES, OFF_FRAMES + 4) &&
             !in_range(tbl, tbl + 16 * (c->n + 1), OFF_DBP, OFF_DBP + 4) && !in_range(rec, rec + 12, OFF_DBP, OFF_DBP + 4) && !in_range(c->otaddr, c->otaddr + 4, OFF_MAX, OFF_MAX + 4) &&
             !in_range(c->otaddr, c->otaddr + 4, OFF_FRAMES, OFF_FRAMES + 4) && !in_range(c->otaddr, c->otaddr + 4, OFF_DBP, OFF_DBP + 4);
        if (!ok)
            continue;
        switch (kind) {
        case 1: t = rec + 4; break;                                                   /* the bytes +4/+5 */
        case 2: t = tbl + 16 * (rng() % (c->n + 1)) + 4 * (1 + rng() % 3); break;     /* an entry's data word */
        case 3: t = OFF_FRAMES; break;
        case 4: t = OFF_MAX; break;
        case 5: t = c->otaddr; break;
        case 6: break;
        default: break;
        }
        if (kind == 6) {
            /* the table's first entry inside the first sprite: its bytes are rewritten by that sprite's own stores before the mode is read */
            start = ((0x3000u + 4 * (rng() % 0x70000u)) & ~3u);
            tbl = start + 0x14 + 4 * (rng() % 5);
            c->start = start;
            c->tbl = tbl;
            if (start + 0x14 * (c->n + 3) + 0x10000u > 0x1E0000u || in_range(start, start + 0x14 * (c->n + 3) + 0x10000u, OFF_DBP, OFF_DBP + 4) ||
                in_range(start, start + 0x14 * (c->n + 3) + 0x10000u, rec, rec + 12) || in_range(start, start + 0x14 * (c->n + 3) + 0x10000u, c->otaddr, c->otaddr + 4) ||
                in_range(start, start + 0x14 * (c->n + 3) + 0x10000u, OFF_MAX, OFF_MAX + 4) || in_range(start, start + 0x14 * (c->n + 3) + 0x10000u, OFF_FRAMES, OFF_FRAMES + 4))
                continue;
            if (in_range(rec, rec + 12, tbl, tbl + 16 * (c->n + 1)))
                continue;
            c->place = 6;
            return;
        }
        if (kind != 0) {
            widx = 3 + rng() % (5u * (c->n + 2) - 3);
            if (rng() % 3 == 0)
                widx = rng() % 3;
            if (kind == 5 && rng() % 2 == 0)
                widx = 5 * (1 + rng() % (c->n + 1));
            start = t - 4 * widx;
            if ((s32)start < 0x2000 || start + bytes > 0x1E0000u)
                continue;
            c->start = start;
            c->place = (int)kind;
            /* the chain may cover the record, the table or the ordering table word only where the kind says so */
            if (kind != 1 && in_range(start, start + bytes, rec, rec + 12))
                continue;
            if (kind != 2 && in_range(start, start + bytes, tbl, tbl + 16 * (c->n + 1)))
                continue;
            if (kind != 5 && in_range(start, start + bytes, c->otaddr, c->otaddr + 4))
                continue;
            if (kind != 3 && in_range(start, start + bytes, OFF_FRAMES, OFF_FRAMES + 4))
                continue;
            if (kind != 4 && in_range(start, start + bytes, OFF_MAX, OFF_MAX + 4))
                continue;
            if (in_range(start, start + bytes, OFF_DBP, OFF_DBP + 4))
                continue;
            /* kind 1 may cover the record's table word too: the asm holds the table address in a register from its first access */
            /* an entry's mode halfword (+0) must stay out of the chain: a garbled loop test is not a case */
            if (kind == 2) {
                unsigned j;
                int bad = 0;

                for (j = 0; j <= c->n; j++)
                    if (in_range(start, start + bytes, tbl + 16 * j, tbl + 16 * j + 4))
                        bad = 1;
                if (bad)
                    continue;
            }
            return;
        }
        if (clear_of_inputs(start, start + bytes, c)) {
            c->place = 0;
            return;
        }
    }
    c->db = DB0;
    c->otaddr = DB0 + OT_BASE + 4 * (u32)(s32)c->midx;
    c->rec = ROW_REC;
    c->tbl = ROW_TBL;
    c->start = ROW_START;
    c->place = 0;
}

static void run_case(void) {
    static Stat st;
    Case c;
    int ok, f;

    gen_case(&c);
    if (!run_both(&c, &st)) {
        n_skipped_cases++;
        return;
    }
    ok = fm_equal(&im_c, &im_m);
    if (!ok) {
        fprintf(stderr, "func_800640F0: random case %u (n %u place %d start 0x%X rec 0x%X tbl 0x%X): the C and the model differ\n", n_cases, c.n, c.place, c.start, c.rec, c.tbl);
        (void)fm_cmp("random case", "the C", &im_m, &im_c);
        n_bad++;
    }
    FT_CHECK(ok);
    tot.iters += st.iters;
    tot.kept += st.kept;
    tot.skipped += st.skipped;
    tot.m0 += st.m0;
    tot.m1 += st.m1;
    tot.m1skip += st.m1skip;
    tot.m2 += st.m2;
    tot.m2skip += st.m2skip;
    tot.m3 += st.m3;
    tot.m3adj += st.m3adj;
    tot.m3wrap += st.m3wrap;
    tot.neg_param += st.neg_param;
    tot.neg_idx += st.neg_idx;
    tot.head_last += st.head_last;
    tot.many += c.n > 5;
    tot.neg_first += (unsigned)(c.e[0].mode < 0);
    tot.idx_chg += st.idx_chg;
    tot.ot_chg += st.ot_chg;
    tot.rec4w += st.rec4w;
    tot.rec8w += st.rec8w;
    if (c.place == 1) {
        tot.k1_rec4 += st.rec4w != 0;
        tot.k1_rec8 += st.rec8w != 0;
        tot.k1_idx += st.idx_chg != 0;
    }
    tot.place[c.place]++;
    if (n_cases % 16 == 0) {
        fm_copy(&im_want, &im_m);
        count_far();
    }
    for (f = F_NONE + 1; f < F_NFLAW; f++)
        run_flawed(f);
    n_cases++;
}

void functest_func_800640F0(void) {
    static FmImg saved;
    unsigned i, nrows = (unsigned)(sizeof(rows) / sizeof(rows[0]));
    int f;

    fm_save(&saved);
    fm_pattern();
    fm_save(&im_base);
    for (i = 0; i < nrows; i++)
        row_run(&rows[i], i);
    for (i = 0; i < sizeof(ovrows) / sizeof(ovrows[0]); i++)
        ov_row_run(&ovrows[i], i);
    nrows += (unsigned)(sizeof(ovrows) / sizeof(ovrows[0]));
    FT_CHECK(fx_fail == 0);
    FT_CHECK(n_far == 2 * nrows && n_far_ok == n_far);
    sweep();
    ch_seed(0x640F0u);
    while (n_cases < 3000)
        run_case();
    if (getenv("FT_COUNTS") != NULL)
        fprintf(stderr,
                "800640F0 counts: cases %u dropped %u iters %u kept %u skipped %u m0 %u m1 %u/%u m2 %u/%u m3 %u adj %u wrap %u neg_param %u neg_idx %u head_last %u many %u neg_first %u far %u\n", n_cases,
                n_skipped_cases, tot.iters, tot.kept, tot.skipped, tot.m0, tot.m1, tot.m1skip, tot.m2, tot.m2skip, tot.m3, tot.m3adj, tot.m3wrap, tot.neg_param, tot.neg_idx, tot.head_last,
                tot.many, tot.neg_first, n_far);
    if (getenv("FT_COUNTS") != NULL) {
        fprintf(stderr, "800640F0 placements: clear %u rec %u (rec4 %u rec8 %u idx %u) entry %u frames %u gauge %u otword %u inside %u; idx_chg %u ot_chg %u rec4w %u rec8w %u\n", tot.place[0], tot.place[1], tot.k1_rec4,
                tot.k1_rec8, tot.k1_idx, tot.place[2], tot.place[3], tot.place[4], tot.place[5], tot.place[6], tot.idx_chg, tot.ot_chg, tot.rec4w, tot.rec8w);
        fprintf(stderr, "800640F0 sweep: cases %u idx_chg %u ot_chg %u rec4 %u rec8 %u\n", tot.sw_cases, tot.sw_idx, tot.sw_ot, tot.sw_rec4, tot.sw_rec8);
    }
    FT_CHECK(n_bad == 0);
    FT_CHECK(undo_over == 0);
    FT_CHECK(tot.m1skip > 200 && tot.m1 - tot.m1skip > 200 && tot.m2skip > 200 && tot.m2 - tot.m2skip > 200 && tot.m3adj > 200 && tot.m3 - tot.m3adj > 100 && tot.m0 > 500);
    FT_CHECK(tot.neg_param > 300 && tot.neg_idx > 100 && tot.head_last > 50 && tot.many > 100 && tot.neg_first > 100 && tot.m3wrap > 50);
    FT_CHECK(n_far > 90 && n_far_ok == n_far);
    /* the accepted placements of each promised overlap category (kind 1 now reaches the record's table word too) */
    FT_CHECK(tot.place[1] > 90 && tot.place[2] > 80 && tot.place[3] > 80 && tot.place[4] > 80 && tot.place[5] > 80 && tot.place[6] > 80);
    FT_CHECK(tot.k1_rec4 > 60 && tot.k1_rec8 > 60 && tot.k1_idx >= 3);
    FT_CHECK(tot.sw_cases == 234 && tot.sw_idx >= 9 && tot.sw_ot >= 9 && tot.sw_rec4 > 60 && tot.sw_rec8 > 60);
    for (f = F_NONE + 1; f < F_NFLAW; f++) {
        if (rej[f] < 3)
            fprintf(stderr, "func_800640F0: the flawed model %d was rejected only %u times in %u runs\n", f, rej[f], flawruns[f]);
        FT_CHECK(rej[f] >= 3);
    }
    printf("func_800640F0: %u rows + %u cases (%u dropped); %u far-store controls (all rejected); flawed models rejected:", nrows, n_cases, n_skipped_cases, n_far);
    for (f = F_NONE + 1; f < F_NFLAW; f++)
        printf(" %u/%u", rej[f], flawruns[f]);
    printf("\n");
    fm_load(&saved);
}
