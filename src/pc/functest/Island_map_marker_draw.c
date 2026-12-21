/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets, the expected halfwords derived by hand from the asm and random sentinels. */
/* Equivalence test of the MATCHING `Island_map_marker_draw` (src/main/island_map_debug.c): the SELECT menu's marker quad. The expectation comes from the original asm (Island_map_marker_draw.s of the
 * matching build's split), read instruction by instruction:
 *
 *   - s = the game stage byte (Game_stage, 0x800C1B60, lbu) - 3, as a signed byte (sll/sra 24); an unsigned s of 27 or more takes the default arm. The 27-entry jump table
 *     (jtbl_8001136C): s = 0 and 24 (stages 3 and 27): the index is the signed byte at Game_work + 0x51 (b51) cut at 3 from above (slti 3: below 3 it stays, negative too); s = 12: 6; s = 16: 10;
 *     s = 25: 8; s = 20 and 26 (stages 23 and 29): RETURN with nothing done; every other entry and every other s: the signed byte at Game_work + 0x50 (b50: the stage byte itself).
 *   - x = the halfword (lh) at 0x8008DB34 + 4 * index, y = the halfword (lh) at 0x8008DB36 + 4 * index (the index may be negative: the table is read before its start).
 *   - the packet is the 0x28 bytes at the primitive cursor (the word at scratchpad 0x70); the cursor is stored back advanced by 0x28 (before the packet is written). The packet: the word 0x09000000 at
 *     +0 (the length 9 and a zero link), the word 0x2C808080 at +4, the halfword 0x8C at +0x16, 0x3E80 at +0xE; u = (the halfword at scratchpad 2 & 7) << 4 (andi/sll); the halfword pairs
 *     x + 0x18 at +8 and +0x18, x + 0x27 at +0x10 and +0x20, y - 8 at +0xA and +0x12, y + 7 at +0x1A and +0x22 (the sums are cut to 16 bits by the sh); the texture halfwords
 *     u | 0xF000 at +0xC, (u + 0xF) | 0xF000 at +0x14, u | 0xFF00 at +0x1C and (u + 0xF) | 0xFF00 at +0x24; the halfwords at +0x1E and +0x26 are never written; then AddPrim(*D_80098934 + 0x78,
 *     packet): the packet's link becomes the entry's link, the entry's link the packet's address (24 bits each, the length bytes kept).
 *
 * Two independent expectations: (1) the literal rows, derived by hand from the list above (the packet's halfwords, nothing else is checked there); (2) two models over ps1ram + scratchpad: `model_cons`
 * (the packet built field by field in a libgpu POLY_FT4, then copied, the link by the libgpu accessors) and `model_asm` (the asm's stores in its own order, with the flaws W(n) switchable). model_cons ==
 * model_asm, and the C == both on EVERY byte of ps1ram and the scratchpad (the models log what they touch; the C's changes are found by a scan of ps1ram against the case's image). The flawed
 * models W(1..N) each differ from the C on a seeded case (the controls that the compare sees a wrong table, constant, offset, width or link). The cases are seeded: every stage byte x the b51 edge
 * values x a random table (the whole window around the table, x, y near the 16-bit edges) x the scratchpad halfword x random placements, with the arms counted. */
#include "functest.h"
#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "psyq/libgpu.h"
#include "runtime.h"
#include "islandmap.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

_Static_assert(FT_SAME_TYPE(Island_map_marker_draw, void (void)), "Island_map_marker_draw takes nothing and returns nothing");

#define GSTAGE 0x000C1B60u /* Game_stage = Game_work + 0x50; b51 follows */
#define TBL 0x0008DB34u    /* Island_map_marker_points: per index 4 bytes, x then y */
#define TWIN 0x200u        /* the table window: 0x200 bytes before the start (index -128) and after it (up to 0x1FF: index 127) */
#define DBPTR 0x00098934u  /* D_80098934: the display buffer's address */
#define OT2 0x78u          /* the entry, in the display buffer */
#define DBWIN 0xA0u
#define MARGIN 0x20u
#define PWIN (0x28u + 2u * MARGIN)
#define SPPTR 0x70u        /* scratchpad: the primitive cursor */
#define SPU 2u             /* scratchpad: the halfword the texture offset comes from */

static u8 ram_base[PS1_RAM_SIZE];
static u8 ram_m[PS1_RAM_SIZE];
static u8 sp_base[PS1_SCRATCH_SIZE];
static u8 sp_m[PS1_SCRATCH_SIZE];

static int g_wrong;
#define W(n) (g_wrong == (n))
static u32 rng_state = 0x62880u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static u32 touched[96];
static unsigned ntouched;
static unsigned path_seen[8];
static unsigned fx_fail;

static void put_all(u32 off, const void *src, u32 len) {
    memcpy(ram_base + off, src, len);
    memcpy(ram_m + off, src, len);
    memcpy(ps1ram + off, src, len);
}
static void put8(u32 off, u32 v) {
    u8 b = (u8)v;

    put_all(off, &b, 1);
}
static void put16(u32 off, u32 v) {
    u16 h = (u16)v;

    put_all(off, &h, 2);
}
static void put32(u32 off, u32 v) {
    put_all(off, &v, 4);
}
static void sp_put32(u32 off, u32 v) {
    memcpy(sp_base + off, &v, 4);
    memcpy(sp_m + off, &v, 4);
    memcpy(g_scratch + off, &v, 4);
}
static void sp_put16(u32 off, u32 v) {
    u16 h = (u16)v;

    memcpy(sp_base + off, &h, 2);
    memcpy(sp_m + off, &h, 2);
    memcpy(g_scratch + off, &h, 2);
}

/* the models' accesses: writes are logged so that they can be undone and compared */
static u32 mr32(u32 off) {
    u32 v;

    memcpy(&v, ram_m + off, 4);
    return v;
}
static s32 mrs16(u32 off) {
    s16 v;

    memcpy(&v, ram_m + off, 2);
    return v;
}
static void mw8(u32 off, u32 v) {
    ram_m[off] = (u8)v;
    if (ntouched < sizeof(touched) / sizeof(touched[0]))
        touched[ntouched++] = off;
}
static void mw16(u32 off, u32 v) {
    mw8(off, v);
    mw8(off + 1, v >> 8);
}
static void mw32(u32 off, u32 v) {
    mw16(off, v);
    mw16(off + 2, v >> 16);
}
static u32 tag_link(u32 w) {
    return getaddr(&w);
}
/* the 24-bit link a value becomes in a tag (the libgpu accessors cut it) */
static u32 addr24(u32 v) {
    u32 w = 0;

    setaddr(&w, v);
    return getaddr(&w);
}
static u32 tag_with_link(u32 w, u32 link) {
    setaddr(&w, link);
    return w;
}

/* (2b) the asm in its own order; W(n) are the flawed models (the controls) */
static void model_asm(void) {
    u32 gs = ram_m[GSTAGE], pv, ptr;
    s32 s = (s8)(gs - 3u), idx, x, y, frame, b51 = (s8)ram_m[GSTAGE + 1];
    u32 q, ot_off, db, ot, v0;
    u32 sp2;

    if (W(6)) {
        b51 = ram_m[GSTAGE + 1];
    }
    if ((u32)s < 27u) {
        switch (s) {
        case 0:
            idx = b51 < (W(2) ? 2 : 3) ? b51 : 3;
            if (W(1)) {
                idx = b51 > 3 ? b51 : 3;
            }
            break;
        case 12:
            idx = W(3) ? 7 : 6;
            break;
        case 16:
            idx = W(4) ? 11 : 10;
            break;
        case 25:
            idx = W(5) ? 9 : 8;
            break;
        case 20:
            if (!W(22)) {
                return;
            }
            idx = (s8)gs;
            break;
        case 26:
            if (!W(23)) {
                return;
            }
            idx = (s8)gs;
            break;
        case 24:
            idx = b51 < 3 ? b51 : 3;
            if (W(25)) {
                idx = (s8)gs;
            }
            break;
        default:
            idx = W(7) ? (s32)gs : (s8)gs;
            if (W(24) && idx > 3) {
                idx = 3;
            }
            break;
        }
    } else {
        idx = W(7) ? (s32)gs : (s8)gs;
    }
    x = mrs16(TBL + (W(8) ? 2u : 4u) * (u32)idx);
    y = mrs16(TBL + (W(8) ? 2u : 4u) * (u32)idx + (W(9) ? 0u : 2u) + (W(28) ? 4u : 0u));
    memcpy(&ptr, sp_m + SPPTR, 4);
    memcpy(&sp2, sp_m + (W(30) ? 0u : SPU), 4);
    sp2 &= 0xFFFFu;
    pv = ptr;
    q = (pv & PS1_RAM_MASK);
    {
        u32 np = pv + (W(21) ? 0x24u : 0x28u);

        memcpy(sp_m + SPPTR, &np, 4);
    }
    frame = (s32)(((W(14) ? 0xFu : 7u) & sp2) << (W(15) ? 3 : 4));
    mw32(q + 0, W(29) ? 0x0A000000u : 0x09000000u);
    mw16(q + 0x16, W(18) ? 0x8Du : 0x8Cu);
    mw32(q + 4, W(20) ? 0x2D808080u : 0x2C808080u);
    mw16(q + 0x18, (u32)(x + (W(10) ? 0x19 : 0x18)));
    mw16(q + 0x08, (u32)(x + 0x18));
    mw16(q + 0x20, (u32)(x + (W(11) ? 0x28 : 0x27)));
    mw16(q + 0x10, (u32)(x + 0x27));
    mw16(q + 0x12, (u32)(y - (W(12) ? 7 : 8)));
    mw16(q + 0x0A, (u32)(y - 8));
    mw16(q + 0x22, (u32)(y + (W(13) ? 8 : 7)));
    mw16(q + 0x1A, (u32)(y + 7));
    mw16(q + 0x0C, (u32)(frame | (W(16) ? 0xFF00 : 0xF000)));
    mw16(q + 0x14, (u32)((frame + (W(17) ? 0xE : 0xF)) | 0xF000));
    mw16(q + 0x1C, (u32)(frame | (W(16) ? 0xF000 : 0xFF00)));
    mw16(q + 0x24, (u32)((frame + 0xF) | 0xFF00));
    db = mr32(DBPTR) & PS1_RAM_MASK;
    mw16(q + 0x0E, W(19) ? 0x3E81u : 0x3E80u);
    ot_off = db + (W(26) ? 0x74u : OT2);
    ot = mr32(ot_off);
    if (!W(27)) {
        v0 = tag_with_link(mr32(q), tag_link(ot));
        mw32(q, v0);
    }
    mw32(ot_off, tag_with_link(ot, pv));
}

/* (2a) by construction: the packet in a libgpu POLY_FT4, the link by the accessors */
static void model_cons(void) {
    int gs = ram_m[GSTAGE];
    int sel = (int)(s8)(gs - 3);
    int idx = (s8)gs;
    int draw = 1;
    POLY_FT4 p;
    u32 ptr, sp2, q, db, ot, ot_off, tagw;
    int x, y, u;

    if (sel == 0 || sel == 24) {
        int b = (s8)ram_m[GSTAGE + 1];

        idx = b < 3 ? b : 3;
    } else if (sel == 12) {
        idx = 6;
    } else if (sel == 16) {
        idx = 10;
    } else if (sel == 25) {
        idx = 8;
    } else if (sel == 20 || sel == 26) {
        draw = 0;
    }
    if (!draw) {
        return;
    }
    x = mrs16(TBL + 4u * (u32)idx);
    y = mrs16(TBL + 4u * (u32)idx + 2u);
    memcpy(&ptr, sp_m + SPPTR, 4);
    memcpy(&sp2, sp_m + SPU, 4);
    sp2 &= 0xFFFFu;
    u = (int)((sp2 & 7u) * 16u);
    q = ptr & PS1_RAM_MASK;
    memset(&p, 0, sizeof(p));
    setlen(&p, 9);
    setRGB0(&p, 0x80, 0x80, 0x80);
    setcode(&p, 0x2C);
    p.tpage = 0x8C;
    p.clut = 0x3E80;
    p.x0 = (s16)(x + 0x18);
    p.y0 = (s16)(y - 8);
    p.x1 = (s16)(x + 0x27);
    p.y1 = (s16)(y - 8);
    p.x2 = (s16)(x + 0x18);
    p.y2 = (s16)(y + 7);
    p.x3 = (s16)(x + 0x27);
    p.y3 = (s16)(y + 7);
    p.u0 = (u8)u;
    p.v0 = 0xF0;
    p.u1 = (u8)(u + 0xF);
    p.v1 = 0xF0;
    p.u2 = (u8)u;
    p.v2 = 0xFF;
    p.u3 = (u8)(u + 0xF);
    p.v3 = 0xFF;
    db = mr32(DBPTR) & PS1_RAM_MASK;
    ot_off = db + OT2;
    ot = mr32(ot_off);
    /* the tag word: length 9, then AddPrim makes the packet's link the entry's old link */
    memcpy(&tagw, &p, 4);
    setaddr(&tagw, tag_link(ot));
    memcpy(&p, &tagw, 4);
    {
        const u8 *src = (const u8 *)&p;
        unsigned i;

        /* the two pad halfwords (+0x1E, +0x26) are never written by the asm: copy all but them */
        for (i = 0; i < 0x28; i++) {
            if (i == 0x1E || i == 0x1F || i == 0x26 || i == 0x27) {
                continue;
            }
            mw8(q + i, src[i]);
        }
    }
    mw32(ot_off, tag_with_link(ot, ptr));
    {
        u32 np = ptr + 0x28u;

        memcpy(sp_m + SPPTR, &np, 4);
    }
}

/* the case */
typedef struct {
    u32 stage, b51;
    s32 table_x, table_y; /* planted at the index the model will use, when plant is set */
    int plant;
    u32 sp2;
    u32 prb, dbb, oldlink, oldlen;
} Case;

static void fill_case(const Case *c) {
    u32 i;
    u8 buf[2 * TWIN + 4 + 8];

    /* the whole table window and the packet and buffer windows get random bytes */
    for (i = 0; i < sizeof(buf); i++) {
        buf[i] = (u8)rng();
    }
    put_all(TBL - TWIN, buf, 2 * TWIN + 4);
    for (i = 0; i < PWIN; i++) {
        buf[i] = (u8)rng();
    }
    put_all(c->prb - MARGIN, buf, PWIN);
    for (i = 0; i < DBWIN; i++) {
        buf[i] = (u8)rng();
    }
    put_all(c->dbb, buf, DBWIN);
    {
        u32 w = 0;

        setlen(&w, c->oldlen);
        setaddr(&w, c->oldlink);
        put32(c->dbb + OT2, w);
    }
    put32(DBPTR, PS1_KSEG0_BASE + c->dbb);
    put8(GSTAGE, c->stage);
    put8(GSTAGE + 1, c->b51);
    for (i = 0; i < 0x40; i++) {
        buf[i] = (u8)rng();
    }
    memcpy(sp_base, buf, 0x40);
    memcpy(sp_m, buf, 0x40);
    memcpy(g_scratch, buf, 0x40);
    sp_put32(SPPTR, PS1_KSEG0_BASE + c->prb);
    sp_put16(SPU, c->sp2);
    if (c->plant) {
        /* the index the model takes */
        int gs = (int)c->stage, sel = (int)(s8)(gs - 3), idx = (s8)gs;

        if (sel == 0 || sel == 24) {
            int b = (s8)c->b51;

            idx = b < 3 ? b : 3;
        } else if (sel == 12) {
            idx = 6;
        } else if (sel == 16) {
            idx = 10;
        } else if (sel == 25) {
            idx = 8;
        }
        put16(TBL + 4u * (u32)idx, (u32)c->table_x);
        put16(TBL + 4u * (u32)idx + 2u, (u32)c->table_y);
    }
}

/* the model's final bytes at the touched offsets (copied), then the model's changes undone */
static u32 mlist[96];
static u8 mval[96];
static unsigned mn;
static u8 msp[PS1_SCRATCH_SIZE];
static void model_run_and_undo(void (*m)(void)) {
    unsigned i;

    ntouched = 0;
    m();
    mn = ntouched;
    for (i = 0; i < mn; i++) {
        mlist[i] = touched[i];
    }
    memcpy(msp, sp_m, PS1_SCRATCH_SIZE);
    for (i = 0; i < mn; i++) {
        mval[i] = ram_m[mlist[i]];
    }
    for (i = 0; i < mn; i++) {
        ram_m[mlist[i]] = ram_base[mlist[i]];
    }
    memcpy(sp_m, sp_base, PS1_SCRATCH_SIZE);
}

/* the C's changes: every byte of ps1ram that differs from the case's image (restored afterwards); every scratchpad byte */
static u32 clist[4096];
static unsigned cn;
static u8 cval[4096];

static void c_scan(void) {
    u32 i;

    cn = 0;
    for (i = 0; i < PS1_RAM_SIZE; i += 8) {
        unsigned long long a, b;

        memcpy(&a, ps1ram + i, 8);
        memcpy(&b, ram_base + i, 8);
        if (a != b) {
            u32 k;

            for (k = 0; k < 8; k++) {
                if (ps1ram[i + k] != ram_base[i + k] && cn < sizeof(clist) / sizeof(clist[0])) {
                    clist[cn] = i + k;
                    cval[cn] = ps1ram[i + k];
                    cn++;
                }
            }
        }
    }
}

/* does the model's final state (its touched bytes, its scratchpad) equal the C's? The model's final value at each touched offset (a byte written twice has its last value) equals the C's byte there,
 * and every byte the C changed is among the model's touched offsets */
static int equal_to_c(void) {
    unsigned i, j;
    int ok = 1;

    for (i = 0; i < mn; i++) {
        if (ps1ram[mlist[i]] != mval[i]) {
            ok = 0;
        }
    }
    for (j = 0; j < cn; j++) {
        int found = 0;

        for (i = 0; i < mn; i++) {
            if (mlist[i] == clist[j]) {
                found = 1;
            }
        }
        if (!found) {
            ok = 0;
        }
    }
    if (memcmp(msp, g_scratch, PS1_SCRATCH_SIZE) != 0) {
        ok = 0;
    }
    return ok;
}

static int g_checks;
static const char *g_what = "";
#define RK(c) do { g_checks++; if (!(c)) { fx_fail++; if (!g_wrong) fprintf(stderr, "Island_map_marker_draw (%s): check failed: %s (line %d)\n", g_what, #c, __LINE__); } } while (0)

static unsigned flaw_hit[40];
#define NFLAW 30

/* the arm of a case, for the counters */
static int arm_of(const Case *c) {
    int gs = (int)c->stage, sel = (int)(s8)(gs - 3);

    if (sel == 0 || sel == 24) {
        return (s8)c->b51 < 3 ? 0 : 1;
    }
    if (sel == 12) {
        return 2;
    }
    if (sel == 16) {
        return 3;
    }
    if (sel == 25) {
        return 4;
    }
    if (sel == 20 || sel == 26) {
        return 5;
    }
    return ((unsigned)sel < 27u) ? 6 : 7;
}

static void run_case(const Case *c, int with_flaws) {
    int f;

    fill_case(c);
    ntouched = 0;
    Island_map_marker_draw();
    c_scan();
    path_seen[arm_of(c)]++;
    /* (2a) model_cons and (2b) model_asm agree with each other and with the C */
    g_wrong = 0;
    model_run_and_undo(model_cons);
    RK(equal_to_c());
    {
        u32 l1[96], n1 = mn;
        u8 v1[96], s1[PS1_SCRATCH_SIZE];

        memcpy(l1, mlist, sizeof(l1));
        memcpy(v1, mval, sizeof(v1));
        memcpy(s1, msp, sizeof(s1));
        model_run_and_undo(model_asm);
        RK(equal_to_c());
        /* the two models' final states: compare byte by byte over the union of their touched offsets */
        {
            unsigned i, j;

            for (i = 0; i < n1; i++) {
                u8 want = v1[i];

                for (j = 0; j < mn; j++) {
                    if (mlist[j] == l1[i]) {
                        RK(mval[j] == want || 0);
                    }
                }
            }
            RK(memcmp(s1, msp, sizeof(s1)) == 0);
        }
    }
    if (with_flaws) {
        for (f = 1; f <= NFLAW; f++) {
            g_wrong = f;
            model_run_and_undo(model_asm);
            if (!equal_to_c()) {
                flaw_hit[f]++;
            }
        }
        g_wrong = 0;
    }
    /* restore the C's changes */
    {
        unsigned i;

        for (i = 0; i < cn; i++) {
            ps1ram[clist[i]] = ram_base[clist[i]];
        }
        memcpy(g_scratch, sp_base, PS1_SCRATCH_SIZE);
    }
}

/* the literal rows: the packet halfwords that the asm writes, derived by hand */
typedef struct {
    u32 stage, b51, sp2;
    s32 idx;       /* the table index the asm takes (by hand) */
    s32 tx, ty;    /* the table entry planted there */
    int draws;
    u16 x0, x1, y0, y2, uv0, uv1, uv2, uv3; /* +8 (and +0x18), +0x10 (and +0x20), +0xA (and +0x12), +0x1A (and +0x22), +0xC, +0x14, +0x1C, +0x24 */
} Row;

static const Row rows[] = {
    /* stage 5 (s = 2: the default arm): index = b50 = 5; (100, 50): x0 = 124 = 0x7C, x1 = 139 = 0x8B, y0 = 42 = 0x2A, y2 = 57 = 0x39; sp2 = 3: u = 0x30 */
    {5, 0, 3, 5, 100, 50, 1, 0x7C, 0x8B, 0x2A, 0x39, 0xF030, 0xF03F, 0xFF30, 0xFF3F},
    /* stage 3 (s = 0): index = b51 = 2 (below 3); (-20, 16): x0 = 4, x1 = 19 = 0x13, y0 = 8, y2 = 23 = 0x17; sp2 = 7: u = 0x70 */
    {3, 2, 7, 2, -20, 16, 1, 0x0004, 0x0013, 0x0008, 0x0017, 0xF070, 0xF07F, 0xFF70, 0xFF7F},
    /* stage 3, b51 = 9: cut to 3; (0, 0): x0 = 0x18, x1 = 0x27, y0 = -8 = 0xFFF8, y2 = 7; sp2 = 8: u = 0 */
    {3, 9, 8, 3, 0, 0, 1, 0x0018, 0x0027, 0xFFF8, 0x0007, 0xF000, 0xF00F, 0xFF00, 0xFF0F},
    /* stage 27 (s = 24), b51 = 0xFF = -1: index -1 (negative stays); (300, 200): x0 = 324 = 0x144, x1 = 339 = 0x153, y0 = 192 = 0xC0, y2 = 207 = 0xCF; sp2 = 0xFFF9: u = 0x10 */
    {27, 0xFF, 0xFFF9, -1, 300, 200, 1, 0x0144, 0x0153, 0x00C0, 0x00CF, 0xF010, 0xF01F, 0xFF10, 0xFF1F},
    /* stage 15 (s = 12): index 6; (1, 2): x0 = 25 = 0x19, x1 = 40 = 0x28, y0 = -6 = 0xFFFA, y2 = 9; sp2 = 2: u = 0x20 */
    {15, 0x55, 2, 6, 1, 2, 1, 0x0019, 0x0028, 0xFFFA, 0x0009, 0xF020, 0xF02F, 0xFF20, 0xFF2F},
    /* stage 19 (s = 16): index 10; (-1000, 1000): x0 = -976 = 0xFC30, x1 = -961 = 0xFC3F, y0 = 992 = 0x3E0, y2 = 1007 = 0x3EF; sp2 = 4: u = 0x40 */
    {19, 0, 4, 10, -1000, 1000, 1, 0xFC30, 0xFC3F, 0x03E0, 0x03EF, 0xF040, 0xF04F, 0xFF40, 0xFF4F},
    /* stage 28 (s = 25): index 8; (0x7FF0, -0x7FF0 = 0x8010): x0 = 0x8008 (cut), x1 = 0x8017, y0 = 0x8008, y2 = 0x8017 (-0x7FF0 + 7 = 0x8017 - 0x10000); sp2 = 5: u = 0x50 */
    {28, 0, 5, 8, 0x7FF0, -0x7FF0, 1, 0x8008, 0x8017, 0x8008, 0x8017, 0xF050, 0xF05F, 0xFF50, 0xFF5F},
    /* stage 23 (s = 20) and 29 (s = 26): nothing */
    {23, 0, 1, 0, 11, 22, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {29, 0, 1, 0, 11, 22, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    /* stage 2 (s = -1: default arm, unsigned 0xFFFFFFFF): index 2; (3, 4): x0 = 27, x1 = 42, y0 = -4 = 0xFFFC, y2 = 11; sp2 = 0: u = 0 */
    {2, 0, 0, 2, 3, 4, 1, 0x001B, 0x002A, 0xFFFC, 0x000B, 0xF000, 0xF00F, 0xFF00, 0xFF0F},
    /* stage 0x83 (s = 0x80 = -128: default arm): index (s8)0x83 = -125; (10, 20): x0 = 34 = 0x22, x1 = 49 = 0x31, y0 = 12, y2 = 27 = 0x1B; sp2 = 6: u = 0x60 */
    {0x83, 0, 6, -125, 10, 20, 1, 0x0022, 0x0031, 0x000C, 0x001B, 0xF060, 0xF06F, 0xFF60, 0xFF6F},
    /* stage 34 (s = 31: beyond the table, default): index 34; (7, 8): x0 = 31 = 0x1F, x1 = 46 = 0x2E, y0 = 0, y2 = 15; sp2 = 1: u = 0x10 */
    {34, 0, 1, 34, 7, 8, 1, 0x001F, 0x002E, 0x0000, 0x000F, 0xF010, 0xF01F, 0xFF10, 0xFF1F},
    /* stage 4 (s = 1: default via the table's filler entry): index 4; (50, 60): x0 = 74 = 0x4A, x1 = 89 = 0x59, y0 = 52 = 0x34, y2 = 67 = 0x43; sp2 = 0x0F: u = 0x70 */
    {4, 0, 0x0F, 4, 50, 60, 1, 0x004A, 0x0059, 0x0034, 0x0043, 0xF070, 0xF07F, 0xFF70, 0xFF7F},
    /* stage 0x10 (s = 13: default via the filler entry): index 16 */
    {0x10, 0, 3, 16, 5, 6, 1, 0x001D, 0x002C, 0xFFFE, 0x000D, 0xF030, 0xF03F, 0xFF30, 0xFF3F},
    /* stage 0xFF (s = 0xFC = -4: default arm; b51 unused): index (s8)0xFF = -1; (100, -100): x0 = 124, x1 = 139, y0 = -108 = 0xFF94, y2 = -93 = 0xFFA3; sp2 = 6: u = 0x60 */
    {0xFF, 0x7F, 6, -1, 100, -100, 1, 0x007C, 0x008B, 0xFF94, 0xFFA3, 0xF060, 0xF06F, 0xFF60, 0xFF6F},
};

static void check_rows(void) {
    unsigned r;

    for (r = 0; r < sizeof(rows) / sizeof(rows[0]); r++) {
        const Row *w = &rows[r];
        Case c;
        u8 *pk;
        u32 q, v, link;

        memset(&c, 0, sizeof(c));
        c.stage = w->stage;
        c.b51 = w->b51;
        c.sp2 = w->sp2;
        c.prb = 0x00100000u + 0x40u * r;
        c.dbb = 0x00180040u;
        c.oldlink = 0x123456u;
        c.oldlen = 0x05u;
        fill_case(&c);
        put16(TBL + 4u * (u32)w->idx, (u32)w->tx);
        put16(TBL + 4u * (u32)w->idx + 2u, (u32)w->ty);
        /* a sentinel in the pad halfwords, which must stay */
        put32(c.prb + 0x1C, 0xA5A5A5A5u);
        Island_map_marker_draw();
        q = c.prb;
        pk = ps1ram + q;
        {
            static char rowname[24];

            snprintf(rowname, sizeof(rowname), "row %u", r);
            g_what = rowname;
        }
        if (!w->draws) {
            RK(memcmp(ps1ram + c.prb - MARGIN, ram_base + c.prb - MARGIN, PWIN) == 0);
            RK(memcmp(ps1ram + c.dbb, ram_base + c.dbb, DBWIN) == 0);
            memcpy(&v, g_scratch + SPPTR, 4);
            RK(v == PS1_KSEG0_BASE + c.prb);
        } else {
            memcpy(&v, g_scratch + SPPTR, 4);
            RK(v == PS1_KSEG0_BASE + c.prb + 0x28u);
            memcpy(&v, pk, 4);
            RK((v >> 24) == 9u);
            memcpy(&link, ps1ram + c.dbb + OT2, 4);
            RK(tag_link(link) == addr24(PS1_KSEG0_BASE + c.prb));
            RK(tag_link(v) == 0x123456u);
            /* PS1-layout: the POLY_FT4 the draw queued, read at its offsets +0x04 (rgbc), +0x08/+0x10/+0x18/+0x20 (x), +0x0A/+0x12/+0x1A/+0x22 (y), +0x0C/+0x14/+0x1C/+0x24 (uv), +0x0E (clut), +0x16 (tpage), +0x1E/+0x26 (pad) */
            memcpy(&v, pk + 4, 4);
            RK(v == 0x2C808080u);
            RK(*(u16 *)(pk + 0x08) == w->x0 && *(u16 *)(pk + 0x18) == w->x0);
            RK(*(u16 *)(pk + 0x10) == w->x1 && *(u16 *)(pk + 0x20) == w->x1);
            RK(*(u16 *)(pk + 0x0A) == w->y0 && *(u16 *)(pk + 0x12) == w->y0);
            RK(*(u16 *)(pk + 0x1A) == w->y2 && *(u16 *)(pk + 0x22) == w->y2);
            RK(*(u16 *)(pk + 0x0C) == w->uv0);
            RK(*(u16 *)(pk + 0x14) == w->uv1);
            RK(*(u16 *)(pk + 0x1C) == w->uv2);
            RK(*(u16 *)(pk + 0x24) == w->uv3);
            RK(*(u16 *)(pk + 0x16) == 0x8C);
            RK(*(u16 *)(pk + 0x0E) == 0x3E80);
            /* the pad halfwords +0x1E and +0x26 are untouched (the sentinel was put at +0x1C: only +0x1E/+0x1F of it survive) */
            RK(pk[0x1E] == 0xA5 && pk[0x1F] == 0xA5);
            RK(memcmp(pk + 0x26, ram_base + q + 0x26, 2) == 0);
        }
        /* restore */
        c_scan();
        {
            unsigned i;

            for (i = 0; i < cn; i++) {
                ps1ram[clist[i]] = ram_base[clist[i]];
            }
            memcpy(g_scratch, sp_base, PS1_SCRATCH_SIZE);
        }
            }
}

static const u32 stage_edges[] = {0, 1, 2, 3, 4, 5, 15, 16, 17, 18, 19, 20, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 0x7F, 0x80, 0x81, 0x83, 0xFD, 0xFE, 0xFF};
static const u32 b51_edges[] = {0x80, 0x81, 0xFC, 0xFE, 0xFF, 0, 1, 2, 3, 4, 5, 0x7E, 0x7F};

void functest_Island_map_marker_draw(void) {
    static const u32 prbs[] = {0x00100000u, 0x00100028u, 0x00020040u, 0x001EFFA0u, 0x001FFF00u - 0x50u, 0x00078004u};
    static const u32 dbs[] = {0x00100800u, 0x00180040u, 0x000C0C48u, 0x000C0CD8u, 0x001A0000u};
    u32 i, j;
    int f, flawed_missing = 0;

    memset(flaw_hit, 0, sizeof(flaw_hit));
    memset(path_seen, 0, sizeof(path_seen));
    fx_fail = 0;
    g_checks = 0;
    /* the base image: random bytes everywhere, once */
    for (i = 0; i < PS1_RAM_SIZE; i += 4) {
        u32 r = rng();

        memcpy(ram_base + i, &r, 4);
    }
    for (i = 0; i < PS1_SCRATCH_SIZE; i += 4) {
        u32 r = rng();

        memcpy(sp_base + i, &r, 4);
    }
    memcpy(ram_m, ram_base, PS1_RAM_SIZE);
    memcpy(sp_m, sp_base, PS1_SCRATCH_SIZE);
    memcpy(ps1ram, ram_base, PS1_RAM_SIZE);
    memcpy(g_scratch, sp_base, PS1_SCRATCH_SIZE);

    g_what = "rows";
    check_rows();

    g_what = "stage sweep";
    /* every stage byte against the b51 edge values, with a planted table entry at the index the asm takes */
    for (i = 0; i < 256; i++) {
        for (j = 0; j < sizeof(b51_edges) / sizeof(b51_edges[0]); j++) {
            Case c = {0};

            c.stage = i;
            c.b51 = b51_edges[j];
            c.plant = 1;
            c.table_x = (s16)(rng() % 3 == 0 ? 0x7FF0 + (rng() & 0x1F) : rng());
            c.table_y = (s16)(rng() % 3 == 0 ? -0x7FF8 + (rng() & 0x1F) : rng());
            c.sp2 = rng() & 0xFFFFu;
            c.prb = prbs[(i + j) % (sizeof(prbs) / sizeof(prbs[0]))];
            c.dbb = dbs[(i * 3 + j) % (sizeof(dbs) / sizeof(dbs[0]))];
            c.oldlink = (j & 1) ? addr24(rng()) : ((j & 2) ? 0u : PSX_OT_END);
            c.oldlen = (j & 4) ? 0xFFu : rng() & 0xFFu;
            run_case(&c, 1);
        }
    }
    g_what = "stage edges";
    for (i = 0; i < sizeof(stage_edges) / sizeof(stage_edges[0]); i++) {
        for (j = 0; j < 160; j++) {
            Case c = {0};

            c.stage = stage_edges[i];
            c.b51 = rng() & 0xFFu;
            c.plant = 1;
            c.table_x = (s16)rng();
            c.table_y = (s16)rng();
            c.sp2 = rng() & 0xFFFFu;
            c.prb = 0x00150000u + ((rng() % 0xA0000u) & ~3u);
            c.dbb = (rng() & 1 ? 0x00040000u : 0x00100000u) + ((rng() % 0x40000u) & ~3u);
            c.oldlink = addr24(rng());
            c.oldlen = rng() & 0xFFu;
            run_case(&c, 1);
        }
    }
    g_what = "random";
    for (i = 0; i < 1200; i++) {
        Case c = {0};

        c.stage = rng() & 0xFFu;
        c.b51 = rng() & 0xFFu;
        c.plant = (i & 1);
        c.table_x = (s16)rng();
        c.table_y = (s16)rng();
        c.sp2 = rng() & 0xFFFFu;
        c.prb = 0x00150000u + ((rng() % 0xA0000u) & ~3u);
        c.dbb = (rng() & 1 ? 0x00040000u : 0x00100000u) + ((rng() % 0x40000u) & ~3u);
        c.oldlink = addr24(rng());
        c.oldlen = rng() & 0xFFu;
        run_case(&c, 1);
    }
    FT_CHECK(fx_fail == 0);
    FT_CHECK(g_checks > 1000);
    for (i = 0; i < 8; i++) {
        if (getenv("FT_COUNTS") != NULL) {
            fprintf(stderr, "Island_map_marker_draw: arm %u: %u cases\n", i, path_seen[i]);
        }
        FT_CHECK(path_seen[i] > 30);
    }
    for (f = 1; f <= NFLAW; f++) {
        if (getenv("FT_COUNTS") != NULL) {
            fprintf(stderr, "Island_map_marker_draw: flaw %d: caught in %u cases\n", f, flaw_hit[f]);
        }
        /* a flawed model that equals the C on every case would be a control that controls nothing; the ones that are equivalent by construction are named in the header */
        if (flaw_hit[f] == 0) {
            fprintf(stderr, "Island_map_marker_draw: flawed model %d was never told from the C\n", f);
            flawed_missing++;
        }
    }
    FT_CHECK(flawed_missing == 0);
}
