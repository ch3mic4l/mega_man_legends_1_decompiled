/* DATA-OK: test file, not game data (record offsets and synthetic values only). */
/* Equivalence test of the FAKEMATCH `Stg_glow_draw` of the st02 overlay (src/ovl/st02/text_80103D8C.c; the C symbol of the PC build is st02__Stg_glow_draw): the ten glow entries
 * (8 bytes each: u8 on, u8 tile, s16 scale, u8 size, u8 r, g, b) at St02_glow_entries, drawn as POLY_FT4 quads. The expectation comes from the original asm (Stg_glow_draw.s of the matching
 * build's split), read instruction by instruction and written as `model()` over an image of ps1ram + the scratchpad, independent of the C:
 *   if the signed byte at record +0x0D is 0: nothing. Else, per entry i = 0..9 whose `on` byte is not 0:
 *     mx = ((s16 at record +0x1C) - 0xA0) * scale / 100 + 0xA0, my = ((s16 at +0x1E) - 0x78) * scale / 100 + 0x78 (scale the signed halfword at entry +2; division truncating toward zero);
 *     the packet is the 0x28 bytes at the primitive cursor (the word at scratchpad 0x70, advanced by 0x28): length 9, code 0x2E, r g b at +4..+6, X = mx - size, Y = my - size,
 *     x0 = x2 = X, x1 = x3 = X + 2 * size, y0 = y1 = Y, y2 = y3 = Y + 2 * size (halfwords at +8/+0x18, +0x10/+0x20, +0xA/+0x12, +0x1A/+0x22), u = tile << 6,
 *     u0 = u2 = u + 0x40, u1 = u3 = u + 0x7F (bytes at +0xC/+0x1C, +0x14/+0x24), v0 = v1 = 0xC0 (+0xD/+0x15), v2 = v3 = 0xFF (+0x1D/+0x25), clut 0x7F48 at +0xE, tpage 0x3B at +0x16;
 *     then AddPrim(*D_80098934 + 0x78, packet): the packet's link becomes the entry's link, the entry's link the packet's address (24 bits each, the other byte kept).
 * The bytes +0x1E/+0x1F and +0x26/+0x27 of a packet are never written. All of ps1ram and the scratchpad are compared after each call. The cases keep the table, the record, the
 * display buffer and the packet area apart, as the PC compiler assumes ps1ram-derived pointers do not alias the overlay globals it can see.
 * Flawed models run on the same cases and must each be rejected at least once. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

void st02__Stg_glow_draw(StgRec *a);

#define REC 0x00170000u /* the record: +0x0D the gate, +0x1C / +0x1E the centre */
#define TBL 0x0010A628u /* St02_glow_entries */
#define NENT 10u
#define DBPTR 0x00098934u /* D_80098934 */
#define DB 0x00172000u
#define OT2 0x78u
#define PRB 0x00174000u /* the packet area */
#define SPPTR 0x70u
#define PSMASK 0x1FFFFFu
#define PKT 0x28u

enum {
    F_NOGATE, F_ALL, F_FLOOR, F_NODIV, F_CENTX, F_SIZE1, F_TILE5, F_SWAPCT, F_NOCHAIN, F_PLINK, F_ADV24, F_RGB, F_VSWAP, F_SKIP9, F_XYSWAP, F_U3F, F_SCALE8, F_STRIDE4, F_NFLAW
};
static const char *const FLAW_NAME[F_NFLAW] = {
    "drawn without the gate byte", "inactive entries drawn", "division floors", "no division by 100", "x centred on 0x78", "size not doubled", "tile << 5",
    "clut and tpage swapped", "ordering table entry not updated", "packet link not copied", "cursor advanced by 0x24", "red and blue swapped", "v0/v2 swapped",
    "last entry skipped", "record x and y swapped", "u1 = u + 0x3F", "scale taken as a byte", "entry stride 4",
};

static u8 base_ram[PS1_RAM_SIZE], init_ram[PS1_RAM_SIZE], c_ram[PS1_RAM_SIZE], m_ram[PS1_RAM_SIZE], f_ram[PS1_RAM_SIZE], keep_ram[PS1_RAM_SIZE];
static u8 base_scr[PS1_SCRATCH_SIZE], init_scr[PS1_SCRATCH_SIZE], c_scr[PS1_SCRATCH_SIZE], m_scr[PS1_SCRATCH_SIZE], f_scr[PS1_SCRATCH_SIZE], keep_scr[PS1_SCRATCH_SIZE];
static unsigned rejected[F_NFLAW];
static int ncases, ndrawn;
static u32 rs = 0x8010469Cu;

static u32 rng(void) {
    rs ^= rs << 13;
    rs ^= rs >> 17;
    rs ^= rs << 5;
    return rs;
}

static u16 rd16(const u8 *ram, u32 a) {
    u16 v;

    memcpy(&v, ram + (a & PSMASK), 2); /* PS1-layout */
    return v;
}

static u32 rd32(const u8 *ram, u32 a) {
    u32 v;

    memcpy(&v, ram + (a & PSMASK), 4); /* PS1-layout */
    return v;
}

static void wr16(u8 *ram, u32 a, u16 v) {
    memcpy(ram + (a & PSMASK), &v, 2); /* PS1-layout */
}

static void wr32(u8 *ram, u32 a, u32 v) {
    memcpy(ram + (a & PSMASK), &v, 4); /* PS1-layout */
}

static s32 div100(s32 x, int floor_div) {
    if (floor_div && x < 0) {
        return -((-x + 99) / 100);
    }
    return x / 100;
}

/* the asm, over `ram` and `scr`; flaw < 0: the real thing. Returns the number of packets drawn. */
static int model(u8 *ram, u8 *scr, int flaw) {
    u32 e;
    unsigned i;
    int drawn = 0;
    unsigned n = flaw == F_SKIP9 ? NENT - 1 : NENT;

    if (flaw != F_NOGATE && (s8)ram[REC + 0x0D] == 0) {
        return 0;
    }
    for (i = 0; i < n; i++) {
        s32 sc, mx, my, X, Y, size, u;
        u32 cur, P, db, otp, w, tag;
        s32 fx = (s16)rd16(ram, REC + (flaw == F_XYSWAP ? 0x1E : 0x1C));
        s32 fy = (s16)rd16(ram, REC + (flaw == F_XYSWAP ? 0x1C : 0x1E));
        u16 clut = 0x7F48, tpage = 0x3B;
        u8 r, g, b, u1;

        e = TBL + i * (flaw == F_STRIDE4 ? 4u : 8u);
        if (flaw != F_ALL && ram[e] == 0) {
            continue;
        }
        sc = (s16)rd16(ram, e + 2);
        if (flaw == F_SCALE8) {
            sc = ram[e + 2];
        }
        size = ram[e + 4];
        mx = (flaw == F_NODIV ? (fx - 0xA0) * sc : div100((fx - 0xA0) * sc, flaw == F_FLOOR)) + (flaw == F_NODIV ? 0 : 0xA0);
        my = (flaw == F_NODIV ? (fy - 0x78) * sc : div100((fy - 0x78) * sc, flaw == F_FLOOR)) + (flaw == F_NODIV ? 0 : 0x78);
        if (flaw == F_CENTX) {
            mx = div100((fx - 0x78) * sc, 0) + 0x78;
        }
        r = ram[e + 5];
        g = ram[e + 6];
        b = ram[e + 7];
        if (flaw == F_RGB) {
            u8 t = r;

            r = b;
            b = t;
        }
        X = mx - size;
        Y = my - size;
        u = (s32)((u32)ram[e + 1] << (flaw == F_TILE5 ? 5 : 6));
        u1 = (u8)(u + (flaw == F_U3F ? 0x3F : 0x7F));
        if (flaw == F_SWAPCT) {
            clut = 0x3B;
            tpage = 0x7F48;
        }
        cur = rd32(scr, SPPTR);
        wr32(scr, SPPTR, cur + (flaw == F_ADV24 ? 0x24u : PKT));
        P = cur & PSMASK;
        ram[P + 3] = 9;
        ram[P + 7] = 0x2E;
        ram[P + 4] = r;
        ram[P + 5] = g;
        ram[P + 6] = b;
        wr16(ram, P + 0x8, (u16)X);
        wr16(ram, P + 0x18, (u16)X);
        wr16(ram, P + 0x10, (u16)(X + (flaw == F_SIZE1 ? size : size * 2)));
        wr16(ram, P + 0x20, (u16)(X + (flaw == F_SIZE1 ? size : size * 2)));
        wr16(ram, P + 0xA, (u16)Y);
        wr16(ram, P + 0x12, (u16)Y);
        wr16(ram, P + 0x1A, (u16)(Y + (flaw == F_SIZE1 ? size : size * 2)));
        wr16(ram, P + 0x22, (u16)(Y + (flaw == F_SIZE1 ? size : size * 2)));
        ram[P + 0xC] = ram[P + 0x1C] = (u8)(u + 0x40);
        ram[P + 0x14] = ram[P + 0x24] = u1;
        ram[P + 0xD] = ram[P + 0x15] = flaw == F_VSWAP ? 0xFF : 0xC0;
        ram[P + 0x1D] = ram[P + 0x25] = flaw == F_VSWAP ? 0xC0 : 0xFF;
        wr16(ram, P + 0xE, clut);
        wr16(ram, P + 0x16, tpage);
        db = rd32(ram, DBPTR);
        otp = (db & PSMASK) + OT2;
        w = rd32(ram, otp);
        tag = rd32(ram, P);
        wr32(ram, P, (tag & 0xFF000000u) | (flaw == F_PLINK ? (tag & 0xFFFFFFu) : (w & 0xFFFFFFu)));
        if (flaw != F_NOCHAIN) {
            wr32(ram, otp, (w & 0xFF000000u) | (cur & 0xFFFFFFu));
        }
        drawn++;
    }
    return drawn;
}

/* one case: random table, record, cursor and ordering table; `gate` the byte at record +0x0D, `mode` picks the value ranges */
static void setup_case(u8 gate, unsigned mode, unsigned onmask) {
    static const s16 EDGE16[] = {0, 1, -1, 100, -100, 99, 101, 0x7FFF, (s16)0x8000, 0xA0, 0x78, 0x1FF, -0x200, 255, 256};
    unsigned i;
    u32 cur = PRB + (rng() & 0xFCu);

    memcpy(ps1ram, base_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, base_scr, PS1_SCRATCH_SIZE);
    ps1ram[REC + 0x0D] = gate;
    for (i = 0; i < 2; i++) {
        s16 v = (mode & 1) ? EDGE16[rng() % (sizeof EDGE16 / sizeof EDGE16[0])] : (s16)(rng() % 640) - 160;

        wr16(ps1ram, REC + 0x1C + i * 2u, (u16)v);
    }
    for (i = 0; i < NENT; i++) {
        u32 e = TBL + i * 8u;
        s16 sc = (mode & 2) ? EDGE16[rng() % (sizeof EDGE16 / sizeof EDGE16[0])] : (s16)(rng() % 400) - 100;

        ps1ram[e] = (onmask >> i) & 1 ? (u8)(1 + rng() % 255) : 0;
        ps1ram[e + 1] = (mode & 4) ? (u8)(rng() & 3 ? 0xFF : 0) : (u8)rng();
        wr16(ps1ram, e + 2, (u16)sc);
        ps1ram[e + 4] = (mode & 8) ? (u8)(rng() & 1 ? 0xFF : 0) : (u8)(rng() % 64);
    }
    wr32(g_scratch, SPPTR, PS1_KSEG0_BASE | cur);
    wr32(ps1ram, DBPTR, PS1_KSEG0_BASE | DB);
}

static void run_case(void) {
    int f, d;

    memcpy(init_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(init_scr, g_scratch, PS1_SCRATCH_SIZE);

    st02__Stg_glow_draw((StgRec *)(ps1ram + REC));
    memcpy(c_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(c_scr, g_scratch, PS1_SCRATCH_SIZE);

    memcpy(m_ram, init_ram, PS1_RAM_SIZE);
    memcpy(m_scr, init_scr, PS1_SCRATCH_SIZE);
    d = model(m_ram, m_scr, -1);
    FT_CHECK(memcmp(c_ram, m_ram, PS1_RAM_SIZE) == 0);
    FT_CHECK(memcmp(c_scr, m_scr, PS1_SCRATCH_SIZE) == 0);
    ndrawn += d;

    for (f = 0; f < F_NFLAW; f++) {
        memcpy(f_ram, init_ram, PS1_RAM_SIZE);
        memcpy(f_scr, init_scr, PS1_SCRATCH_SIZE);
        model(f_ram, f_scr, f);
        if (memcmp(c_ram, f_ram, PS1_RAM_SIZE) != 0 || memcmp(c_scr, f_scr, PS1_SCRATCH_SIZE) != 0) {
            rejected[f]++;
        }
    }
    memcpy(ps1ram, base_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, base_scr, PS1_SCRATCH_SIZE);
    ncases++;
}

static const u8 GATES[] = {0, 1, 2, 0x7F, 0x80, 0xFF};

static void literal_rows(void) {
    unsigned g, m;

    for (g = 0; g < sizeof GATES; g++) {
        for (m = 0; m < 16; m++) {
            setup_case(GATES[g], m, 0x3FFu);
            run_case();
            setup_case(GATES[g], m, 0x2AAu);
            run_case();
        }
    }
    setup_case(1, 0, 0x001u); /* the first entry alone */
    run_case();
    setup_case(1, 0, 0x200u); /* the last entry alone */
    run_case();
    setup_case(1, 0, 0u); /* no entry on: the cursor must stay */
    run_case();
}

static void sweep(unsigned count) {
    unsigned k;

    for (k = 0; k < count; k++) {
        setup_case(rng() % 5 == 0 ? 0 : (u8)(1 + rng() % 255), rng() & 15, rng() & 0x3FFu);
        run_case();
    }
}

void functest_st02_Stg_glow_draw(void) {
    u32 i;

    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);
    for (i = 0; i < PS1_RAM_SIZE; i += 4) {
        u32 w = rng();

        memcpy(base_ram + i, &w, 4);
    }
    for (i = 0; i < PS1_SCRATCH_SIZE; i += 4) {
        u32 w = rng();

        memcpy(base_scr + i, &w, 4);
    }
    literal_rows();
    sweep(600);
    printf("Stg_glow_draw: %d cases, %d packets; flawed models rejected:", ncases, ndrawn);
    for (i = 0; i < F_NFLAW; i++) {
        printf(" %u", rejected[i]);
    }
    printf("\n");
    for (i = 0; i < F_NFLAW; i++) {
        if (rejected[i] == 0) {
            fprintf(stderr, "Stg_glow_draw: the flawed model \"%s\" was never rejected\n", FLAW_NAME[i]);
        }
        FT_CHECK(rejected[i] > 0);
    }
    memcpy(ps1ram, keep_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, keep_scr, PS1_SCRATCH_SIZE);
}
