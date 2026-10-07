/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, event numbers, table slots and expected words derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `func_80111718` of the st00 overlay (src/ovl/st00/text.c; the C symbol of the PC build is st00__func_80111718): the reset of a
 * stage-object record at the start of a stage. The expectation comes from the original asm, read instruction by instruction (func_80111718.s of the matching
 * build's split):
 *
 *   - byte +0 = 1, bytes +0x1D and +0x1C = 0xFF; the word +0x14 = the word at (the table address D_8011C898[Game_stage] + 4 * D_800C1B61), both bytes signed (lb),
 *     the table address a word of the slot (a PS1 address, KSEG0 or KSEG1 here); the word +0x18 = 0; the bytes D_801224EC = 0xFF and D_801224ED = 0xFF;
 *   - the stage byte, unsigned compared with 0x1E (sltiu), picks one of the 30 slots of the jump table jtbl_8010027C (head data of the overlay; the slots decoded
 *     from the .word list and the target blocks, a throw-away script, not from the C): slot 0 -> event 0x630, 9 and 14 -> 0x610, 19 -> 0x620, 20 -> 0x609,
 *     26 -> 0x605, 29 -> 0x604, every other slot (so also 25 and 28) and every other value (30 and above, negative) none; an event goes to func_8001DCD0
 *     (clears the bit 0x80 >> (event & 7) of the byte D_800BE378[event >> 3]; the events here are below 0x640, so the lists it also keeps are not touched);
 *   - byte +8 = 1, then func_80111810(record). func_80111810 is still asm (1216 bytes): this test defines its own `st00__func_80111810`, a recording double (the
 *     closure's stub is weak, so the test's definition wins): the count of its calls, its argument, a snapshot of the whole image at its entry (what the real
 *     callee reads: the record, D_801224EC/D_801224ED, the event flags), and a change of byte +0, byte +8 and the word +0x14 so that a store after the call shows
 *     in the final image. When func_80111810 becomes C, this double is deleted and the callee's own effects join the image.
 *
 * Expectations. (1) The literal rows: the complete image (record 0x40 bytes, the event flags, the two flag bytes, the stage and entry bytes, the slot table, the word
 * tables) = the initial image with only the changes listed by hand, both the image the double sees at its entry (`entry`: every store before the call done, none
 * after it) and the final one (`want`: the entry image plus the double's changes). (2) `model()`, the asm's code over the same bytes with its own arithmetic (no call of
 * func_8001DCD0: the flag clear is written out), run first on the initial image, then everything is restored and the C runs: model == literal == C on the whole
 * image (and the model's entry image = the C's entry image = the literal entry image). The collateral-store control (`fi_control`) and the model-only controls
 * (`g_wrong` 1..10, each must be rejected by the literal rows; 9 and 10 delay the D_801224ED store and the event clear until after the call, which only the entry image shows). (3) Seeded random cases
 * with the paths counted: every event, no event (stage in range, stage >= 30, negative), both signs of the entry byte, both KSEG0 and KSEG1 table addresses. */
#include "functest.h"

#include "fullimg.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <fcntl.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

void st00__func_80111718(void *rec);

#define REC_OFF 0x001F0000u
#define REC_LEN 0x40u
#define FLG_OFF 0x000BE378u /* D_800BE378 */
#define FLG_LEN 0x100u
#define FB_OFF 0x001224E8u /* D_801224EC, D_801224ED and margins */
#define FB_LEN 0x10u
#define GS_OFF 0x000C1B50u /* Game_stage 0xC1B60, D_800C1B61 */
#define GS_LEN 0x20u
#define SLT_OFF 0x0011C698u /* D_8011C898 - 0x200: the slot table, 256 slots for the signed stage byte */
#define SLT_LEN 0x400u
#define WT_OFF 0x00180E00u /* the word tables: 9 of them, 0x400 apart, each used from -0x200 to +0x1FC */
#define WT_LEN 0x2400u
#define NTAB 8u
#define TAB_BASE(k) (0x00181000u + 0x400u * (k)) /* the table's address (low 21 bits) */

typedef struct {
    u8 rec[REC_LEN];
    u8 flg[FLG_LEN];
    u8 fb[FB_LEN];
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
    u32 word;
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
#define RK(c) do { if (!(c)) { fx_fail++; fprintf(stderr, "st00 func_80111718 (%s): check failed: %s (line %d)\n", what, #c, __LINE__); } } while (0)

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

static void setup(const Case *c) {
    u32 k, j;

    memcpy(ps1ram + REC_OFF, c->pre, REC_LEN);
    for (k = 0; k < FLG_LEN; k++)
        ps1ram[FLG_OFF + k] = (c->flg_fill & 1) ? 0xFF : sentinel(0x100 + k);
    for (k = 0; k < FB_LEN; k++)
        ps1ram[FB_OFF + k] = sentinel(0x200 + k);
    for (k = 0; k < GS_LEN; k++)
        ps1ram[GS_OFF + k] = sentinel(0x300 + k);
    ps1ram[GS_OFF + 0x10] = (u8)c->stage;
    ps1ram[GS_OFF + 0x11] = (u8)c->idx;
    /* the slot table: every slot a table address, KSEG0 or KSEG1, of the 8 tables */
    for (k = 0; k < 256; k++) {
        u32 t = (k * 5 + (k >> 3)) % NTAB;
        wr32(ps1ram + SLT_OFF + 4 * k, ((k & 1) ? PS1_KSEG1_BASE : PS1_KSEG0_BASE) + TAB_BASE(t));
    }
    for (k = 0; k < WT_LEN; k++)
        ps1ram[WT_OFF + k] = sentinel(0x400 + k);
    wr32(ps1ram + SLT_OFF + 4 * (u32)(u8)(s32)(c->stage + 128), c->slot); /* the slot: SLT_OFF is the address of slot -128 */
    (void)j;
    if (c->has_word)
        wr32(ps1ram + (c->slot & 0x1FFFFFu) + 4 * (s32)c->idx, c->word);
}
static void snap(Img *im) {
    memcpy(im->rec, ps1ram + REC_OFF, REC_LEN);
    memcpy(im->flg, ps1ram + FLG_OFF, FLG_LEN);
    memcpy(im->fb, ps1ram + FB_OFF, FB_LEN);
    memcpy(im->gs, ps1ram + GS_OFF, GS_LEN);
    memcpy(im->slt, ps1ram + SLT_OFF, SLT_LEN);
    memcpy(im->wt, ps1ram + WT_OFF, WT_LEN);
}

static u32 callee_calls;
static void *callee_arg;
static Img entry_img; /* the image at the double's entry */
/* the double of the asm callee (overrides the closure's weak stub) */
void st00__func_80111810(void *rec) {
    u8 *r = rec;
    u32 v;

    callee_calls++;
    callee_arg = rec;
    snap(&entry_img);
    /* it changes what the function stored before the call, so a store after the call (or a missing one before it) shows: byte +0 += 0x10, byte +8 += 0x20, the word +0x14 ^= 0x0F0F0F0F */
    r[0] = (u8)(r[0] + 0x10);
    r[8] = (u8)(r[8] + 0x20);
    memcpy(&v, r + 0x14, 4);
    v ^= 0x0F0F0F0Fu;
    memcpy(r + 0x14, &v, 4);
}

typedef struct {
    u32 n, ev[8], s25, s28, none_in, none_hi, none_neg, idx_neg, idx_pos, k0, k1;
} Cnt;
static Cnt cnt;

/* the asm */
static void model(const Case *c) {
    u8 *r = ps1ram + REC_OFF;
    s32 stage = (s8)ps1ram[GS_OFF + 0x10];
    s32 idx = (s8)ps1ram[GS_OFF + 0x11];
    u32 tbl, ev;

    (void)c;
    r[0] = 1;
    r[0x1D] = 0xFF;
    r[0x1C] = (u8)(g_wrong == 4 ? 0 : 0xFF);
    tbl = rd32(ps1ram + SLT_OFF + 4 * (u32)(stage + 128));
    if (g_wrong == 1)
        idx = (u8)idx;
    wr32(r + 0x14, rd32(ps1ram + (tbl & 0x1FFFFFu) + 4 * idx));
    wr32(r + 0x18, g_wrong == 2 ? 1u : 0u);
    ps1ram[FB_OFF + 4] = 0xFF;
    if (g_wrong != 9)
        ps1ram[FB_OFF + 5] = (u8)(g_wrong == 5 ? 0x7F : 0xFF);
    ev = event_of((u32)stage & 0xFF);
    if (g_wrong == 3 && ev == 0x609)
        ev = 0x620;
    if (g_wrong == 6 && stage >= 30 && stage < 40)
        ev = 0x630;
    if (g_wrong == 7 && ev == 0x610 && stage == 14)
        ev = 0;
    if (ev != 0 && g_wrong != 10)
        ps1ram[FLG_OFF + (ev >> 3)] &= (u8)~(0x80u >> (ev & 7));
    r[8] = (u8)(g_wrong == 8 ? 0 : 1);
    st00__func_80111810(r);
    /* 9, 10: the store the asm makes before the call, made after it (the final image is the same) */
    if (g_wrong == 9)
        ps1ram[FB_OFF + 5] = 0xFF;
    if (g_wrong == 10 && ev != 0)
        ps1ram[FLG_OFF + (ev >> 3)] &= (u8)~(0x80u >> (ev & 7));
}

typedef struct {
    int has;
    Img entry; /* what the callee sees */
    Img want;  /* the image after it */
} Lit;

static int run_case(const Case *c, const char *what, const Lit *lit) {
    Img img_m, img_c, ent_m, ent_c;
    int ok = 1;
    u32 k;

    setup(c);
    callee_calls = 0;
    callee_arg = NULL;
    model(c);
    snap(&img_m);
    ent_m = entry_img;
    if (g_wrong == 0 && (callee_calls != 1 || callee_arg != (void *)(ps1ram + REC_OFF)))
        ok = 0;

    setup(c);
    callee_calls = 0;
    callee_arg = NULL;
    st00__func_80111718(ps1ram + REC_OFF);
    snap(&img_c);
    ent_c = entry_img;
    if (callee_calls != 1 || callee_arg != (void *)(ps1ram + REC_OFF)) {
        fprintf(stderr, "st00 func_80111718 (%s): the callee was called %u times, with %p\n", what, callee_calls, callee_arg);
        ok = 0;
    }
    if (memcmp(&img_m, &img_c, sizeof(Img)) != 0) {
        for (k = 0; k < sizeof(Img); k++)
            if (((u8 *)&img_m)[k] != ((u8 *)&img_c)[k]) {
                fprintf(stderr, "st00 func_80111718 (%s): the image differs from the model at offset 0x%X: C 0x%02X, model 0x%02X\n", what, k, ((u8 *)&img_c)[k], ((u8 *)&img_m)[k]);
                break;
            }
        ok = 0;
    }
    if (memcmp(&ent_m, &ent_c, sizeof(Img)) != 0) {
        for (k = 0; k < sizeof(Img); k++)
            if (((u8 *)&ent_m)[k] != ((u8 *)&ent_c)[k]) {
                fprintf(stderr, "st00 func_80111718 (%s): the image at the callee's entry differs from the model at offset 0x%X: C 0x%02X, model 0x%02X\n", what, k, ((u8 *)&ent_c)[k], ((u8 *)&ent_m)[k]);
                break;
            }
        ok = 0;
    }
    if (lit != NULL && lit->has) {
        if (fi_cmp(what, "the C at the callee's entry", (const u8 *)&lit->entry, (const u8 *)&ent_c, 0, sizeof(Img)))
            ok = 0;
        if (fi_cmp(what, "the model at the callee's entry", (const u8 *)&lit->entry, (const u8 *)&ent_m, 0, sizeof(Img)))
            ok = 0;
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
    }
    return ok;
}

/* ---- the literal rows ---- */
typedef struct {
    const char *what;
    s8 stage, idx;
    u32 slot;
    u32 word;
    u32 ev;    /* the event cleared, 0 none */
} Row;
static const Row rows[] = {
    {"stage 0: event 0x630, entry 0", 0, 0, PS1_KSEG0_BASE + 0x00181000u, 0x11223344u, 0x630},
    {"stage 9: event 0x610, entry 3", 9, 3, PS1_KSEG0_BASE + 0x00181400u, 0x55667788u, 0x610},
    {"stage 14: event 0x610, entry -2 (a negative entry byte)", 14, -2, PS1_KSEG0_BASE + 0x00181800u, 0x99AABBCCu, 0x610},
    {"stage 19: event 0x620, the table in KSEG1", 19, 1, PS1_KSEG1_BASE + 0x00181C00u, 0x01020304u, 0x620},
    {"stage 20: event 0x609 (bit 0x40 of byte 0xC1)", 20, 5, PS1_KSEG0_BASE + 0x00182000u, 0xA0B0C0D0u, 0x609},
    {"stage 25: no event (the slot before 26)", 25, 7, PS1_KSEG0_BASE + 0x00182400u, 0xDEADBEEFu, 0},
    {"stage 26: event 0x605", 26, 7, PS1_KSEG0_BASE + 0x00182400u, 0xDEADBEEFu, 0x605},
    {"stage 28: no event (the slot before 29)", 28, -1, PS1_KSEG0_BASE + 0x00182800u, 0xCAFEF00Du, 0},
    {"stage 29: event 0x604 (the last slot of the jump table)", 29, -1, PS1_KSEG0_BASE + 0x00182800u, 0xCAFEF00Du, 0x604},
    {"stage 1: no event", 1, 2, PS1_KSEG0_BASE + 0x00181000u, 0x0BADF00Du, 0},
    {"stage 30: no event (outside the jump table)", 30, 0, PS1_KSEG0_BASE + 0x00181800u, 0x24681357u, 0},
    {"stage -1: no event (unsigned compare)", -1, 0, PS1_KSEG0_BASE + 0x00181C00u, 0x31415926u, 0},
    {"stage -128: no event", -128, -128, PS1_KSEG0_BASE + 0x00182000u, 0x27182818u, 0},
    {"stage 127, entry 127: no event", 127, 127, PS1_KSEG1_BASE + 0x00182400u, 0x16180339u, 0},
};

static void make_lit(const Row *w, Case *c, Lit *lit) {
    Img init;
    u8 *r;
    u32 k;

    memset(c, 0, sizeof(*c));
    for (k = 0; k < REC_LEN; k++)
        c->pre[k] = sentinel(0x6000 + k);
    c->stage = w->stage;
    c->idx = w->idx;
    c->slot = w->slot;
    c->flg_fill = 1;
    c->has_word = 1;
    c->word = w->word;
    setup(c);
    snap(&init);
    memset(lit, 0, sizeof(*lit));
    lit->has = 1;
    /* the image at the callee's entry: every store before the call, none after */
    lit->entry = init;
    r = lit->entry.rec;
    r[0] = 1;
    r[0x1D] = 0xFF;
    r[0x1C] = 0xFF;
    wr32(r + 0x14, w->word);
    wr32(r + 0x18, 0);
    r[8] = 1;
    lit->entry.fb[4] = 0xFF;
    lit->entry.fb[5] = 0xFF;
    if (w->ev != 0)
        lit->entry.flg[w->ev >> 3] &= (u8)~(0x80u >> (w->ev & 7));
    /* after the double: byte +0 += 0x10, byte +8 += 0x20, the word +0x14 ^= 0x0F0F0F0F */
    lit->want = lit->entry;
    r = lit->want.rec;
    r[0] = 0x11;
    wr32(r + 0x14, w->word ^ 0x0F0F0F0Fu);
    r[8] = 0x21;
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
            fprintf(stderr, "st00 func_80111718: the wrong model %d is not rejected by any row\n", w);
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
    u32 k, t;

    memset(c, 0, sizeof(*c));
    for (k = 0; k < REC_LEN; k++)
        c->pre[k] = (u8)rng();
    c->stage = (rng() % 2 == 0) ? stages[rng() % 9] : (s8)rng();
    c->idx = (rng() % 4 == 0) ? (s8)((rng() & 1) ? 127 : -128) : (s8)rng();
    t = rng() % NTAB;
    c->slot = ((rng() & 1) ? PS1_KSEG1_BASE : PS1_KSEG0_BASE) + TAB_BASE(t);
    c->flg_fill = rng();
    c->has_word = (rng() % 2 == 0);
    c->word = rng();
}

void functest_st00_func_80111718(void) {
    Img saved;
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
        fprintf(stderr, "st00 func_80111718: n %u ev %u %u %u %u %u %u %u s25 %u s28 %u none in %u hi %u neg %u idx- %u idx+ %u k0 %u k1 %u\n", cnt.n, cnt.ev[0],
                cnt.ev[1], cnt.ev[2], cnt.ev[3], cnt.ev[4], cnt.ev[5], cnt.ev[6], cnt.s25, cnt.s28, cnt.none_in, cnt.none_hi, cnt.none_neg, cnt.idx_neg, cnt.idx_pos, cnt.k0, cnt.k1);
    for (i = 0; i < 7; i++)
        FT_CHECK(cnt.ev[i] > 150);
    FT_CHECK(cnt.s25 > 150 && cnt.s28 > 150 && cnt.none_in > 150 && cnt.none_hi > 150 && cnt.none_neg > 150 && cnt.idx_neg > 150 && cnt.idx_pos > 150 && cnt.k0 > 150 && cnt.k1 > 150);
    memcpy(ps1ram + REC_OFF, saved.rec, REC_LEN);
    memcpy(ps1ram + FLG_OFF, saved.flg, FLG_LEN);
    memcpy(ps1ram + FB_OFF, saved.fb, FB_LEN);
    memcpy(ps1ram + GS_OFF, saved.gs, GS_LEN);
    memcpy(ps1ram + SLT_OFF, saved.slt, SLT_LEN);
    memcpy(ps1ram + WT_OFF, saved.wt, WT_LEN);
}
