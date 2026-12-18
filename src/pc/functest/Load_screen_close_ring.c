/* Equivalence test of the FUNCTIONAL `Load_screen_close_ring` (src/main/game_80017618.c): stage-load step 4, a ring of 32 quads round the screen centre that closes and opens.
 * Calls rcos, rsin and SetDrawMode (the PC build's libgte and HLE). The expectation comes from the original asm, read instruction by instruction (Load_screen_close_ring.s of the
 * matching build's split):
 *
 *   - the sub-state is the signed byte at Fade_ctl_substep (`lb`): 0 runs the set-up, 1 and 2 a frame, anything else (3..0x7F and the negative bytes) returns with nothing written;
 *   - set-up: for i = 0..31 the table Load_screen_ring_sincos (four bytes an entry) takes the halfwords rcos(i << 7) at +0 and rsin(i << 7) at +2; then for the display buffer k = 0, 1
 *     (row stride 0x480 in the ring Load_screen_ring_quads) and its 32 quads i (stride 0x24): the words +0 = 0x08000000 (length 8, link 0), +4 = 0x3A000000 (code 0x3A, colour 0),
 *     +0xC = 0, +0x14 = 0xFFFFFF, +0x1C = 0xFFFFFF; the other words are not written. After each buffer's quads SetDrawMode(Load_screen_draw_modes + 0xC * k, 1, 1, 0x140, NULL), which
 *     the PC build's HLE leaves as: tag length byte (+3) 2, word +4 = 0xE1000000 | 0x400 | 0x200 | 0x140, word +8 = 0 (the link bytes kept). Then the counter byte
 *     Fade_ctl_counter = 0x3C and Fade_ctl_substep = (unsigned byte) + 1;
 *   - frame 1: the word D_80098934 (the display buffer's address) is read once before the quads, Frame_skip_draw_otag = 0 (a word), r = 4 * the SIGNED counter byte (`lb`). For i =
 *     0..31, with j = (i + 1) & 31 and b the unsigned scratchpad byte 0 (read again for each quad), the quad q = Load_screen_ring_quads + 0x480 * b + 0x24 * i gets the halfwords x0 (+8)
 *     = ((cos_i * r) >> 12) + 0xA0, y0 (+0xA) = ((sin_i * r) >> 12) + 0x78, x1 / y1 (+0x10 / +0x12) the same with entry j, x2 / y2 (+0x18 / +0x1A) = ((cos_i * 105) >> 11)
 *     + 0xA0 / ((sin_i * 105) >> 11) + 0x78, x3 / y3 (+0x20 / +0x22) the same with entry j (32-bit products, arithmetic shifts, truncated stores), then is linked at the head
 *     of the buffer's word +0x78 (the third ordering-table entry): the quad's tag keeps its length byte and takes the entry's 24-bit link, the entry keeps its length byte and
 *     takes the quad's address (low 24 bits). Then D_80098934 is read again and the draw-mode packet Load_screen_draw_modes + 0xC * b (b of the last quad) is linked the same way. The
 *     counter byte is decremented (unsigned load, byte store); at 0 it is set to 5 and Fade_ctl_substep = (unsigned byte) + 1;
 *   - frame 2: the counter byte is decremented first (unsigned load, byte store), c = the result as a signed byte, r = 4 * c; at c == 0: Fade_overlay_enable = 1 (halfword),
 *     Fade_ctl_step = (unsigned byte) + 1, the byte Fade_ctl = 0, Fade_ctl_substep = 0, Fade_overlay_colour = 0xFF (halfword). Then R = 16 * c + 16 and the 32 quads as in frame 1 with the
 *     inner radius r and the outer R, all four corners `>> 12` ((cos * R) >> 12 + 0xA0, ...), and the draw-mode packet linked last.
 *
 * One expectation per call, `asm_model()`, the asm's loads and stores in order on a shadow image, which does not call the C; a few hand-computed rows check the model itself.
 * Synthetic data in `ps1ram` at the data symbols' offsets (the cos/sin table random), the display buffer at a place of its own; every byte of both windows is a sentinel. A
 * buffer byte of 2 or more would write far from the window (the asm does not limit it): not tested, the game keeps 0 and 1. */
#include "functest.h"

#include "common.h"
#include "gamehelpers.h"
#include "memmap.h"
#include "psyq/libgpu.h"
#include "psyq/libgte.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

_Static_assert(FT_SAME_TYPE(Load_screen_close_ring, ModeFn), "Load_screen_close_ring is a step of the table Load_screen_step_handlers (ModeFn)");

#define OFF_KIND 0x00098A68u  /* Fade_ctl: u8 (the first byte of the fade control) */
#define OFF_A6A 0x00098A6Au   /* Fade_ctl_step: u8 */
#define OFF_SUB 0x00098A6Bu   /* Fade_ctl_substep: s8 */
#define OFF_CNT 0x00098A6Cu   /* Fade_ctl_counter: the counter byte */
#define OFF_EN 0x00098A70u    /* Fade_overlay_enable: s16 */
#define OFF_COLOR 0x00098A76u /* Fade_overlay_colour: u16 */
#define OFF_BUSY 0x00098810u  /* Frame_skip_draw_otag: s32 */
#define OFF_PTR 0x00098934u   /* D_80098934: address of the display buffer */
#define OFF_RING 0x000991D8u  /* Load_screen_ring_quads: 2 rows of 32 quads, 0x24 each */
#define OFF_TAB 0x00099AD8u   /* Load_screen_ring_sincos: 32 x {s16 cos, s16 sin} */
#define OFF_DR 0x00098160u    /* Load_screen_draw_modes: DR_MODE[], 0xC each */
#define ROW 0x480u
#define QUAD 0x24u
#define WIN_LO 0x00098100u /* window: every variable above, both rows of the ring, the table and the draw-mode packets */
#define WIN_LEN 0x2000u
#define DB 0x00100000u /* the display buffer */
#define DB_WIN (DB + 0x60u)
#define DB_WIN_LEN 0x30u
#define OT 0x78u /* the entry's offset in the display buffer */
#define WHITE (0xFFu * 0x010101u) /* the outer corners' colour word (r = g = b = 0xFF, the code byte 0) */
#define OFF_SINTAB 0x00092348u /* D_80092348: the library's quarter-wave table (1,025 halfwords) that the PC's rsin / rcos read from ps1ram */

static u8 shadow[PS1_RAM_SIZE];

static u32 rng_state = 0x18BB8u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static u32 rd32(const u8 *img, u32 off) {
    u32 v;
    memcpy(&v, img + off, 4);
    return v;
}
static s16 rd16s(const u8 *img, u32 off) {
    s16 v;
    memcpy(&v, img + off, 2);
    return v;
}
static void wr32(u8 *img, u32 off, u32 v) {
    memcpy(img + off, &v, 4);
}
static void wr16(u8 *img, u32 off, u16 v) {
    memcpy(img + off, &v, 2);
}
static u32 strip(u32 a) {
    return a & PS1_RAM_MASK;
}

/* an OT tag word's link, through libgpu.h's accessors on a local copy (the link math is the header's, C6) */
static u32 tag_link(u32 w) {
    return getaddr(&w);
}
static u32 tag_with_link(u32 w, u32 link) {
    setaddr(&w, link);
    return w;
}

/* SetDrawMode(dr, 1, 1, 0x140, NULL) as the PC build's HLE leaves it */
static void set_draw_mode(u8 *img, u32 dr) {
    img[dr + 3] = 2;
    wr32(img, dr + 4, 0xE1000000u | 0x400u | 0x200u | 0x140u);
    wr32(img, dr + 8, 0);
}

/* the link of one packet into the entry of the display buffer db (an address as the word holds it) */
static void link_packet(u8 *img, u32 db, u32 pkt) {
    u32 w = rd32(img, pkt), ot = rd32(img, strip(db) + OT);

    wr32(img, pkt, tag_with_link(w, tag_link(ot)));
    ot = rd32(img, strip(db) + OT);
    wr32(img, strip(db) + OT, tag_with_link(ot, tag_link(PS1_KSEG0_BASE + pkt)));
}

/* the 32 quads of a frame: inner radius r (corners 0, 1: >> 12); outer: mul_o with the shift sh_o (corners 2, 3) */
static void ring(u8 *img, u32 db, s32 r, s32 mul_o, int sh_o, u8 buf) {
    u32 i;

    for (i = 0; i < 32; i++) {
        u32 j = (i + 1) & 31, q = OFF_RING + (u32)buf * ROW + i * QUAD;
        s32 ci = rd16s(img, OFF_TAB + 4 * i), si = rd16s(img, OFF_TAB + 4 * i + 2);
        s32 cj = rd16s(img, OFF_TAB + 4 * j), sj = rd16s(img, OFF_TAB + 4 * j + 2);

        wr16(img, q + 0x08, (u16)(((ci * r) >> 12) + 0xA0));
        wr16(img, q + 0x0A, (u16)(((si * r) >> 12) + 0x78));
        wr16(img, q + 0x10, (u16)(((cj * r) >> 12) + 0xA0));
        wr16(img, q + 0x12, (u16)(((sj * r) >> 12) + 0x78));
        wr16(img, q + 0x18, (u16)(((ci * mul_o) >> sh_o) + 0xA0));
        wr16(img, q + 0x1A, (u16)(((si * mul_o) >> sh_o) + 0x78));
        wr16(img, q + 0x20, (u16)(((cj * mul_o) >> sh_o) + 0xA0));
        wr16(img, q + 0x22, (u16)(((sj * mul_o) >> sh_o) + 0x78));
        link_packet(img, db, q);
    }
}

/* the asm on a shadow image; `buf` is the scratchpad byte */
static void asm_model(u8 *img, u8 buf) {
    s32 sub = (s8)img[OFF_SUB];

    if (sub == 0) {
        u32 k, i;

        for (i = 0; i < 32; i++) {
            wr16(img, OFF_TAB + 4 * i, (u16)rcos((s32)(i << 7)));
            wr16(img, OFF_TAB + 4 * i + 2, (u16)rsin((s32)(i << 7)));
        }
        for (k = 0; k < 2; k++) {
            for (i = 0; i < 32; i++) {
                u32 q = OFF_RING + k * ROW + i * QUAD;

                wr32(img, q + 0x00, 0x08000000u);
                wr32(img, q + 0x04, 0x3A000000u);
                wr32(img, q + 0x0C, 0);
                wr32(img, q + 0x14, WHITE);
                wr32(img, q + 0x1C, WHITE);
            }
            set_draw_mode(img, OFF_DR + 0xC * k);
        }
        img[OFF_CNT] = 0x3C;
        img[OFF_SUB] = (u8)(img[OFF_SUB] + 1);
    } else if (sub == 1) {
        u32 db = rd32(img, OFF_PTR);
        s32 r = (s8)img[OFF_CNT] * 4;

        wr32(img, OFF_BUSY, 0);
        ring(img, db, r, 105, 11, buf);
        link_packet(img, rd32(img, OFF_PTR), OFF_DR + (u32)buf * 12u);
        img[OFF_CNT] = (u8)(img[OFF_CNT] - 1);
        if (img[OFF_CNT] == 0) {
            img[OFF_CNT] = 5;
            img[OFF_SUB] = (u8)(img[OFF_SUB] + 1);
        }
    } else if (sub == 2) {
        s32 c;

        img[OFF_CNT] = (u8)(img[OFF_CNT] - 1);
        c = (s8)img[OFF_CNT];
        if (c == 0) {
            u8 a6a = img[OFF_A6A];

            wr16(img, OFF_EN, 1);
            img[OFF_KIND] = 0;
            img[OFF_SUB] = 0;
            wr16(img, OFF_COLOR, 0xFF);
            img[OFF_A6A] = (u8)(a6a + 1);
        }
        ring(img, rd32(img, OFF_PTR), c * 4, c * 16 + 16, 12, buf);
        link_packet(img, rd32(img, OFF_PTR), OFF_DR + (u32)buf * 12u);
    }
}

static void setup(u8 sub, u8 cnt, u8 buf, u32 ptr_word, u32 ot_old, u32 tag) {
    u32 i;

    for (i = 0; i < WIN_LEN; i++)
        ps1ram[WIN_LO + i] = (u8)(((i * 0x2B + tag * 0x1D) & 0x7F) | 0x80);
    for (i = 0; i < DB_WIN_LEN; i++)
        ps1ram[DB_WIN + i] = (u8)(((i * 0x3 + tag) & 0x7F) | 0x80);
    for (i = 0; i < 32 * 4; i += 2)
        wr16(ps1ram, OFF_TAB + i, (u16)rng());
    ps1ram[OFF_SUB] = sub;
    ps1ram[OFF_CNT] = cnt;
    wr32(ps1ram, OFF_PTR, ptr_word);
    wr32(ps1ram, DB + OT, ot_old);
    g_scratch[0] = buf;
}

static int windows_equal(const u8 *a, const u8 *b, u32 *bad) {
    u32 i;

    for (i = 0; i < WIN_LEN; i++)
        if (a[WIN_LO + i] != b[WIN_LO + i]) {
            *bad = WIN_LO + i;
            return 0;
        }
    for (i = 0; i < DB_WIN_LEN; i++)
        if (a[DB_WIN + i] != b[DB_WIN + i]) {
            *bad = DB_WIN + i;
            return 0;
        }
    return 1;
}

static void run_case(u8 sub, u8 cnt, u8 buf, u32 ptr_word, u32 ot_old, u32 tag) {
    u32 bad = 0;
    int ok;

    setup(sub, cnt, buf, ptr_word, ot_old, tag);
    memcpy(shadow + WIN_LO, ps1ram + WIN_LO, WIN_LEN);
    memcpy(shadow + DB_WIN, ps1ram + DB_WIN, DB_WIN_LEN);
    asm_model(shadow, buf);

    Load_screen_close_ring();

    ok = windows_equal(ps1ram, shadow, &bad);
    if (!ok)
        fprintf(stderr, "Load_screen_close_ring: case %u (sub %u cnt %u buf %u): 0x%X: got 0x%02X want 0x%02X\n", tag, sub, cnt, buf, bad, ps1ram[bad], shadow[bad]);
    FT_CHECK(ok);
}

/* the model against values worked out by hand from the asm */
static void model_rows(void) {
    u32 q, e = DB + OT;

    /* frame 1, counter 0x10 (r = 64), buffer 1, entry 3 = (0x1000, 0) and entry 4 = (-0x800, 0x7FF): quad 3's corners */
    setup(1, 0x10, 1, PS1_KSEG0_BASE + DB, 0x12345678u, 1);
    wr16(ps1ram, OFF_TAB + 12, 0x1000);
    wr16(ps1ram, OFF_TAB + 14, 0);
    wr16(ps1ram, OFF_TAB + 16, (u16)-0x800);
    wr16(ps1ram, OFF_TAB + 18, 0x7FF);
    memcpy(shadow + WIN_LO, ps1ram + WIN_LO, WIN_LEN);
    memcpy(shadow + DB_WIN, ps1ram + DB_WIN, DB_WIN_LEN);
    asm_model(shadow, 1);
    q = OFF_RING + ROW + 3 * QUAD;
    FT_CHECK(rd16s(shadow, q + 0x08) == 64 + 0xA0 && rd16s(shadow, q + 0x0A) == 0x78);
    FT_CHECK(rd16s(shadow, q + 0x10) == -32 + 0xA0 && rd16s(shadow, q + 0x12) == ((0x7FF * 64) >> 12) + 0x78); /* 31 + 0x78 */
    FT_CHECK(rd16s(shadow, q + 0x18) == 210 + 0xA0 && rd16s(shadow, q + 0x1A) == 0x78);                       /* (0x1000 * 105) >> 11 = 210 */
    FT_CHECK(rd16s(shadow, q + 0x20) == -105 + 0xA0 && rd16s(shadow, q + 0x22) == ((0x7FF * 105) >> 11) + 0x78);
    FT_CHECK(rd32(shadow, OFF_BUSY) == 0 && shadow[OFF_CNT] == 0x0F && shadow[OFF_SUB] == 1);
    /* the entry ends at the draw-mode packet of buffer 1, which links quad 31 of row 1 */
    FT_CHECK(tag_link(rd32(shadow, e)) == tag_link(PS1_KSEG0_BASE + OFF_DR + 12) && (rd32(shadow, e) >> 24) == 0x12);
    FT_CHECK(tag_link(rd32(shadow, OFF_DR + 12)) == tag_link(PS1_KSEG0_BASE + OFF_RING + ROW + 31 * QUAD));
    /* quad 0 takes the old link */
    FT_CHECK(tag_link(rd32(shadow, OFF_RING + ROW)) == tag_link(0x12345678u));

    /* frame 1 at counter 1: set to 5, sub-state 2 */
    setup(1, 1, 0, PS1_KSEG0_BASE + DB, 0, 2);
    memcpy(shadow + WIN_LO, ps1ram + WIN_LO, WIN_LEN);
    asm_model(shadow, 0);
    FT_CHECK(shadow[OFF_CNT] == 5 && shadow[OFF_SUB] == 2);

    /* frame 2 at counter 1: c = 0 (r = 0, R = 16), the fade overlay on, the step advanced */
    setup(2, 1, 0, PS1_KSEG0_BASE + DB, 0, 3);
    wr16(ps1ram, OFF_TAB, 0x1000);
    ps1ram[OFF_A6A] = 0xFF;
    memcpy(shadow + WIN_LO, ps1ram + WIN_LO, WIN_LEN);
    memcpy(shadow + DB_WIN, ps1ram + DB_WIN, DB_WIN_LEN);
    asm_model(shadow, 0);
    FT_CHECK(rd16s(shadow, OFF_RING + 0x08) == 0xA0 && rd16s(shadow, OFF_RING + 0x18) == 16 + 0xA0);
    FT_CHECK(shadow[OFF_CNT] == 0 && shadow[OFF_SUB] == 0 && shadow[OFF_KIND] == 0 && shadow[OFF_A6A] == 0);
    FT_CHECK(rd16s(shadow, OFF_EN) == 1 && rd16s(shadow, OFF_COLOR) == 0xFF);

    /* frame 2 at counter 0x81: c = -128 (the signed byte): R = -2032, r = -512 */
    setup(2, 0x81, 0, PS1_KSEG0_BASE + DB, 0, 4);
    wr16(ps1ram, OFF_TAB, 0x1000);
    memcpy(shadow + WIN_LO, ps1ram + WIN_LO, WIN_LEN);
    memcpy(shadow + DB_WIN, ps1ram + DB_WIN, DB_WIN_LEN);
    asm_model(shadow, 0);
    FT_CHECK(rd16s(shadow, OFF_RING + 0x08) == -512 + 0xA0 && rd16s(shadow, OFF_RING + 0x18) == -2032 + 0xA0 && shadow[OFF_CNT] == 0x80);

    /* set-up: entry 8 is (rcos(0x400), rsin(0x400)), entry 0 (rcos(0), rsin(0)) (with
     * the synthetic table of functest_Load_screen_close_ring: rsin(0x400) = 4096, rcos(0x400) = rsin(0x800) = 0, rcos(0) = 4096, rsin(0) = 0); quad 5 of row 1 */
    setup(0, 0, 0, PS1_KSEG0_BASE + DB, 0, 5);
    memcpy(shadow + WIN_LO, ps1ram + WIN_LO, WIN_LEN);
    asm_model(shadow, 0);
    FT_CHECK(rd16s(shadow, OFF_TAB + 32) == 0 && rd16s(shadow, OFF_TAB + 34) == 4096 && rd16s(shadow, OFF_TAB) == 4096 && rd16s(shadow, OFF_TAB + 2) == 0);
    FT_CHECK(rd16s(shadow, OFF_TAB + 4) == 4 * 0x380 && rd16s(shadow, OFF_TAB + 6) == 4 * 0x80); /* entry 1: rcos(0x80) = rsin(0x480) = table[0x380] */
    q = OFF_RING + ROW + 5 * QUAD;
    FT_CHECK(rd32(shadow, q) == 0x08000000u && rd32(shadow, q + 4) == 0x3A000000u && rd32(shadow, q + 12) == 0 && rd32(shadow, q + 20) == WHITE &&
             rd32(shadow, q + 28) == WHITE && rd32(shadow, q + 8) == rd32(ps1ram, q + 8));
    FT_CHECK(shadow[OFF_CNT] == 0x3C && shadow[OFF_SUB] == 1 && rd32(shadow, OFF_DR + 16) == 0xE1000740u);

    /* sub-states 3 and 0x80: nothing */
    setup(3, 7, 0, PS1_KSEG0_BASE + DB, 0, 6);
    memcpy(shadow + WIN_LO, ps1ram + WIN_LO, WIN_LEN);
    asm_model(shadow, 0);
    FT_CHECK(memcmp(shadow + WIN_LO, ps1ram + WIN_LO, WIN_LEN) == 0);
}

void functest_Load_screen_close_ring(void) {
    static const u8 SUBS[] = {0, 1, 2, 3, 0x7F, 0x80, 0xFF};
    static const u8 CNTS[] = {0, 1, 2, 3, 5, 0x3B, 0x3C, 0x3D, 0x40, 0x7F, 0x80, 0x81, 0xFF};
    static const u32 OTS[] = {0x00000000u, 0x01000001u, 0x5A00FFFFu, (1u << 31) | 0x800000u, 0xFFu << PSX_TAG_LEN_SHIFT, 0x00AAAAAAu};
    enum { NS = sizeof(SUBS) / sizeof(SUBS[0]), NC = sizeof(CNTS) / sizeof(CNTS[0]), NO = sizeof(OTS) / sizeof(OTS[0]) };
    u32 tag = 10, s, c, b, o, i;
    static u8 saved[1025 * 2];

    /* a synthetic quarter wave (entry i = 4 i, so 4096 at the peak; not the game's table) in place of whatever ps1ram holds there, put back at the end */
    memcpy(saved, ps1ram + OFF_SINTAB, sizeof(saved));
    for (i = 0; i <= 1024; i++)
        wr16(ps1ram, OFF_SINTAB + 2 * i, (u16)(4 * i));

    model_rows();

    /* every sub-state byte (signed: 0x80 and 0xFF are negative), the counter edges, both buffers, the entry's link and length edges */
    for (s = 0; s < NS; s++)
        for (c = 0; c < NC; c++)
            for (b = 0; b < 2; b++)
                for (o = 0; o < NO; o++)
                    run_case(SUBS[s], CNTS[c], (u8)b, PS1_KSEG0_BASE + DB, OTS[o], tag++);

    /* the display buffer's address through KSEG1 */
    for (b = 0; b < 2; b++) {
        run_case(1, 0x10, (u8)b, PS1_KSEG1_BASE + DB, 0x77ABCDEFu, tag++);
        run_case(2, 0x10, (u8)b, PS1_KSEG1_BASE + DB, 0x42123456u, tag++);
    }

    /* the whole counter byte in both frames, both buffers (the radii run over the signed range) */
    for (s = 1; s <= 2; s++)
        for (c = 0; c < 256; c++)
            for (b = 0; b < 2; b++)
                run_case((u8)s, (u8)c, (u8)b, PS1_KSEG0_BASE + DB, rng(), tag++);

    /* random */
    for (i = 0; i < 400; i++)
        run_case((u8)(rng() % 4u), (u8)rng(), (u8)(rng() & 1u), PS1_KSEG0_BASE + DB, rng(), tag++);
    memcpy(ps1ram + OFF_SINTAB, saved, sizeof(saved));
}
