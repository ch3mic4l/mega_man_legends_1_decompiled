/* Equivalence test of the FUNCTIONAL `Stg_tile_trigger_wait` of the st00 overlay (src/ovl/st00/stage_entry_and_intro_cues.c; the C symbol of the PC build is st00__Stg_tile_trigger_wait): a
 * stage-object state handler (the caller is Stg_tile_trigger_update). The expectation comes from the original asm, read instruction by instruction
 * (Stg_tile_trigger_wait.s of the matching build's split):
 *
 *   (1) scene flag 0x7B1 (byte 0xF6 of Sce_flag, mask 0x40) set: `Map_cell_tile(Player_work_pos)` (the map tile of the player's point, see tile_model); then the
 *       signed word at record+0x44 is loaded (after the call) and must equal it; then the scene flag 0x7E0 + (signed byte record+0xD) must be clear. If all
 *       hold, in this order: byte +8 = 2, byte +0xB = 0x10, `Sce_flag_set(0x7B2)` (sets the bit 0x20 of byte 0xF6: 0x7B2 is outside every range the function
 *       follows), `Sound_queue_command_at(0x105, record + 0x38)` (the queue write: unless the write pointer Sound_queue_tail is the sentinel Effect_sprite_queue, byte 1 at the
 *       pointer, the halfword 0x105 at +2, the words at record+0x38 and +0x3C at +4 and +8, the pointer + 0x14; the pointer is loaded again after the byte store);
 *   (2) the signed byte +0xD is loaded again (the queue write may have changed it) and must be 4, the byte +3 (loaded again) non-zero and the scene flag 0x7E1
 *       set. Then, in the asm's order: the count Effect_sprite_queue_count and the primitive pointer (scratchpad 0x70) are loaded; the pointer `a` is stored at
 *       Effect_sprite_queue + 4 * count; scratchpad 0x70 = a + 0x28; the count + 1 is stored; byte +9 (loaded now) indexes the table St00_tile_trigger_sprite_red_levels, whose byte is loaded;
 *       byte +9 = (byte + 1) & 0xF; then the effect record at `a` (KSEG0): +4 = table byte | 0x2E000000, +8 = 0xFDEA4F80 (the halfwords 0x4F80, -0x216), +0x1C =
 *       0xFFE0, +0x24 = 0xFFFF, +0xC = 0x3EC0E0E0, +0x14 = 0x25E0FF, +0x18 = 0x20, +0x20 = 0, +0x10 = 0x2BF0. The upper half of the word at +0x10 is stack residue in
 *       the original; the C stores 0 and the model follows the C there (no game code reads that half: Effect_draw_queued_sprites loads the word into VZ0, whose upper half is
 *       unused).
 *
 * (1) Hand-derived rows (14): each is the initial image with only the listed stores applied (expected values written out), compared with the whole of ps1ram and
 * of the scratchpad after the real C ran (the callees are the production C: Sce_flag_test, Sce_flag_set, Sound_queue_command_at, Map_cell_tile); they include the record
 * whose +9 is byte 1 of the count word (the count store changes the byte that is loaded next) and the counts 0x7FFF and 0x50649 (the last list word of ps1ram).
 * (2) `model()`, the asm's steps over copies of ps1ram and the scratchpad, for 8,000 seeded cases (every gate on both sides, the tile inside and outside the map,
 * queue slots on the bytes +3, +8, +9, +0xB and +0xD of the record, the list store on the count word and on the record's word +8, the effect record on the
 * record's bytes and on the count word, the table on byte +9, the record's +9 on the count word, counts up to the last list word of ps1ram), the paths counted;
 * the model-only controls (`g_wrong` 1..25: a store left out, a wrong value, id, offset or flag, a wrong order or an early load, 25 = byte +9 loaded before the
 * count store) are each rejected by the rows or the first 400 sweep cases (25 and 21 also by the overlap row itself), and a stray store in the expectation is
 * rejected by the comparison. Assertions (FT_CHECK) are not cases: the literal rows are one assertion, the sweep's 8,000 cases one, the controls one each.
 * Synthetic data only. */
#include "functest.h"

#include "common.h"
#include "ovl/stgrec.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void st00__Stg_tile_trigger_wait(StgRec *a);

#define FLAGS 0x000BE378u    /* Sce_flag: the scene flags */
#define QPTR_OFF 0x00098938u /* Sound_queue_tail: the queue write pointer, a PS1 address */
#define QBASE 0x000BE4F8u    /* Sound_command_queue: the request records */
#define QSENT 0x000BE6D8u    /* Effect_sprite_queue: the sentinel and the effect list */
#define COUNT_OFF 0x000988FCu /* Effect_sprite_queue_count: the effect count */
#define TABLE 0x0011C918u    /* St00_tile_trigger_sprite_red_levels: the byte table */
#define PX_OFF 0x000B51C4u   /* Player_work_pos: the player's x; z at +4 */
#define TBASE 0x001C0000u    /* the tile table */
#define REC_A 0x001F0000u    /* a record clear of every other area */
#define PBASE 0x001D0000u    /* effect records */
#define KSEG0(off) (PS1_KSEG0_BASE + (off))

static u8 base[PS1_RAM_SIZE], live[PS1_RAM_SIZE], expect[PS1_RAM_SIZE], saved[PS1_RAM_SIZE];
static u8 sbase[PS1_SCRATCH_SIZE], slive[PS1_SCRATCH_SIZE], sexpect[PS1_SCRATCH_SIZE], ssaved[PS1_SCRATCH_SIZE];

static u32 rd32(const u8 *p) {
    u32 v;
    memcpy(&v, p, 4);
    return v;
}
static void wr32(u8 *p, u32 v) {
    memcpy(p, &v, 4);
}
static u16 rd16(const u8 *p) {
    u16 v;
    memcpy(&v, p, 2);
    return v;
}
static void wr16(u8 *p, u16 v) {
    memcpy(p, &v, 2);
}

static unsigned g_wrong; /* the model-only control: 0 = the faithful model */

typedef struct {
    u32 rec;                /* record offset */
    s8 f0d;                 /* +0xD */
    u8 f03, f08, f09, f0b;  /* record bytes before */
    u32 w38, w3c;           /* the point's words (the queue write copies them) */
    u32 w44;                /* the tile word; 0 = set from the tile (equal) */
    int tile_eq;            /* w44 is set to the tile (1) or to something else (0) */
    int f7b1, f7e1, blk;    /* the scene flags 0x7B1, 0x7E1 and 0x7E0 + f0d (set the bit if non-zero) */
    u32 wptr;               /* Sound_queue_tail */
    s32 cnt;                /* Effect_sprite_queue_count */
    u32 sp70;               /* the primitive pointer, a PS1 address */
    s16 px, pz;             /* the player's x and z */
    u8 ox, oz;              /* the map origin cell */
    u16 mw, mh;             /* the map size in cells */
} Case;

static void setflag(u8 *ram, u32 n, int on) {
    u8 m = (u8)(0x80u >> (n & 7));

    if (on)
        ram[FLAGS + (n >> 3)] |= m;
    else
        ram[FLAGS + (n >> 3)] &= (u8)~m;
}

static int flagset(const u8 *img, u32 n) {
    return (img[FLAGS + (n >> 3)] & (0x80u >> (n & 7))) != 0;
}

/* Map_cell_tile from its asm (Map_cell_tile.s): the player's x and z halfwords (Player_work_pos and +4) in 512-unit cells after +0x8000, less the origin bytes of the
 * scratchpad (0x40, 0x41), must be below the map size (halfwords 0x44, 0x46); the result is the signed halfword at the table (the word at scratchpad 0x48) +
 * 2 * (x + z * width), or 0 outside the map */
static s32 tile_model(const u8 *img, const u8 *sp) {
    u32 x = (u32)(((s32)(s16)rd16(img + PX_OFF) + 0x8000) >> 9) - sp[0x40]; /* PS1-layout: scratchpad map header */
    u32 z;
    u32 addr;
    u32 t;

    if (!(x < rd16(sp + 0x44))) /* PS1-layout: scratchpad map header */
        return 0;
    z = (u32)(((s32)(s16)rd16(img + PX_OFF + 4) + 0x8000) >> 9) - sp[g_wrong == 24 ? 0x40 : 0x41];
    if (!(z < rd16(sp + 0x46))) /* PS1-layout: scratchpad map header */
        return 0;
    addr = rd32(sp + 0x48) + 2 * x + 2 * (z * rd16(sp + 0x44)); /* PS1-layout: scratchpad map header */
    t = rd16(img + (addr & PS1_RAM_MASK));
    return g_wrong == 23 ? (s32)t : (s32)(s16)t;
}

static void setup(u8 *ram, u8 *sp, const Case *c) {
    wr16(ram + PX_OFF, (u16)c->px);
    wr16(ram + PX_OFF + 4, (u16)c->pz);
    sp[0x40] = c->ox; /* PS1-layout: scratchpad map header */
    sp[0x41] = c->oz; /* PS1-layout: scratchpad map header */
    wr16(sp + 0x44, c->mw); /* PS1-layout: scratchpad map header */
    wr16(sp + 0x46, c->mh); /* PS1-layout: scratchpad map header */
    wr32(sp + 0x48, KSEG0(TBASE)); /* PS1-layout: scratchpad map header */
    wr32(sp + 0x70, c->sp70); /* PS1-layout: scratchpad map header */
    ram[c->rec + 3] = c->f03;
    ram[c->rec + 8] = c->f08;
    ram[c->rec + 9] = c->f09;
    ram[c->rec + 0xB] = c->f0b;
    ram[c->rec + 0xD] = (u8)c->f0d;
    wr32(ram + c->rec + 0x38, c->w38);
    wr32(ram + c->rec + 0x3C, c->w3c);
    wr32(ram + QPTR_OFF, c->wptr);
    wr32(ram + COUNT_OFF, (u32)c->cnt);
    setflag(ram, 0x7B1, c->f7b1);
    setflag(ram, 0x7E1, c->f7e1);
    setflag(ram, 0x7E0u + (u32)(s32)c->f0d, c->blk);
    {
        s32 t = tile_model(ram, sp);

        wr32(ram + c->rec + 0x44, c->tile_eq ? (u32)t : (c->w44 ? c->w44 : (u32)t + 1u));
    }
}

static struct {
    unsigned f1clear, tile_ne, tile_zero, blocked, p1, p1_sent, f0d_ne4, f03_zero, f7e1_clear, p2, wrap, f0dneg, q_on_f0d, q_on_f03, list_on_count,
        list_on_rec, p_on_f09, p_on_count, tbl_on_f09, both, cnt_on_f09, n7fff, ntop, hi_count;
} pth;
static int counting;

/* the queue write (Sound_queue_command_at) in the asm's order: the pointer is loaded again after the byte store, the point words are read after the earlier stores */
static void queue_write(u8 *img, u32 id, u32 pos) {
    u32 p = rd32(img + QPTR_OFF);

    if (p == KSEG0(QSENT)) {
        if (counting)
            pth.p1_sent++;
        return;
    }
    img[p & PS1_RAM_MASK] = 1;
    p = rd32(img + QPTR_OFF);
    {
        u32 q = p & PS1_RAM_MASK;

        wr16(img + q + 2, (u16)id);
        wr32(img + q + 4, rd32(img + pos));
        wr32(img + q + 8, rd32(img + pos + 4));
    }
    wr32(img + QPTR_OFF, p + 0x14);
}

/* the asm on copies of ps1ram (img) and the scratchpad (sp), in its order */
static void model(u8 *img, u8 *sp, const Case *c) {
    u32 rec = c->rec;
    u32 early_f0d, early_f03;
    int did1 = 0;

    early_f0d = img[rec + 0xD];
    early_f03 = img[rec + 3];
    if (flagset(img, g_wrong == 7 ? 0x7B2u : 0x7B1u)) {
        s32 tile = tile_model(img, sp);
        u32 w44 = rd32(img + rec + (g_wrong == 6 ? 0x40u : 0x44u));

        if (w44 == (u32)tile) {
            u32 n = 0x7E0u + (u32)(s32)(s8)img[rec + 0xD];

            if (!flagset(img, n)) {
                did1 = 1;
                if (g_wrong != 1)
                    img[rec + 8] = 2;
                img[rec + 0xB] = g_wrong == 2 ? 0x11 : 0x10;
                if (g_wrong != 3)
                    setflag(img, g_wrong == 4 ? 0x7B3u : 0x7B2u, 1);
                queue_write(img, g_wrong == 5 ? 0x104u : 0x105u, g_wrong == 8 ? rec + 0x34 : rec + 0x38);
            } else if (counting) {
                pth.blocked++;
            }
        } else if (counting) {
            pth.tile_ne++;
        }
        if (counting && tile == 0)
            pth.tile_zero++;
    } else if (counting) {
        pth.f1clear++;
    }
    if (counting && did1) {
        pth.p1++;
        if (img[rec + 0xD] != early_f0d)
            pth.q_on_f0d++;
        if (img[rec + 3] != early_f03)
            pth.q_on_f03++;
    }
    {
        s32 f0d = (s8)(g_wrong == 17 ? (u8)early_f0d : img[rec + 0xD]);
        u32 f03 = g_wrong == 18 ? early_f03 : img[rec + 3];

        if (f0d != 4) {
            if (counting)
                pth.f0d_ne4++;
            return;
        }
        if (f03 == 0) {
            if (counting)
                pth.f03_zero++;
            return;
        }
        if (!flagset(img, g_wrong == 9 ? 0x7E0u : 0x7E1u)) {
            if (counting)
                pth.f7e1_clear++;
            return;
        }
    }
    {
        u32 n = rd32(img + COUNT_OFF);
        u32 a = rd32(sp + 0x70); /* PS1-layout: scratchpad map header */
        u32 loff = (QSENT + 4u * n) & PS1_RAM_MASK;
        u32 q = a & PS1_RAM_MASK;
        u32 f09, tb;
        u32 x_early = 0;
        u32 f09_early = img[rec + 9];
        u32 f09_mid;

        if (counting) {
            pth.p2++;
            if (did1)
                pth.both++;
            if (loff == COUNT_OFF)
                pth.list_on_count++;
            if (loff <= rec + 0xB && loff + 4 > rec + 8)
                pth.list_on_rec++;
            if (q <= rec + 9 && rec + 9 < q + 0x28)
                pth.p_on_f09++;
            if (q <= COUNT_OFF && COUNT_OFF < q + 0x28)
                pth.p_on_count++;
            if (rec + 9 >= TABLE && rec + 9 < TABLE + 0x100)
                pth.tbl_on_f09++;
        }
        if (g_wrong == 19)
            x_early = img[TABLE + img[rec + 9]];
        if (g_wrong != 12)
            wr32(img + loff, a);
        f09_mid = img[rec + 9]; /* after the list store, before the count store */
        if (g_wrong == 11)
            n = rd32(img + COUNT_OFF); /* the count loaded after the list store */
        wr32(sp + 0x70, g_wrong == 13 ? a + 0x24 : a + 0x28); /* PS1-layout: scratchpad map header */
        if (g_wrong != 14)
            wr32(img + COUNT_OFF, n + 1);
        /* 21: byte +9 loaded before the list store; 25: after it but before the count store (the order the host compiler picks without PS1_ORDER()) */
        f09 = g_wrong == 21 ? f09_early : g_wrong == 25 ? f09_mid : img[rec + 9];
        if (counting && img[rec + 9] != f09_mid)
            pth.cnt_on_f09++;
        if (counting && (s32)n == 0x7FFF)
            pth.n7fff++;
        if (counting && (s32)n == 0x50649)
            pth.ntop++;
        if (counting && (s32)n >= 0x7000)
            pth.hi_count++;
        if (counting && f09 == 0xF)
            pth.wrap++;
        tb = g_wrong == 19 ? x_early : img[TABLE + (g_wrong == 15 ? f09 + 1 : f09)];
        if (g_wrong != 22) {
            img[rec + 9] = g_wrong == 16 ? (u8)(f09 + 1) : (u8)((f09 + 1) & 0xF); /* 16: no modulo */
        }
        wr32(img + q + 4, tb | (g_wrong == 10 ? 0x2C000000u : 0x2E000000u));
        wr32(img + q + 8, 0xFDEA4F80u);
        wr32(img + q + 0x1C, 0xFFE0u);
        wr32(img + q + 0x24, 0xFFFFu);
        wr32(img + q + 0xC, g_wrong == 20 ? 0x3EC0E0E1u : 0x3EC0E0E0u);
        wr32(img + q + 0x14, 0x25E0FFu);
        wr32(img + q + 0x18, 0x20u);
        wr32(img + q + 0x20, 0u);
        wr32(img + q + 0x10, 0x2BF0u);
        if (g_wrong == 22)
            img[rec + 9] = (u8)((f09 + 1) & 0xF); /* the store of +9 after the effect record */
    }
}

static void prepare(const Case *c) {
    memcpy(live, base, sizeof(live));
    memcpy(slive, sbase, sizeof(slive));
    setup(live, slive, c);
    memcpy(ps1ram, live, sizeof(live));
    memcpy(g_scratch, slive, sizeof(slive));
}

static int same(void) {
    return memcmp(ps1ram, expect, sizeof(expect)) == 0 && memcmp(g_scratch, sexpect, sizeof(sexpect)) == 0;
}

/* the faithful model against the C, on the whole of ps1ram and the scratchpad */
static int run_model_case(const Case *c) {
    prepare(c);
    memcpy(expect, live, sizeof(expect));
    memcpy(sexpect, slive, sizeof(sexpect));
    st00__Stg_tile_trigger_wait((StgRec *)(ps1ram + c->rec));
    model(expect, sexpect, c);
    return same();
}

static void fail_case(const char *what, const Case *c) {
    fprintf(stderr, "st00 Stg_tile_trigger_wait: %s differs (rec 0x%X f0d %d f03 %u f09 %u cnt %d wptr 0x%08X sp70 0x%08X)\n", what, c->rec, c->f0d, c->f03, c->f09,
            c->cnt, c->wptr, c->sp70);
}

/* ---- hand-derived rows: the initial image plus the listed stores, by hand ------------------------------------------------------------------------------ */

#define RAMW 0 /* a store in ps1ram */
#define SCRW 1 /* a store in the scratchpad */

/* The tile of every row: the player at x = z = 0x0200 + 0x10 (cell (0x0210 + 0x8000) >> 9 = 0x41), origin (0x40, 0x40), size 4 x 4: x = z = 1, the tile word at
 * TBASE + 2 * (1 + 1 * 4) = TBASE + 10, set to 0x0123 */
#define TILE_ROW .px = 0x0210, .pz = 0x0210, .ox = 0x40, .oz = 0x40, .mw = 4, .mh = 4

typedef struct {
    const char *name;
    Case c;
    int n; /* number of listed stores */
    struct {
        int space;
        u32 off;
        u32 val;
        int len; /* 1, 2 or 4 */
    } st[24];
} Row;

static const Row ROWS[] = {
    /* nothing: flag 0x7B1 clear and byte +0xD = 0 (not 4) */
    {"nothing", {.rec = REC_A, .f0d = 0, .f03 = 1, .f08 = 7, .f09 = 3, .f0b = 9, .tile_eq = 1, .wptr = KSEG0(QBASE), .cnt = 2, .sp70 = KSEG0(PBASE), TILE_ROW}, 0, {{0}}},
    /* part (1): the tile matches (w44 = the tile 0x0123), the flag 0x7E0 clear: +8 = 2, +0xB = 0x10, flag 0x7B2 (byte 0xF6 of the flags, bit 0x20 set on top of 0x40),
     * the queue slot at QBASE (1, 0x105, the point's two words), the pointer + 0x14; the flag 0x7B1 is set in the initial image */
    {"part 1",
     {.rec = REC_A, .f0d = 0, .f03 = 0, .f08 = 7, .f09 = 3, .f0b = 9, .w38 = 0x11223344, .w3c = 0x55667788, .tile_eq = 1, .f7b1 = 1, .wptr = KSEG0(QBASE), .cnt = 2,
      .sp70 = KSEG0(PBASE), TILE_ROW},
     8,
     {{RAMW, REC_A + 8, 2, 1}, {RAMW, REC_A + 0xB, 0x10, 1}, {RAMW, FLAGS + 0xF6, 0x60, 1}, {RAMW, QBASE, 1, 1}, {RAMW, QBASE + 2, 0x105, 2},
      {RAMW, QBASE + 4, 0x11223344, 4}, {RAMW, QBASE + 8, 0x55667788, 4}, {RAMW, QPTR_OFF, KSEG0(QBASE + 0x14), 4}}},
    /* the same with the pointer at the sentinel: no queue write, the pointer stays */
    {"part 1, sentinel",
     {.rec = REC_A, .f0d = 0, .f03 = 0, .f08 = 7, .f09 = 3, .f0b = 9, .tile_eq = 1, .f7b1 = 1, .wptr = KSEG0(QSENT), .cnt = 2, .sp70 = KSEG0(PBASE), TILE_ROW},
     3,
     {{RAMW, REC_A + 8, 2, 1}, {RAMW, REC_A + 0xB, 0x10, 1}, {RAMW, FLAGS + 0xF6, 0x60, 1}}},
    /* the tile differs (w44 = tile + 1): nothing */
    {"tile differs", {.rec = REC_A, .f0d = 0, .f03 = 0, .f08 = 7, .f0b = 9, .tile_eq = 0, .f7b1 = 1, .wptr = KSEG0(QBASE), .cnt = 2, .sp70 = KSEG0(PBASE), TILE_ROW}, 0, {{0}}},
    /* the flag 0x7E0 + 5 is set: nothing */
    {"flag 0x7E5 set",
     {.rec = REC_A, .f0d = 5, .f03 = 0, .f08 = 7, .f0b = 9, .tile_eq = 1, .f7b1 = 1, .blk = 1, .wptr = KSEG0(QBASE), .cnt = 2, .sp70 = KSEG0(PBASE), TILE_ROW}, 0, {{0}}},
    /* part (2): +0xD = 4, +3 = 1, flag 0x7E1 set (and 0x7E4 clear), count 3, pointer KSEG0(PBASE), +9 = 5 with the table byte 0x12: the list word 3 (QSENT + 12) = the
     * pointer, the pointer + 0x28, the count 4, +9 = 6, and the effect record */
    {"part 2",
     {.rec = REC_A, .f0d = 4, .f03 = 1, .f08 = 7, .f09 = 5, .f0b = 9, .tile_eq = 1, .f7e1 = 1, .wptr = KSEG0(QBASE), .cnt = 3, .sp70 = KSEG0(PBASE), TILE_ROW},
     13,
     {{RAMW, QSENT + 12, KSEG0(PBASE), 4}, {SCRW, 0x70, KSEG0(PBASE + 0x28), 4}, {RAMW, COUNT_OFF, 4, 4}, {RAMW, REC_A + 9, 6, 1},
      {RAMW, PBASE + 4, 0x2E000012, 4}, {RAMW, PBASE + 8, 0xFDEA4F80, 4}, {RAMW, PBASE + 0xC, 0x3EC0E0E0, 4}, {RAMW, PBASE + 0x10, 0x2BF0, 4},
      {RAMW, PBASE + 0x14, 0x25E0FF, 4}, {RAMW, PBASE + 0x18, 0x20, 4}, {RAMW, PBASE + 0x1C, 0xFFE0, 4}, {RAMW, PBASE + 0x20, 0, 4},
      {RAMW, PBASE + 0x24, 0xFFFF, 4}}},
    /* the counter wraps (+9 = 0xF -> 0) */
    {"part 2, +9 wraps",
     {.rec = REC_A, .f0d = 4, .f03 = 0x80, .f08 = 7, .f09 = 0xF, .f0b = 9, .tile_eq = 1, .f7e1 = 1, .wptr = KSEG0(QBASE), .cnt = 0, .sp70 = KSEG0(PBASE + 0x100), TILE_ROW},
     13,
     {{RAMW, QSENT, KSEG0(PBASE + 0x100), 4}, {SCRW, 0x70, KSEG0(PBASE + 0x128), 4}, {RAMW, COUNT_OFF, 1, 4}, {RAMW, REC_A + 9, 0, 1},
      {RAMW, PBASE + 0x104, 0x2E000034, 4}, {RAMW, PBASE + 0x108, 0xFDEA4F80, 4}, {RAMW, PBASE + 0x10C, 0x3EC0E0E0, 4}, {RAMW, PBASE + 0x110, 0x2BF0, 4},
      {RAMW, PBASE + 0x114, 0x25E0FF, 4}, {RAMW, PBASE + 0x118, 0x20, 4}, {RAMW, PBASE + 0x11C, 0xFFE0, 4}, {RAMW, PBASE + 0x120, 0, 4},
      {RAMW, PBASE + 0x124, 0xFFFF, 4}}},
    /* +0xD = 3: nothing; +3 = 0: nothing; flag 0x7E1 clear: nothing */
    {"+0xD is 3", {.rec = REC_A, .f0d = 3, .f03 = 1, .f09 = 5, .tile_eq = 1, .f7e1 = 1, .wptr = KSEG0(QBASE), .cnt = 3, .sp70 = KSEG0(PBASE), TILE_ROW}, 0, {{0}}},
    {"+3 is 0", {.rec = REC_A, .f0d = 4, .f03 = 0, .f09 = 5, .tile_eq = 1, .f7e1 = 1, .wptr = KSEG0(QBASE), .cnt = 3, .sp70 = KSEG0(PBASE), TILE_ROW}, 0, {{0}}},
    {"flag 0x7E1 clear", {.rec = REC_A, .f0d = 4, .f03 = 1, .f09 = 5, .tile_eq = 1, .f7e1 = 0, .wptr = KSEG0(QBASE), .cnt = 3, .sp70 = KSEG0(PBASE), TILE_ROW}, 0, {{0}}},
    /* the queue write turns +0xD into 4: the point's word at +0x38 is stored at +4 of the slot; the slot at record + 8 puts byte 1 at +8 (over the 2), the halfword 0x105
     * at +0xA (so +0xB = 0x01, not 0x10), the first point word at +0xC (+0xD = 4) and the second at +0x10; then part (2) sees +0xD = 4 and +3 = 1 (flag 0x7E1 set) and
     * fires: +9 is 5 -> 6 */
    {"part 1 makes +0xD 4",
     {.rec = REC_A, .f0d = 0, .f03 = 1, .f08 = 7, .f09 = 5, .f0b = 9, .w38 = 0x00000400, .w3c = 0x0A0B0C0D, .tile_eq = 1, .f7b1 = 1, .f7e1 = 1, .wptr = KSEG0(REC_A + 8), .cnt = 3,
      .sp70 = KSEG0(PBASE), TILE_ROW},
     21,
     {{RAMW, REC_A + 8, 2, 1}, {RAMW, REC_A + 0xB, 0x10, 1}, {RAMW, FLAGS + 0xF6, 0x60, 1}, {RAMW, REC_A + 8, 1, 1}, {RAMW, REC_A + 0xA, 0x105, 2},
      {RAMW, REC_A + 0xC, 0x400, 4}, {RAMW, REC_A + 0x10, 0x0A0B0C0D, 4}, {RAMW, QPTR_OFF, KSEG0(REC_A + 8 + 0x14), 4}, {RAMW, QSENT + 12, KSEG0(PBASE), 4},
      {SCRW, 0x70, KSEG0(PBASE + 0x28), 4}, {RAMW, COUNT_OFF, 4, 4}, {RAMW, REC_A + 9, 6, 1}, {RAMW, PBASE + 4, 0x2E000012, 4}, {RAMW, PBASE + 8, 0xFDEA4F80, 4},
      {RAMW, PBASE + 0xC, 0x3EC0E0E0, 4}, {RAMW, PBASE + 0x10, 0x2BF0, 4}, {RAMW, PBASE + 0x14, 0x25E0FF, 4}, {RAMW, PBASE + 0x18, 0x20, 4},
      {RAMW, PBASE + 0x1C, 0xFFE0, 4}, {RAMW, PBASE + 0x20, 0, 4}, {RAMW, PBASE + 0x24, 0xFFFF, 4}}},
    /* the record's +9 on the count word (rec = COUNT_OFF - 8: +8 is the count's low byte, +9 its byte 1), count 255, flag 0x7B1 clear: the list word 255 = the pointer,
     * the pointer + 0x28, the count store 256 turns +9 from 0 into 1, which is then loaded: table byte 1 (0x56), +9 = 2, so the count word ends as 0x200 (a +9 loaded
     * before the count store would be 0: table byte 0, +9 = 1, the count word 0x100). The record's word +0x44 is the queue pointer Sound_queue_tail (the tile word is written
     * over it; part (1) does not run) */
    {"part 2, +9 on the count word",
     {.rec = COUNT_OFF - 8, .f0d = 4, .f03 = 1, .f08 = 7, .f09 = 0, .f0b = 9, .tile_eq = 1, .f7e1 = 1, .wptr = KSEG0(QBASE), .cnt = 255, .sp70 = KSEG0(PBASE), TILE_ROW},
     12,
     {{RAMW, QSENT + 4 * 255, KSEG0(PBASE), 4}, {SCRW, 0x70, KSEG0(PBASE + 0x28), 4}, {RAMW, COUNT_OFF, 0x200, 4},
      {RAMW, PBASE + 4, 0x2E000056, 4}, {RAMW, PBASE + 8, 0xFDEA4F80, 4}, {RAMW, PBASE + 0xC, 0x3EC0E0E0, 4}, {RAMW, PBASE + 0x10, 0x2BF0, 4},
      {RAMW, PBASE + 0x14, 0x25E0FF, 4}, {RAMW, PBASE + 0x18, 0x20, 4}, {RAMW, PBASE + 0x1C, 0xFFE0, 4}, {RAMW, PBASE + 0x20, 0, 4},
      {RAMW, PBASE + 0x24, 0xFFFF, 4}}},
    /* a high count: 0x7FFF puts the list word at QSENT + 0x1FFFC = 0xDE6D4 (inside ps1ram); +9 = 5 (table byte 0x12) -> 6 */
    {"part 2, count 0x7FFF",
     {.rec = REC_A, .f0d = 4, .f03 = 1, .f08 = 7, .f09 = 5, .f0b = 9, .tile_eq = 1, .f7e1 = 1, .wptr = KSEG0(QBASE), .cnt = 0x7FFF, .sp70 = KSEG0(PBASE), TILE_ROW},
     13,
     {{RAMW, 0xDE6D4, KSEG0(PBASE), 4}, {SCRW, 0x70, KSEG0(PBASE + 0x28), 4}, {RAMW, COUNT_OFF, 0x8000, 4}, {RAMW, REC_A + 9, 6, 1},
      {RAMW, PBASE + 4, 0x2E000012, 4}, {RAMW, PBASE + 8, 0xFDEA4F80, 4}, {RAMW, PBASE + 0xC, 0x3EC0E0E0, 4}, {RAMW, PBASE + 0x10, 0x2BF0, 4},
      {RAMW, PBASE + 0x14, 0x25E0FF, 4}, {RAMW, PBASE + 0x18, 0x20, 4}, {RAMW, PBASE + 0x1C, 0xFFE0, 4}, {RAMW, PBASE + 0x20, 0, 4},
      {RAMW, PBASE + 0x24, 0xFFFF, 4}}},
    /* the largest count whose list word is still inside ps1ram: 0x50649 puts it at QSENT + 0x141924 = 0x1FFFFC, the last word */
    {"part 2, last list word of ps1ram",
     {.rec = REC_A, .f0d = 4, .f03 = 1, .f08 = 7, .f09 = 5, .f0b = 9, .tile_eq = 1, .f7e1 = 1, .wptr = KSEG0(QBASE), .cnt = 0x50649, .sp70 = KSEG0(PBASE), TILE_ROW},
     13,
     {{RAMW, 0x1FFFFC, KSEG0(PBASE), 4}, {SCRW, 0x70, KSEG0(PBASE + 0x28), 4}, {RAMW, COUNT_OFF, 0x5064A, 4}, {RAMW, REC_A + 9, 6, 1},
      {RAMW, PBASE + 4, 0x2E000012, 4}, {RAMW, PBASE + 8, 0xFDEA4F80, 4}, {RAMW, PBASE + 0xC, 0x3EC0E0E0, 4}, {RAMW, PBASE + 0x10, 0x2BF0, 4},
      {RAMW, PBASE + 0x14, 0x25E0FF, 4}, {RAMW, PBASE + 0x18, 0x20, 4}, {RAMW, PBASE + 0x1C, 0xFFE0, 4}, {RAMW, PBASE + 0x20, 0, 4},
      {RAMW, PBASE + 0x24, 0xFFFF, 4}}},
};
#define ROW_CNT_ON_F09 11 /* "part 2, +9 on the count word" */
#define ROW_HI_7FFF 12
#define ROW_HI_TOP 13

static void apply_store(u8 *ram, u8 *sp, int space, u32 off, u32 val, int len) {
    u8 *img = space == SCRW ? sp : ram;

    if (len == 1)
        img[off] = (u8)val;
    else if (len == 2)
        wr16(img + off, (u16)val);
    else
        wr32(img + off, val);
}

static int row_result(const Row *r, unsigned wrong) {
    int i;

    g_wrong = wrong;
    prepare(&r->c);
    memcpy(expect, live, sizeof(expect));
    memcpy(sexpect, slive, sizeof(sexpect));
    st00__Stg_tile_trigger_wait((StgRec *)(ps1ram + r->c.rec));
    if (wrong == 0) {
        for (i = 0; i < r->n; i++)
            apply_store(expect, sexpect, r->st[i].space, r->st[i].off, r->st[i].val, r->st[i].len);
    } else {
        model(expect, sexpect, &r->c);
    }
    g_wrong = 0;
    if (wrong == 0 && !same()) {
        unsigned k, shown = 0;

        for (k = 0; k < sizeof(expect) && shown < 6; k++)
            if (ps1ram[k] != expect[k]) {
                fprintf(stderr, "  ps1ram[0x%X]: C 0x%02X expected 0x%02X\n", k, ps1ram[k], expect[k]);
                shown++;
            }
        for (k = 0; k < sizeof(sexpect) && shown < 8; k++)
            if (g_scratch[k] != sexpect[k]) {
                fprintf(stderr, "  scratch[0x%X]: C 0x%02X expected 0x%02X\n", k, g_scratch[k], sexpect[k]);
                shown++;
            }
    }
    return same();
}

/* ---- the seeded cases ---------------------------------------------------------------------------------------------------------------------------- */

static u32 rng_state = 0x112568u;
static u32 rnd(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

/* the offsets (multiples of 4) of a queue slot that covers `target` with one of its stores (byte at +0, halfword at +2, words at +4 and +8) */
static u32 slot_over(u32 target) {
    u32 w = target & ~3u;

    switch (rnd() % 3) {
    case 0: return w - 4;
    case 1: return w - 8;
    default: return w; /* the byte or the halfword at +2 when the target is the slot's own */
    }
}

static void gen_case(Case *c) {
    u32 k = rnd() % 100;
    u32 cell_x, cell_z;

    memset(c, 0, sizeof(*c));
    c->rec = (rnd() & 8) ? REC_A : 0x00180000u + (rnd() % 0x1800u) * 8;
    c->f0d = (k < 55) ? 4 : (k < 62) ? 0 : (k < 66) ? -1 : (k < 70) ? 1 : (k < 74) ? -47 : (s8)rnd();
    c->f03 = (rnd() % 6 == 0) ? 0 : (u8)(rnd() | 1);
    c->f08 = (u8)rnd();
    c->f09 = (rnd() % 4 == 0) ? (u8)rnd() : (u8)(rnd() % 16);
    c->f0b = (u8)rnd();
    c->w38 = rnd();
    c->w3c = rnd();
    c->f7b1 = (rnd() % 4) != 0;
    c->f7e1 = (rnd() % 5) != 0;
    c->blk = (rnd() % 6) == 0;
    c->tile_eq = (rnd() % 5) != 0;
    c->cnt = (s32)(rnd() % 0x300u);
    c->sp70 = KSEG0(PBASE + (rnd() % 0x3F00u) * 4);
    /* the point inside the map most of the time */
    cell_x = rnd() % 128u;
    cell_z = rnd() % 128u;
    c->mw = (u16)(rnd() % 64u + 1);
    c->mh = (u16)(rnd() % 64u + 1);
    c->ox = (u8)(cell_x > c->mw ? cell_x - rnd() % c->mw : 0);
    c->oz = (u8)(cell_z > c->mh ? cell_z - rnd() % c->mh : 0);
    c->px = (s16)((s32)(cell_x << 9) - 0x8000 + (s32)(rnd() % 512u));
    c->pz = (s16)((s32)(cell_z << 9) - 0x8000 + (s32)(rnd() % 512u));
    if (rnd() % 8 == 0) { /* out of the map in one coordinate */
        c->ox = (u8)rnd();
        c->oz = (u8)rnd();
    }
    if (rnd() % 12 == 0) { /* the extremes of the halfwords */
        c->px = (rnd() & 1) ? (s16)0x7FFF : (s16)0x8000;
        c->pz = (rnd() & 1) ? (s16)0x7FFF : (s16)0x8000;
        c->ox = (u8)(rnd() % 3 == 0 ? 0 : 0x7F);
        c->oz = (u8)(rnd() % 3 == 0 ? 0 : 0x7F);
    }
    c->w44 = rnd();
    /* the queue write pointer: the sentinel, a free slot, or a slot over the record's bytes */
    switch (rnd() % 12) {
    case 0: c->wptr = KSEG0(QSENT); break;
    case 1:
    case 2:
    case 3:
    case 4: c->wptr = KSEG0(QBASE + 0x14 * (rnd() % 24u)); break;
    case 5: c->wptr = KSEG0(slot_over(c->rec + 0xD)); break;
    case 6: c->wptr = KSEG0(slot_over(c->rec + 3)); break;
    case 7: c->wptr = KSEG0(slot_over(c->rec + 9 + (rnd() % 3 ? 0 : 2))); break;
    default: c->wptr = KSEG0(0x00060000u + (rnd() % 0x4000u) * 4); break;
    }
    if ((c->wptr & PS1_RAM_MASK) <= QPTR_OFF + 3 && (c->wptr & PS1_RAM_MASK) + 0x0C > QPTR_OFF)
        c->wptr = KSEG0(QBASE); /* a store on the pointer word itself would leave an odd address for the later stores */
    if ((c->wptr & PS1_RAM_MASK) + 0x0C > PS1_RAM_SIZE || (c->wptr & PS1_RAM_MASK) < 0x1000)
        c->wptr = KSEG0(QBASE);
    /* the list store and the effect record on the record, the count and the table */
    switch (rnd() % 14) {
    case 0: c->cnt = (s32)((c->rec + 8 - QSENT) / 4); break;                  /* the list store on the record's word +8 (byte +9) */
    case 1: c->cnt = ((s32)COUNT_OFF - (s32)QSENT) / 4; break;                   /* on the count word (the count is -38775: the store hits the count) */
    case 2: c->sp70 = KSEG0(c->rec + 8 - 4 * (rnd() % 10u)); break;            /* the effect record's field k on the record's word +8 */
    case 3: c->sp70 = KSEG0(COUNT_OFF - 4 * (rnd() % 10u)); break;            /* its field k on the count word */
    case 4: {
        u32 kk = 1 + 4 * (rnd() % 4u); /* the record's byte +9 is the table's byte kk (the record is word aligned) */

        c->rec = TABLE + kk - 9;
        c->f09 = (u8)kk;
        break;
    }
    case 5: c->sp70 = KSEG0(c->rec + 0x24 - 4 * (rnd() % 10u)); break;        /* its field k on the record's word +0x24.. */
    case 6: c->f09 = (u8)(rnd() % 16u); c->cnt = (s32)((TABLE + (c->f09 & ~3u) - QSENT) / 4); break; /* the list store on the table byte +9 indexes */
    case 7: /* the record's +9 on the count word: the count store (255, 511, 767 -> a carry into byte 1) changes byte +9; part (2) is reached */
        c->rec = COUNT_OFF - 8;
        c->cnt = (s32)(0xFFu + 0x100u * (rnd() % 3u));
        c->f0d = 4;
        c->f03 |= 1;
        c->f7b1 = 0;
        c->f7e1 = 1;
        break;
    case 8: { /* high counts: the list word far up in ps1ram, 0x7FFF and the last word of ps1ram among them */
        static const s32 hi[] = {0x7FFF, 0x8000, 0xFFFF, 0x10000, 0x50649};

        c->cnt = (rnd() % 3) ? hi[rnd() % 5u] : (s32)(0x300u + rnd() % (0x50649u - 0x300u + 1u));
        break;
    }
    case 9: c->f09 = 0xF; break; /* the counter at its wrap */
    default: break;
    }
    if (c->rec + 0x48 > PS1_RAM_SIZE || c->rec < 0x1000)
        c->rec = REC_A;
    if ((c->sp70 & PS1_RAM_MASK) + 0x28 > PS1_RAM_SIZE || (c->sp70 & PS1_RAM_MASK) < 0x1000)
        c->sp70 = KSEG0(PBASE);
    /* the list slot must lie in ps1ram */
    {
        long long lo = (long long)QSENT + 4 * (long long)c->cnt;

        if (lo < 0x1000 || lo + 4 > (long long)PS1_RAM_SIZE)
            c->cnt = 5;
    }
    /* keep the table's own bytes out of the record's other words when the record sits on the table */
    if (c->rec < TABLE + 0x100 && c->rec + 0x48 > TABLE)
        c->f09 = (u8)(c->rec + 9 - TABLE);
}

#define NCASE 8000
#define NCTRL 400

static Case cases[NCASE];

void functest_st00_Stg_tile_trigger_wait(void) {
    unsigned i, w;
    unsigned bad = 0;

    memcpy(saved, ps1ram, sizeof(saved));
    memcpy(ssaved, g_scratch, sizeof(ssaved));
    for (i = 0; i < sizeof(base); i++)
        base[i] = (u8)(rnd() >> 7);
    for (i = 0; i < sizeof(sbase); i++)
        sbase[i] = (u8)(rnd() >> 9);
    /* the tile 0x0123 of the rows' cell (1, 1) of the 4 x 4 map; the table byte 0x12 of index 5 */
    wr16(base + TBASE + 10, 0x0123);
    base[TABLE + 1] = 0x56; /* the overlap row: +9 = 1 after the count store */
    base[TABLE + 5] = 0x12;
    base[TABLE + 0xF] = 0x34;
    /* the rows start with every flag the rows do not set clear, the queue and the effect list free of the rows' stores */
    for (i = 0; i < 0x120; i++)
        base[FLAGS + i] = 0;

    for (i = 0; i < sizeof(ROWS) / sizeof(ROWS[0]); i++) {
        if (!row_result(&ROWS[i], 0)) {
            fprintf(stderr, "st00 Stg_tile_trigger_wait: the row \"%s\" differs from the hand-derived image\n", ROWS[i].name);
            bad++;
        }
    }
    FT_CHECK(bad == 0);

    /* the collateral-store control: a stray store in the expectation, in ps1ram or in the scratchpad, must be rejected by the whole-image comparison */
    counting = 0;
    prepare(&ROWS[5].c);
    memcpy(expect, live, sizeof(expect));
    memcpy(sexpect, slive, sizeof(sexpect));
    st00__Stg_tile_trigger_wait((StgRec *)(ps1ram + ROWS[5].c.rec));
    model(expect, sexpect, &ROWS[5].c);
    FT_CHECK(same());
    expect[0x123456] ^= 0x10;
    FT_CHECK(!same());
    expect[0x123456] ^= 0x10;
    FT_CHECK(same());
    sexpect[0x100] ^= 0x01;
    FT_CHECK(!same());

    /* the rows against the model (the faithful one) */
    for (i = 0; i < sizeof(ROWS) / sizeof(ROWS[0]); i++)
        FT_CHECK(run_model_case(&ROWS[i].c));

    for (i = 0; i < NCASE; i++)
        gen_case(&cases[i]);

    /* the model-only controls: each wrong model must be rejected by a row or one of the first sweep cases */
    for (w = 1; w <= 25; w++) {
        unsigned rejected = 0;

        for (i = 0; i < sizeof(ROWS) / sizeof(ROWS[0]); i++)
            if (!row_result(&ROWS[i], w))
                rejected++;
        for (i = 0; i < NCTRL; i++) {
            g_wrong = w;
            prepare(&cases[i]);
            memcpy(expect, live, sizeof(expect));
            memcpy(sexpect, slive, sizeof(sexpect));
            st00__Stg_tile_trigger_wait((StgRec *)(ps1ram + cases[i].rec));
            model(expect, sexpect, &cases[i]);
            g_wrong = 0;
            if (!same())
                rejected++;
        }
        if (rejected == 0)
            fprintf(stderr, "st00 Stg_tile_trigger_wait: the wrong model %u is not rejected by any row or sweep case\n", w);
        FT_CHECK(rejected > 0);
    }

    /* the early-load control of the count store: loading +9 before the count store is rejected by the overlap row itself (not only by the sweep) */
    FT_CHECK(!row_result(&ROWS[ROW_CNT_ON_F09], 25));
    FT_CHECK(!row_result(&ROWS[ROW_CNT_ON_F09], 21));

    memset(&pth, 0, sizeof(pth));
    for (i = 0; i < NCASE; i++) {
        /* the paths are counted on the model's run of the case (the C is run first and not counted) */
        prepare(&cases[i]);
        memcpy(expect, live, sizeof(expect));
        memcpy(sexpect, slive, sizeof(sexpect));
        st00__Stg_tile_trigger_wait((StgRec *)(ps1ram + cases[i].rec));
        counting = 1;
        model(expect, sexpect, &cases[i]);
        counting = 0;
        if (!same()) {
            fail_case("the sweep case", &cases[i]);
            bad++;
        }
        if (cases[i].f0d < 0)
            pth.f0dneg++;
    }
    FT_CHECK(bad == 0);
    if (getenv("FT_COUNTS") != NULL)
        fprintf(stderr,
                "st00 Stg_tile_trigger_wait: f1clear %u tile_ne %u tile_zero %u blocked %u p1 %u p1_sent %u f0d_ne4 %u f03_zero %u f7e1_clear %u p2 %u both %u wrap %u f0dneg %u "
                "q_on_f0d %u q_on_f03 %u list_on_count %u list_on_rec %u p_on_f09 %u p_on_count %u tbl_on_f09 %u cnt_on_f09 %u n7fff %u ntop %u hi_count %u\n",
                pth.f1clear, pth.tile_ne, pth.tile_zero, pth.blocked, pth.p1, pth.p1_sent, pth.f0d_ne4, pth.f03_zero, pth.f7e1_clear, pth.p2, pth.both, pth.wrap,
                pth.f0dneg, pth.q_on_f0d, pth.q_on_f03, pth.list_on_count, pth.list_on_rec, pth.p_on_f09, pth.p_on_count, pth.tbl_on_f09, pth.cnt_on_f09, pth.n7fff, pth.ntop, pth.hi_count);
    FT_CHECK(pth.f1clear > 100 && pth.tile_ne > 100 && pth.tile_zero > 100 && pth.blocked > 100 && pth.p1 > 100 && pth.p1_sent > 100 && pth.f0d_ne4 > 100 &&
             pth.f03_zero > 100 && pth.f7e1_clear > 100 && pth.p2 > 100 && pth.both > 100 && pth.wrap > 100 && pth.f0dneg > 100 && pth.q_on_f0d > 50 &&
             pth.q_on_f03 > 50 && pth.list_on_count > 50 && pth.list_on_rec > 50 && pth.p_on_f09 > 50 && pth.p_on_count > 50 && pth.tbl_on_f09 > 50 && pth.cnt_on_f09 > 50 && pth.n7fff > 5 && pth.ntop > 5 && pth.hi_count > 50);

    memcpy(ps1ram, saved, sizeof(saved));
    memcpy(g_scratch, ssaved, sizeof(ssaved));
}
