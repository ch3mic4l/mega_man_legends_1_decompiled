/* Equivalence test of the FAKEMATCH `Load_screen_bands_close` (src/main/game_80017618.c): stage-load step 5, two grey bands closing in from the top and the bottom of the screen.
 * Boot rung of `build/pc/fncov/default.json` (calls only SetDrawMode, the PC build's HLE). The expectation comes from the original asm, read instruction by instruction
 * (Load_screen_bands_close.s of the matching build's split):
 *
 *   - the sub-state is the signed byte at Fade_ctl_substep: 0 runs the set-up, 1 the frame, anything else returns with nothing written;
 *   - set-up: for the display buffer k = 0, 1 (row stride 0x480 in the ring Load_screen_ring_quads) and its two quads i = 0, 1 (stride 0x24): the words +0 = 0x08000000 (length 8,
 *     link 0), +4 = 0x3A000000 (code 0x3A: semi-transparent gouraud quad, colour 0), +0xC = 0, +0x14 = 0x303030, +0x1C = 0x303030 (the other colours); the other words are
 *     not written. Then SetDrawMode(Load_screen_draw_modes + 0xC * k, 1, 1, 0x140, NULL), which the PC build's HLE leaves as: tag length byte (+3) 2, word +4 = 0xE1000000 | 0x400 | 0x200
 *     | 0x140, word +8 = 0 (the link bytes +0..+2 are kept). Then the counter byte Fade_ctl_counter = 0x3C and the sub-state Fade_ctl_substep = (unsigned byte) + 1;
 *   - frame: b is the unsigned byte at scratchpad 0 (not limited), c the SIGNED byte at Fade_ctl_counter; Frame_skip_draw_otag = 0 (a word); y = (0x3C - c) * 3 in 32 bits. The upper quad
 *     is Load_screen_ring_quads + 0x480 * b, the lower one +0x24 further. Upper: x0 (+8) = 0, y0 (+0xA) = y, x1 (+0x10) = 0x140, y1 (+0x12) = y, x2 (+0x18) = 0, y2 (+0x1A) = 0,
 *     x3 (+0x20) = 0x140, y3 (+0x22) = 0 (halfwords; y is truncated to 16 bits). Lower: y0 = y1 = 0xF0 - y (truncated), y2 = y3 = 0xF0, the x as above. D_80098934 holds
 *     the address of the display buffer; its word at +0x78 is the third ordering-table entry. Each of the three packets (upper quad, lower quad, DR_MODE Load_screen_draw_modes + 0xC * b)
 *     in this order is linked at the head of that entry: packet.tag keeps its length byte and takes the entry's 24-bit link, the entry keeps its length byte and takes the
 *     packet's address (low 24 bits). Result: entry -> DR -> lower -> upper -> the old link;
 *   - then the counter byte is decremented (unsigned load, byte store). While it is non-zero the function ends. At zero: Fade_overlay_enable = 1 (halfword), Fade_ctl_step = (unsigned byte)
 *     + 1, the byte Fade_ctl = 0, Fade_ctl_substep = 0, Fade_overlay_colour = 0xFF (halfword).
 *
 * Two independent expectations per call: (1) `construct()`, field by field from the description above for the buffers the game uses (b = 0, 1); (2) `asm_model()`, the asm's
 * loads and stores in order on a shadow image. Neither calls the C. Synthetic data in `ps1ram` at the data symbols' offsets, the display buffer at a place of its own; every
 * byte of both windows is a sentinel. A buffer byte of 2 or more would write far from the window (the asm does not limit it): not tested, the game keeps 0 and 1. */
#include "functest.h"

#include "common.h"
#include "gamehelpers.h"
#include "memmap.h"
#include "psyq/libgpu.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

_Static_assert(FT_SAME_TYPE(Load_screen_bands_close, ModeFn), "Load_screen_bands_close is a step of the table Load_screen_step_handlers (ModeFn)");


#define OFF_KIND 0x00098A68u  /* Fade_ctl: u8 (the first byte of the fade control) */
#define OFF_A6A 0x00098A6Au   /* Fade_ctl_step: u8 */
#define OFF_SUB 0x00098A6Bu   /* Fade_ctl_substep: s8 */
#define OFF_CNT 0x00098A6Cu   /* Fade_ctl_counter: the counter byte */
#define OFF_EN 0x00098A70u    /* Fade_overlay_enable: s16 */
#define OFF_COLOR 0x00098A76u /* Fade_overlay_colour: u16 */
#define OFF_BUSY 0x00098810u  /* Frame_skip_draw_otag: s32 */
#define OFF_PTR 0x00098934u   /* D_80098934: address of the display buffer */
#define OFF_RING 0x000991D8u  /* Load_screen_ring_quads: 2 rows of 32 quads, 0x24 each */
#define OFF_DR 0x00098160u    /* Load_screen_draw_modes: DR_MODE[], 0xC each */
#define ROW 0x480u
#define QUAD 0x24u
#define WIN_LO 0x00098100u /* window: covers every variable above, both rows of the ring and the draw-mode packets */
#define WIN_LEN 0x1F00u
#define DB 0x00100000u /* the display buffer */
#define DB_WIN (DB + 0x60u)
#define DB_WIN_LEN 0x30u
#define OT 0x78u /* the entry's offset in the display buffer */

static u8 shadow[PS1_RAM_SIZE];
static u8 want[PS1_RAM_SIZE];

static u32 rng_state = 0x19210u;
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

/* the link of one packet into the entry: the packet takes the entry's link, the entry the packet's address (both keep their length bytes) */
static void link_packet(u8 *img, u32 db, u32 pkt) {
    u32 w = rd32(img, pkt), ot = rd32(img, strip(db) + OT);

    wr32(img, pkt, tag_with_link(w, tag_link(ot)));
    ot = rd32(img, strip(db) + OT);
    wr32(img, strip(db) + OT, tag_with_link(ot, tag_link(PS1_KSEG0_BASE + pkt)));
}

/* the asm on a shadow image; `buf` is the scratchpad byte */
static void asm_model(u8 *img, u8 buf) {
    s32 sub = (s8)img[OFF_SUB];

    if (sub == 0) {
        u32 k, i;

        for (k = 0; k < 2; k++) {
            for (i = 0; i < 2; i++) {
                u32 q = OFF_RING + k * ROW + i * QUAD;

                wr32(img, q + 0x00, 0x08000000u);
                wr32(img, q + 0x04, 0x3A000000u);
                wr32(img, q + 0x0C, 0);
                wr32(img, q + 0x14, 0x303030u);
                wr32(img, q + 0x1C, 0x303030u);
            }
            set_draw_mode(img, OFF_DR + 0xC * k);
        }
        img[OFF_CNT] = 0x3C;
        img[OFF_SUB] = (u8)(img[OFF_SUB] + 1);
    } else if (sub == 1) {
        u32 db = rd32(img, OFF_PTR);
        u32 q0 = OFF_RING + (u32)buf * ROW, q1;
        s32 c = (s8)img[OFF_CNT], y, y1;
        u32 dr = OFF_DR + (u32)buf * 12u;
        u8 left;

        wr32(img, OFF_BUSY, 0);
        y = (0x3C - c) * 3;
        wr16(img, q0 + 0x08, 0);
        wr16(img, q0 + 0x0A, (u16)y);
        wr16(img, q0 + 0x10, 0x140);
        wr16(img, q0 + 0x12, (u16)y);
        wr16(img, q0 + 0x18, 0);
        wr16(img, q0 + 0x1A, 0);
        wr16(img, q0 + 0x20, 0x140);
        wr16(img, q0 + 0x22, 0);
        link_packet(img, db, q0);
        q1 = q0 + QUAD;
        y1 = 0xF0 - y;
        wr16(img, q1 + 0x0A, (u16)y1);
        wr16(img, q1 + 0x12, (u16)y1);
        wr16(img, q1 + 0x08, 0);
        wr16(img, q1 + 0x10, 0x140);
        wr16(img, q1 + 0x18, 0);
        wr16(img, q1 + 0x1A, 0xF0);
        wr16(img, q1 + 0x20, 0x140);
        wr16(img, q1 + 0x22, 0xF0);
        link_packet(img, db, q1);
        link_packet(img, db, dr);
        left = (u8)(img[OFF_CNT] - 1);
        img[OFF_CNT] = left;
        if (left == 0) {
            u8 a6a = img[OFF_A6A];

            wr16(img, OFF_EN, 1);
            img[OFF_KIND] = 0;
            img[OFF_SUB] = 0;
            wr16(img, OFF_COLOR, 0xFF);
            img[OFF_A6A] = (u8)(a6a + 1);
        }
    }
}

/* by construction, field by field, for the buffers the game uses */
static void construct(u8 *img, u8 buf, u8 sub, u8 cnt, u32 ot_old, const u32 *tag_old) {
    u32 k, i;

    if (sub == 0) {
        for (k = 0; k < 2; k++) {
            for (i = 0; i < 2; i++) {
                u32 q = OFF_RING + k * ROW + i * QUAD;

                wr32(img, q, 0x08000000u);
                wr32(img, q + 4, 0x3A000000u);
                wr32(img, q + 12, 0);
                wr32(img, q + 20, 0x303030u);
                wr32(img, q + 28, 0x303030u);
            }
            set_draw_mode(img, OFF_DR + 0xC * k);
        }
        img[OFF_CNT] = 0x3C;
        img[OFF_SUB] = (u8)(sub + 1u);
        return;
    }
    if (sub == 1) {
        u32 q0 = OFF_RING + (u32)buf * ROW, q1 = q0 + QUAD, dr = OFF_DR + (u32)buf * 12u;
        s32 y = (0x3C - (s8)cnt) * 3;
        u32 e = strip(DB) + OT, link_q0, link_q1, link_dr;

        wr32(img, OFF_BUSY, 0);
        /* upper quad, lower quad, draw mode: the entry ends pointing at the draw mode, which points at the lower quad, which points at the upper, which takes the old link */
        link_q0 = tag_link(PS1_KSEG0_BASE + q0);
        link_q1 = tag_link(PS1_KSEG0_BASE + q1);
        link_dr = tag_link(PS1_KSEG0_BASE + dr);
        wr16(img, q0 + 8, 0);
        wr16(img, q0 + 10, (u16)y);
        wr16(img, q0 + 16, 0x140);
        wr16(img, q0 + 18, (u16)y);
        wr16(img, q0 + 24, 0);
        wr16(img, q0 + 26, 0);
        wr16(img, q0 + 32, 0x140);
        wr16(img, q0 + 34, 0);
        wr16(img, q1 + 8, 0);
        wr16(img, q1 + 10, (u16)(0xF0 - y));
        wr16(img, q1 + 16, 0x140);
        wr16(img, q1 + 18, (u16)(0xF0 - y));
        wr16(img, q1 + 24, 0);
        wr16(img, q1 + 26, 0xF0);
        wr16(img, q1 + 32, 0x140);
        wr16(img, q1 + 34, 0xF0);
        wr32(img, q0, tag_with_link(tag_old[0], tag_link(ot_old)));
        wr32(img, q1, tag_with_link(tag_old[1], link_q0));
        wr32(img, dr, tag_with_link(tag_old[2], link_q1));
        wr32(img, e, tag_with_link(ot_old, link_dr));
        img[OFF_CNT] = (u8)(cnt - 1u);
        if ((u8)(cnt - 1u) == 0) {
            wr16(img, OFF_EN, 1);
            img[OFF_A6A] = (u8)(img[OFF_A6A] + 1u);
            img[OFF_KIND] = 0;
            img[OFF_SUB] = 0;
            wr16(img, OFF_COLOR, 0xFF);
        }
    }
}

static int overlap(u32 a, u32 alen, u32 b, u32 blen) {
    return a < b + blen && b < a + alen;
}

static void run_case(u8 sub, u8 cnt, u8 buf, u32 ptr_word, u32 ot_old, u32 tag, u32 seed) {
    u32 i, bad = 0, tag_old[3];
    int ok;
    u32 q0 = OFF_RING + (u32)buf * ROW, dr = OFF_DR + (u32)buf * 12u;

    for (i = 0; i < WIN_LEN; i++)
        ps1ram[WIN_LO + i] = (u8)(((i * 0x2B + tag * 0x1D) & 0x7F) | 0x80);
    for (i = 0; i < DB_WIN_LEN; i++)
        ps1ram[DB_WIN + i] = (u8)(((i * 0x3 + tag) & 0x7F) | 0x80);
    ps1ram[OFF_SUB] = sub;
    ps1ram[OFF_CNT] = cnt;
    wr32(ps1ram, OFF_PTR, ptr_word);
    wr32(ps1ram, DB + OT, ot_old);
    tag_old[0] = rd32(ps1ram, q0);
    tag_old[1] = rd32(ps1ram, q0 + QUAD);
    tag_old[2] = rd32(ps1ram, dr);
    (void)seed;
    g_scratch[0] = buf;

    memcpy(shadow + WIN_LO, ps1ram + WIN_LO, WIN_LEN);
    memcpy(shadow + DB_WIN, ps1ram + DB_WIN, DB_WIN_LEN);
    memcpy(want + WIN_LO, ps1ram + WIN_LO, WIN_LEN);
    memcpy(want + DB_WIN, ps1ram + DB_WIN, DB_WIN_LEN);
    asm_model(shadow, buf);
    /* the construction applies when the words it writes do not overlap each other or the variables (only the game's own buffers 0 and 1 here) */
    if (buf < 2 && ((sub == 0) || (sub == 1))) {
        u32 d = OFF_DR + (u32)buf * 12u;
        int clean = !overlap(q0, 0x48, OFF_BUSY, 4) && !overlap(d, 12, OFF_BUSY, 4);

        if (clean) {
            construct(want, buf, sub, cnt, ot_old, tag_old);
            FT_CHECK(memcmp(shadow + WIN_LO, want + WIN_LO, WIN_LEN) == 0 && memcmp(shadow + DB_WIN, want + DB_WIN, DB_WIN_LEN) == 0);
        }
    }
    memcpy(want + WIN_LO, shadow + WIN_LO, WIN_LEN);
    memcpy(want + DB_WIN, shadow + DB_WIN, DB_WIN_LEN);

    Load_screen_bands_close();

    ok = memcmp(ps1ram + WIN_LO, want + WIN_LO, WIN_LEN) == 0 && memcmp(ps1ram + DB_WIN, want + DB_WIN, DB_WIN_LEN) == 0;
    if (!ok) {
        for (i = 0; i < WIN_LEN; i++)
            if (ps1ram[WIN_LO + i] != want[WIN_LO + i]) {
                bad = WIN_LO + i;
                break;
            }
        if (!bad)
            for (i = 0; i < DB_WIN_LEN; i++)
                if (ps1ram[DB_WIN + i] != want[DB_WIN + i]) {
                    bad = DB_WIN + i;
                    break;
                }
        fprintf(stderr, "Load_screen_bands_close: case %u (sub %u cnt %u buf %u): 0x%X: got 0x%02X want 0x%02X\n", tag, sub, cnt, buf, bad, ps1ram[bad], want[bad]);
    }
    FT_CHECK(ok);
}

void functest_Load_screen_bands_close(void) {
    static const u8 SUBS[] = {0, 1, 2, 3, 0x7F, 0x80, 0xFF};
    static const u8 CNTS[] = {0, 1, 2, 3, 0x3B, 0x3C, 0x3D, 0x40, 0x7F, 0x80, 0x81, 0xFF};
    static const u32 OTS[] = {0x00000000u, 0x01000001u, 0x5A00FFFFu, (1u << 31) | 0x800000u, 0xFFu << PSX_TAG_LEN_SHIFT, 0x00AAAAAAu};
    enum { NS = sizeof(SUBS) / sizeof(SUBS[0]), NC = sizeof(CNTS) / sizeof(CNTS[0]), NO = sizeof(OTS) / sizeof(OTS[0]) };
    u32 tag = 1, s, c, b, o, i;

    /* every sub-state byte (signed: 0x80 and 0xFF are negative), the counter edges, both buffers, the entry's link and length edges */
    for (s = 0; s < NS; s++)
        for (c = 0; c < NC; c++)
            for (b = 0; b < 2; b++)
                for (o = 0; o < NO; o++)
                    run_case(SUBS[s], CNTS[c], (u8)b, PS1_KSEG0_BASE + DB, OTS[o], tag++, 0);

    /* the display buffer's address through KSEG1 and with the high bits other than the usual */
    for (b = 0; b < 2; b++) {
        run_case(1, 0x10, (u8)b, PS1_KSEG1_BASE + DB, 0x77ABCDEFu, tag++, 0);
        run_case(1, 1, (u8)b, PS1_KSEG1_BASE + DB, 0x42123456u, tag++, 0);
    }

    /* the whole counter byte, both buffers (the y rows run over the signed range: the load is `lb`) */
    for (c = 0; c < 256; c++)
        for (b = 0; b < 2; b++)
            run_case(1, (u8)c, (u8)b, PS1_KSEG0_BASE + DB, rng(), tag++, 0);

    /* random */
    for (i = 0; i < 400; i++)
        run_case((u8)(rng() % 3u), (u8)rng(), (u8)(rng() & 1u), PS1_KSEG0_BASE + DB, rng(), tag++, 0);
}
