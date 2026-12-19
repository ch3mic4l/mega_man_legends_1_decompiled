/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, event numbers, table slots and expected words derived by hand from the asm. */
/* Equivalence test of `Stg_watch_init` of the st00 overlay (src/ovl/st00/text_80111718.c, MATCHING since m7-swfix16, MATCHING again since m7-stagerule1; the C symbol of the PC build is st00__Stg_watch_init): the reset of a
 * stage-object record at the start of a stage. The expectation comes from the original asm, read instruction by instruction (Stg_watch_init.s of the matching
 * build's split):
 *
 *   - byte +0 = 1, bytes +0x1D and +0x1C = 0xFF; the word +0x14 = the word at (the table address St00_watch_lists_by_stage[Game_stage] + 4 * D_800C1B61), both bytes signed (lb),
 *     the table address a word of the slot (a PS1 address, KSEG0 or KSEG1 here); the word +0x18 = 0; the bytes St00_watch_spawn_pairs = 0xFF and St00_watch_first_spawn_id = 0xFF;
 *   - the stage byte, unsigned compared with 0x1E (sltiu), picks one of the 30 slots of the jump table jtbl_8010027C (head data of the overlay; the slots decoded
 *     from the .word list and the target blocks, a throw-away script, not from the C): slot 0 -> event 0x630, 9 and 14 -> 0x610, 19 -> 0x620, 20 -> 0x609,
 *     26 -> 0x605, 29 -> 0x604, every other slot (so also 25 and 28) and every other value (30 and above, negative) none; an event goes to Sce_flag_clear
 *     (clears the bit 0x80 >> (event & 7) of the byte Sce_flag[event >> 3]; the events here are below 0x640, so the lists it also keeps are not touched);
 *   - byte +8 = 1, then Stg_watch_update(record), the real C callee (its own test: st00_Stg_watch_update.c). With the record just reset (R's key +0x1C = 0xFF, St00_watch_first_spawn_id = 0xFF) the
 *     callee does only this to the image: each entry of the list the word +0x14 addresses whose key is not -1 and whose box holds the player's cell sets R's word +0x18 =
 *     the entry's address (the last such entry wins) and R's byte +8 = 2; at the end the four pad words are copied to D_801224E0 / DC / E4 / E8. An entry with the key -1
 *     is the callee's branch A, which the byte St00_watch_first_spawn_id = 0xFF turns into nothing. (Until Stg_watch_update was C this test defined a recording double of it, with a snapshot of the
 *     image at its entry and three changes of byte +0, byte +8 and the word +0x14 so that a store after the call showed in the final image. The real callee changes none of
 *     those three bytes in the same way: a store after the call is now seen through what the callee reads, below.)
 *
 * Expectations. (1) The literal rows: the complete image (record 0x40 bytes, the event flags, the pad copies and the pair array, the four pad words, the player's halfwords, the
 * stage and entry bytes, the slot table, the word tables, the six entry lists and the target records) = the initial image with only the changes listed by hand (`want`), the
 * callee's changes included: they are derived by hand from the six lists (L0 empty; L1 one entry, key 7, in the player's box; L2 two entries, keys -1 and 5, both in the box; L3 key 0
 * in the box; L4 key 7 outside the box; L5 key -1 in the box). (2) `model()`, the asm's code over the same bytes with its own arithmetic (no call of Sce_flag_clear: the flag
 * clear is written out) and the real callee, run first on the initial image, then everything is restored and the C runs: model == literal == C on the whole image. The
 * collateral-store control (`fi_control`) and the model-only controls (`g_wrong` 1..10, each must be rejected by the literal rows): 9 delays the St00_watch_first_spawn_id store until after
 * the call (the callee's branch A then processes a stale pair whose edge sets a flag), 10 delays the +0x1C store (the callee then compares the entries' keys with the old
 * byte). The old control 10, the event clear after the call, is now an equivalent mutant: on this path the callee neither reads nor sets a flag (branch A is off, B reads no
 * pair), so the order of the clear is not observable and the control was replaced. (3) Seeded random cases with the paths counted: every event, no event (stage in range, stage >=
 * 30, negative), both signs of the entry byte, both KSEG0 and KSEG1 table addresses, every list. */
#include "functest.h"

#include "fullimg.h"

#include "common.h"
#include "ovl/stgrec.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <fcntl.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

void st00__Stg_watch_init(void *rec);
void st00__Stg_watch_update(StgRec *rec);

#define REC_OFF 0x001F0000u
#define REC_LEN 0x40u
#define FLG_OFF 0x000BE378u /* Sce_flag */
#define FLG_LEN 0x100u
#define FB_OFF 0x001224D0u /* the pad copies D_801224DC.. (0xC..0x1B), St00_watch_spawn_pairs, St00_watch_first_spawn_id (0x1C, 0x1D) and the pair array after them */
#define FB_LEN 0x30u
#define LST_OFF 0x001F2000u /* the six entry lists, 0x100 apart, a window of 0x40 bytes each */
#define LST_LEN 0x40u
#define NLST 6u
#define TGT_OFF 0x001F3000u /* the target records of the entries: record 0 at +0x40, the flag number at +0x14 of each; slot -1 is at +0x28 */
#define TGT_LEN 0x80u
#define TGT_BASE 0x40u
#define PL_OFF 0x000B51C4u /* Player_work_pos: the player's halfwords */
#define PL_LEN 0x10u
#define GS_OFF 0x000C1B50u /* Game_stage 0xC1B60, D_800C1B61 */
#define GS_LEN 0x20u
#define SLT_OFF 0x0011C698u /* St00_watch_lists_by_stage - 0x200: the slot table, 256 slots for the signed stage byte */
#define SLT_LEN 0x400u
#define WT_OFF 0x00180E00u /* the word tables: 9 of them, 0x400 apart, each used from -0x200 to +0x1FC */
#define WT_LEN 0x2400u
#define NTAB 8u
#define TAB_BASE(k) (0x00181000u + 0x400u * (k)) /* the table's address (low 21 bits) */

static const u32 curoff[4] = {0x000987E8u, 0x00098B20u, 0x000987CCu, 0x000989CCu};   /* the pad words of the classes 0x20, 0x40, 0x60, 0xE0 */
static const u32 prevoff[4] = {0x001224E0u, 0x001224DCu, 0x001224E4u, 0x001224E8u};  /* their copies */

typedef struct {
    u8 rec[REC_LEN];
    u8 flg[FLG_LEN];
    u8 fb[FB_LEN];
    u8 lst[NLST][LST_LEN];
    u8 tgt[TGT_LEN];
    u8 cur[16];
    u8 pl[PL_LEN];
    u8 gs[GS_LEN];
    u8 slt[SLT_LEN];
    u8 wt[WT_LEN];
} Img;

typedef struct {
    u8 pre[REC_LEN];
    s8 stage, idx;
    u32 slot;      /* the slot's table address word */
    u32 flg_fill;  /* the flag bytes' fill selector */
    int has_word;  /* the table word at idx is V */
    u32 word;      /* the list address (KSEG0 or KSEG1) the table word holds */
    s16 px, pz;    /* the player's position halfwords */
    u32 cur[4], prev[4];
    u32 salt;      /* which list the other table words address */
} Case;

static u32 rng_state = 0x111718u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}
static u32 rd32(const u8 *p) { u32 v; memcpy(&v, p, 4); return v; }
static void wr32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static u8 sentinel(u32 k) { return (u8)(0xA5u ^ (k * 0x2Fu) ^ (k >> 8)); }

static int g_wrong;
static unsigned fx_fail;
#define RK(c) do { if (!(c)) { fx_fail++; fprintf(stderr, "st00 Stg_watch_init (%s): check failed: %s (line %d)\n", what, #c, __LINE__); } } while (0)

/* the stage's event by the jump table of the asm */
static u32 event_of(u32 stage_byte) {
    u32 s = stage_byte & 0xFF;
    if (s >= 30)
        return 0;
    switch (s) {
    case 0: return 0x630;
    case 9: case 14: return 0x610;
    case 19: return 0x620;
    case 20: return 0x609;
    case 26: return 0x605;
    case 29: return 0x604;
    default: return 0;
    }
}

#define LA(n, k1) (((k1) ? PS1_KSEG1_BASE : PS1_KSEG0_BASE) + LST_OFF + 0x100u * (n))

static void put_entry(u8 *e, s16 id, s16 key, s8 x, s8 z, u8 w, u8 h) {
    /* PS1-layout: a watch-list entry, id +0, key +2, x +4, z +5, w +6, h +7, target address +8 */
    memcpy(e + 0, &id, 2);
    memcpy(e + 2, &key, 2);
    e[4] = (u8)x;
    e[5] = (u8)z;
    e[6] = w;
    e[7] = h;
    wr32(e + 8, PS1_KSEG0_BASE + TGT_OFF + TGT_BASE);
}

/* the six lists: L0 empty; L1 one entry (key 7) whose box holds the cell (3, 5); L2 two entries (keys -1 and 5), both with that box; L3 key 0, that box; L4 key 7, a box
 * far away; L5 key -1, that box. The box (1, 2, 3, 4): the cell offsets (2, 3) are below (3, 4). */
static void put_lists(void) {
    u32 n;
    s16 end = -1;
    u8 *l;

    for (n = 0; n < NLST; n++)
        for (l = ps1ram + LST_OFF + 0x100u * n; l < ps1ram + LST_OFF + 0x100u * n + LST_LEN; l++)
            *l = sentinel(0x700 + n * 0x40 + (u32)(l - (ps1ram + LST_OFF + 0x100u * n)));
    memcpy(ps1ram + LST_OFF + 0x000, &end, 2);
    put_entry(ps1ram + LST_OFF + 0x100, 1, 7, 1, 2, 3, 4);
    memcpy(ps1ram + LST_OFF + 0x100 + 12, &end, 2);
    put_entry(ps1ram + LST_OFF + 0x200, 2, -1, 1, 2, 3, 4);
    put_entry(ps1ram + LST_OFF + 0x200 + 12, 3, 5, 1, 2, 3, 4);
    memcpy(ps1ram + LST_OFF + 0x200 + 24, &end, 2);
    put_entry(ps1ram + LST_OFF + 0x300, 4, 0, 1, 2, 3, 4);
    memcpy(ps1ram + LST_OFF + 0x300 + 12, &end, 2);
    put_entry(ps1ram + LST_OFF + 0x400, 5, 7, -4, -4, 2, 2);
    memcpy(ps1ram + LST_OFF + 0x400 + 12, &end, 2);
    put_entry(ps1ram + LST_OFF + 0x500, 6, -1, 1, 2, 3, 4);
    memcpy(ps1ram + LST_OFF + 0x500 + 12, &end, 2);
}

static void setup(const Case *c) {
    u32 k;

    memcpy(ps1ram + REC_OFF, c->pre, REC_LEN);
    for (k = 0; k < FLG_LEN; k++)
        ps1ram[FLG_OFF + k] = (c->flg_fill & 1) ? 0xFF : sentinel(0x100 + k);
    if (c->flg_fill & 1) {
        ps1ram[FLG_OFF + 0x24] = 0xEF; /* the flags the callee's branch A would set (0x123: byte 0x24 bit 0x10; 0xF1: byte 0x1E bit 0x40) are clear */
        ps1ram[FLG_OFF + 0x1E] = 0xBF;
    }
    for (k = 0; k < FB_LEN; k++)
        ps1ram[FB_OFF + k] = sentinel(0x200 + k);
    /* the pair array before the call: St00_watch_first_spawn_id a code of the class 0x20, the pair after it ends the list (a store of St00_watch_first_spawn_id after the call, or a wrong value, is read by the
     * callee's branch A) */
    ps1ram[FB_OFF + 0x1D] = 0x25;
    ps1ram[FB_OFF + 0x1F] = 0xFF;
    for (k = 0; k < 4; k++) {
        wr32(ps1ram + curoff[k], c->cur[k]);
        wr32(ps1ram + prevoff[k], c->prev[k]);
    }
    for (k = 0; k < GS_LEN; k++)
        ps1ram[GS_OFF + k] = sentinel(0x300 + k);
    ps1ram[GS_OFF + 0x10] = (u8)c->stage;
    ps1ram[GS_OFF + 0x11] = (u8)c->idx;
    /* the slot table: every slot a table address, KSEG0 or KSEG1, of the 8 tables */
    for (k = 0; k < 256; k++) {
        u32 t = (k * 5 + (k >> 3)) % NTAB;
        wr32(ps1ram + SLT_OFF + 4 * k, ((k & 1) ? PS1_KSEG1_BASE : PS1_KSEG0_BASE) + TAB_BASE(t));
    }
    /* the word tables: every word the address of one of the six lists (any wrong lookup still lands on a list) */
    for (k = 0; k < WT_LEN / 4; k++)
        wr32(ps1ram + WT_OFF + 4 * k, LA((k * 5 + c->salt) % NLST, k & 1));
    wr32(ps1ram + SLT_OFF + 4 * (u32)(u8)(s32)(c->stage + 128), c->slot); /* the slot: SLT_OFF is the address of slot -128 */
    if (c->has_word)
        wr32(ps1ram + (c->slot & 0x1FFFFFu) + 4 * (s32)c->idx, c->word);
    put_lists();
    for (k = 0; k < TGT_LEN; k++)
        ps1ram[TGT_OFF + k] = sentinel(0x800 + k);
    wr32(ps1ram + TGT_OFF + TGT_BASE - 24 + 0x14, 0x123); /* the flag of slot -1 (byte 0x24, bit 0x10): the stale pair's edge sets it */
    wr32(ps1ram + TGT_OFF + TGT_BASE + 0x14, 0xF1);
    for (k = 0; k < PL_LEN; k++)
        ps1ram[PL_OFF + k] = sentinel(0x900 + k);
    memcpy(ps1ram + PL_OFF, &c->px, 2);
    memcpy(ps1ram + PL_OFF + 4, &c->pz, 2);
}
static void snap(Img *im) {
    u32 n, k;

    memcpy(im->rec, ps1ram + REC_OFF, REC_LEN);
    memcpy(im->flg, ps1ram + FLG_OFF, FLG_LEN);
    memcpy(im->fb, ps1ram + FB_OFF, FB_LEN);
    for (n = 0; n < NLST; n++)
        memcpy(im->lst[n], ps1ram + LST_OFF + 0x100u * n, LST_LEN);
    memcpy(im->tgt, ps1ram + TGT_OFF, TGT_LEN);
    for (k = 0; k < 4; k++)
        memcpy(im->cur + 4 * k, ps1ram + curoff[k], 4);
    memcpy(im->pl, ps1ram + PL_OFF, PL_LEN);
    memcpy(im->gs, ps1ram + GS_OFF, GS_LEN);
    memcpy(im->slt, ps1ram + SLT_OFF, SLT_LEN);
    memcpy(im->wt, ps1ram + WT_OFF, WT_LEN);
}
static void put(const Img *im) {
    u32 n, k;

    memcpy(ps1ram + REC_OFF, im->rec, REC_LEN);
    memcpy(ps1ram + FLG_OFF, im->flg, FLG_LEN);
    memcpy(ps1ram + FB_OFF, im->fb, FB_LEN);
    for (n = 0; n < NLST; n++)
        memcpy(ps1ram + LST_OFF + 0x100u * n, im->lst[n], LST_LEN);
    memcpy(ps1ram + TGT_OFF, im->tgt, TGT_LEN);
    for (k = 0; k < 4; k++)
        memcpy(ps1ram + curoff[k], im->cur + 4 * k, 4);
    memcpy(ps1ram + PL_OFF, im->pl, PL_LEN);
    memcpy(ps1ram + GS_OFF, im->gs, GS_LEN);
    memcpy(ps1ram + SLT_OFF, im->slt, SLT_LEN);
    memcpy(ps1ram + WT_OFF, im->wt, WT_LEN);
}

typedef struct {
    u32 n, ev[8], s25, s28, none_in, none_hi, none_neg, idx_neg, idx_pos, k0, k1, lst[NLST];
} Cnt;
static Cnt cnt;

/* the asm */
static void model(const Case *c) {
    u8 *r = ps1ram + REC_OFF;
    s32 stage = (s8)ps1ram[GS_OFF + 0x10];
    s32 idx = (s8)ps1ram[GS_OFF + 0x11];
    u32 tbl, ev;

    (void)c;
    /* PS1-layout: the record bytes +0, +8, +0x1C, +0x1D and its words +0x14, +0x18 (the asm's stores) */
    r[0] = 1;
    r[0x1D] = 0xFF;
    if (g_wrong != 10)
        r[0x1C] = (u8)(g_wrong == 4 ? 0 : 0xFF);
    tbl = rd32(ps1ram + SLT_OFF + 4 * (u32)(stage + 128));
    if (g_wrong == 1)
        idx = (u8)idx;
    wr32(r + 0x14, rd32(ps1ram + (tbl & 0x1FFFFFu) + 4 * idx));
    wr32(r + 0x18, g_wrong == 2 ? 1u : 0u);
    ps1ram[FB_OFF + 0x1C] = 0xFF;
    if (g_wrong != 9)
        ps1ram[FB_OFF + 0x1D] = (u8)(g_wrong == 5 ? 0x7F : 0xFF);
    ev = event_of((u32)stage & 0xFF);
    if (g_wrong == 3 && ev == 0x609)
        ev = 0x620;
    if (g_wrong == 6 && stage >= 30 && stage < 40)
        ev = 0x630;
    if (g_wrong == 7 && ev == 0x610 && stage == 14)
        ev = 0;
    if (ev != 0)
        ps1ram[FLG_OFF + (ev >> 3)] &= (u8)~(0x80u >> (ev & 7));
    r[8] = (u8)(g_wrong == 8 ? 0 : 1);
    st00__Stg_watch_update((StgRec *)r);
    /* 9, 10: the stores the asm makes before the call, made after it */
    if (g_wrong == 9)
        ps1ram[FB_OFF + 0x1D] = 0xFF;
    if (g_wrong == 10)
        r[0x1C] = 0xFF;
}

typedef struct {
    int has;
    Img want; /* the image after the call */
} Lit;

static int run_case(const Case *c, const char *what, const Lit *lit) {
    Img img_m, img_c;
    int ok = 1;
    u32 k;

    setup(c);
    model(c);
    snap(&img_m);

    setup(c);
    st00__Stg_watch_init(ps1ram + REC_OFF);
    snap(&img_c);
    if (memcmp(&img_m, &img_c, sizeof(Img)) != 0) {
        for (k = 0; k < sizeof(Img); k++)
            if (((u8 *)&img_m)[k] != ((u8 *)&img_c)[k]) {
                fprintf(stderr, "st00 Stg_watch_init (%s): the image differs from the model at offset 0x%X: C 0x%02X, model 0x%02X\n", what, k, ((u8 *)&img_c)[k], ((u8 *)&img_m)[k]);
                break;
            }
        ok = 0;
    }
    if (lit != NULL && lit->has) {
        if (fi_cmp(what, "the C", (const u8 *)&lit->want, (const u8 *)&img_c, 0, sizeof(Img)))
            ok = 0;
        if (fi_cmp(what, "the model", (const u8 *)&lit->want, (const u8 *)&img_m, 0, sizeof(Img)))
            ok = 0;
        RK(fi_control((const u8 *)&lit->want, (const u8 *)&img_c, (const u8 *)&img_m, sizeof(Img)));
    }
    if (!ok)
        fx_fail++;
    if (g_wrong == 0)
        FT_CHECK(ok);
    if (g_wrong == 0) {
        u32 ev = event_of((u32)(u8)c->stage);
        cnt.n++;
        if (ev == 0x630) cnt.ev[0]++;
        else if (ev == 0x610) cnt.ev[((u8)c->stage == 9) ? 1 : 2]++;
        else if (ev == 0x620) cnt.ev[3]++;
        else if (ev == 0x609) cnt.ev[4]++;
        else if (ev == 0x605) cnt.ev[5]++;
        else if (ev == 0x604) cnt.ev[6]++;
        else if (c->stage < 0) cnt.none_neg++;
        else if (c->stage >= 30) cnt.none_hi++;
        else cnt.none_in++;
        if ((u8)c->stage == 25) cnt.s25++;
        if ((u8)c->stage == 28) cnt.s28++;
        if (c->idx < 0) cnt.idx_neg++; else cnt.idx_pos++;
        if ((c->slot & 0xE0000000u) == PS1_KSEG1_BASE) cnt.k1++; else cnt.k0++;
        cnt.lst[((c->word & 0x1FFFFFu) - LST_OFF) / 0x100u]++;
    }
    return ok;
}

/* ---- the literal rows ---- */
typedef struct {
    const char *what;
    s8 stage, idx;
    u32 slot;
    u32 word;  /* the list address LA(n, k1) */
    u32 ev;    /* the event cleared, 0 none */
} Row;
static const Row rows[] = {
    {"stage 0: event 0x630, entry 0, L1", 0, 0, PS1_KSEG0_BASE + 0x00181000u, LA(1, 0), 0x630},
    {"stage 9: event 0x610, entry 3, L2", 9, 3, PS1_KSEG0_BASE + 0x00181400u, LA(2, 0), 0x610},
    {"stage 14: event 0x610, entry -2 (a negative entry byte), L3 in KSEG1", 14, -2, PS1_KSEG0_BASE + 0x00181800u, LA(3, 1), 0x610},
    {"stage 19: event 0x620, the table in KSEG1, L1 in KSEG1", 19, 1, PS1_KSEG1_BASE + 0x00181C00u, LA(1, 1), 0x620},
    {"stage 20: event 0x609 (bit 0x40 of byte 0xC1), L4", 20, 5, PS1_KSEG0_BASE + 0x00182000u, LA(4, 0), 0x609},
    {"stage 25: no event (the slot before 26), L5", 25, 7, PS1_KSEG0_BASE + 0x00182400u, LA(5, 0), 0},
    {"stage 26: event 0x605, L5", 26, 7, PS1_KSEG0_BASE + 0x00182400u, LA(5, 0), 0x605},
    {"stage 28: no event (the slot before 29), L2", 28, -1, PS1_KSEG0_BASE + 0x00182800u, LA(2, 1), 0},
    {"stage 29: event 0x604 (the last slot of the jump table), L2", 29, -1, PS1_KSEG0_BASE + 0x00182800u, LA(2, 1), 0x604},
    {"stage 1: no event, L0", 1, 2, PS1_KSEG0_BASE + 0x00181000u, LA(0, 0), 0},
    {"stage 30: no event (outside the jump table), L1", 30, 0, PS1_KSEG0_BASE + 0x00181800u, LA(1, 0), 0},
    {"stage -1: no event (unsigned compare), L3", -1, 0, PS1_KSEG0_BASE + 0x00181C00u, LA(3, 0), 0},
    {"stage -128: no event, L2", -128, -128, PS1_KSEG0_BASE + 0x00182000u, LA(2, 0), 0},
    {"stage 127, entry 127: no event, L0 in KSEG1", 127, 127, PS1_KSEG1_BASE + 0x00182400u, LA(0, 1), 0},
};

/* R's key byte before the call, by list: the old byte a store after the call would leave to the callee (L1: the entry's own key 7; L2: the second entry's 5; L3: 0) */
static const u8 prekey[NLST] = {0x00, 7, 5, 0, 7, 0xFF};

static void make_lit(const Row *w, Case *c, Lit *lit) {
    Img init;
    u8 *r;
    u32 k, n = ((w->word & 0x1FFFFFu) - LST_OFF) / 0x100u;

    memset(c, 0, sizeof(*c));
    for (k = 0; k < REC_LEN; k++)
        c->pre[k] = sentinel(0x6000 + k);
    c->pre[0x1C] = prekey[n];
    c->stage = w->stage;
    c->idx = w->idx;
    c->slot = w->slot;
    c->flg_fill = 1;
    c->has_word = 1;
    c->word = w->word;
    c->px = 0x0600; /* the cell 3 */
    c->pz = 0x0A00; /* the cell 5 */
    c->cur[0] = 0;          /* with the pair (code 0x25, bit 0x04000000) the stale array holds: an edge */
    c->prev[0] = 0x04000000u;
    c->cur[1] = c->prev[1] = 0x0A0B0C0Du;
    c->cur[2] = 0;          /* an edge of the code 0x7F (bit 1) */
    c->prev[2] = 1;
    c->cur[3] = 0x13572468u;
    c->prev[3] = 0xFEDCBA98u;
    c->salt = 1;
    setup(c);
    snap(&init);
    memset(lit, 0, sizeof(*lit));
    lit->has = 1;
    lit->want = init;
    r = lit->want.rec;
    /* PS1-layout: the record bytes +0, +8, +0x1C, +0x1D and its words +0x14, +0x18 (the asm's stores) */
    r[0] = 1;
    r[0x1D] = 0xFF;
    r[0x1C] = 0xFF;
    wr32(r + 0x14, w->word);
    wr32(r + 0x18, 0);
    r[8] = 1;
    /* the callee, by list: L1, L2, L3 hold an entry with a key other than -1 whose box holds the player (the last such entry wins); L0, L4, L5 none */
    if (n == 1 || n == 3) {
        wr32(r + 0x18, w->word); /* PS1-layout */
        r[8] = 2; /* PS1-layout */
    } else if (n == 2) {
        wr32(r + 0x18, w->word + 12); /* PS1-layout */
        r[8] = 2; /* PS1-layout */
    }
    lit->want.fb[0x1C] = 0xFF;
    lit->want.fb[0x1D] = 0xFF;
    for (k = 0; k < 4; k++)
        wr32(lit->want.fb + (prevoff[k] - FB_OFF), c->cur[k]);
    if (w->ev != 0)
        lit->want.flg[w->ev >> 3] &= (u8)~(0x80u >> (w->ev & 7));
}

static void run_rows(void) {
    unsigned i;

    for (i = 0; i < sizeof(rows) / sizeof(rows[0]); i++) {
        Case c;
        Lit lit;

        make_lit(&rows[i], &c, &lit);
        run_case(&c, rows[i].what, &lit);
    }
}

static void model_controls(void) {
    int w, saved, nul;

    fflush(stderr);
    saved = dup(2);
    nul = open("/dev/null", O_WRONLY);
    if (saved >= 0 && nul >= 0)
        dup2(nul, 2);
    for (w = 1; w <= 10; w++) {
        unsigned before = fx_fail;

        g_wrong = w;
        run_rows();
        g_wrong = 0;
        if (saved >= 0 && nul >= 0) {
            fflush(stderr);
            dup2(saved, 2);
        }
        if (fx_fail == before)
            fprintf(stderr, "st00 Stg_watch_init: the wrong model %d is not rejected by any row\n", w);
        FT_CHECK(fx_fail > before);
        fx_fail = before;
        if (saved >= 0 && nul >= 0)
            dup2(nul, 2);
    }
    if (saved >= 0 && nul >= 0) {
        fflush(stderr);
        dup2(saved, 2);
    }
    if (saved >= 0)
        close(saved);
    if (nul >= 0)
        close(nul);
}

static void gen_case(Case *c) {
    static const s8 stages[] = {0, 9, 14, 19, 20, 25, 26, 28, 29};
    static const u8 keys[] = {0xFF, 0, 5, 7};
    u32 k, t;

    memset(c, 0, sizeof(*c));
    for (k = 0; k < REC_LEN; k++)
        c->pre[k] = (u8)rng();
    if (rng() % 2 == 0)
        c->pre[0x1C] = keys[rng() % 4];
    c->stage = (rng() % 2 == 0) ? stages[rng() % 9] : (s8)rng();
    c->idx = (rng() % 4 == 0) ? (s8)((rng() & 1) ? 127 : -128) : (s8)rng();
    t = rng() % NTAB;
    c->slot = ((rng() & 1) ? PS1_KSEG1_BASE : PS1_KSEG0_BASE) + TAB_BASE(t);
    c->flg_fill = rng();
    c->has_word = (rng() % 4 != 0);
    c->word = LA(rng() % NLST, rng() & 1);
    c->salt = rng();
    c->px = (s16)((s32)(rng() % 12) * 512 - 2048 + (s32)(rng() % 512));
    c->pz = (s16)((s32)(rng() % 12) * 512 - 2048 + (s32)(rng() % 512));
    for (k = 0; k < 4; k++) {
        c->cur[k] = rng();
        c->prev[k] = (rng() % 3 == 0) ? c->cur[k] : rng();
    }
}

void functest_st00_Stg_watch_init(void) {
    static Img saved;
    u32 i;
    unsigned fails0;

    snap(&saved);
    fx_fail = 0;
    run_rows();
    FT_CHECK(fx_fail == 0);
    model_controls();
    memset(&cnt, 0, sizeof(cnt));
    fails0 = fx_fail;
    for (i = 0; i < 40000; i++) {
        Case c;
        char what[32];

        gen_case(&c);
        snprintf(what, sizeof(what), "seeded %u", i);
        run_case(&c, what, NULL);
    }
    FT_CHECK(fx_fail == fails0);
    if (getenv("FT_COUNTS") != NULL)
        fprintf(stderr, "st00 Stg_watch_init: n %u ev %u %u %u %u %u %u %u s25 %u s28 %u none in %u hi %u neg %u idx- %u idx+ %u k0 %u k1 %u lists %u %u %u %u %u %u\n", cnt.n, cnt.ev[0],
                cnt.ev[1], cnt.ev[2], cnt.ev[3], cnt.ev[4], cnt.ev[5], cnt.ev[6], cnt.s25, cnt.s28, cnt.none_in, cnt.none_hi, cnt.none_neg, cnt.idx_neg, cnt.idx_pos, cnt.k0, cnt.k1,
                cnt.lst[0], cnt.lst[1], cnt.lst[2], cnt.lst[3], cnt.lst[4], cnt.lst[5]);
    for (i = 0; i < 7; i++)
        FT_CHECK(cnt.ev[i] > 150);
    FT_CHECK(cnt.s25 > 150 && cnt.s28 > 150 && cnt.none_in > 150 && cnt.none_hi > 150 && cnt.none_neg > 150 && cnt.idx_neg > 150 && cnt.idx_pos > 150 && cnt.k0 > 150 && cnt.k1 > 150);
    for (i = 0; i < NLST; i++)
        FT_CHECK(cnt.lst[i] > 150);
    put(&saved);
}
