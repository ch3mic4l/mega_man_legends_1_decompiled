/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the fixture, derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `Stg_scroll_sprite_list` of the st1e overlay (src/ovl/st1e/sprite_scroll_textures.c; the C symbol of the PC build is st1e__Stg_scroll_sprite_list): the asm (512 bytes), step by step:
 *   - frame word f28 (s32), row s16 at 0x2C, h u16 at 0x2E; y = 0x102 - f28 % 18. Row >= 0: loop { stop when (s16)y < -17; y2 = y - (s16)h * 18;
 *     Stg_draw_scroll_sprite(0, list[row][0], (s16)y2), (1, list[row][1], ..), (2, list[row][2], ..); the next h = list[row-1][3] (the asm loads it at row 0 too: a dead read);
 *     row--; y = y2 - 18; stop when row < 0 }.
 *   - f28 += 1; at a multiple of 18: list[row][3] == 0: row += 1, h = 0; else h += 1 and, when (s16)h == list[row][3] + 1, row += 1, h = 0.
 *   - row >= 0xA5: byte 8 = 2.
 * The callee Stg_draw_scroll_sprite (sprite idx of the table St1e_scroll_sprite_data, 4 bytes an entry; idx 0 draws nothing) is modelled by its stores: the primitive (POLY_FT4, 40 bytes) at the scratchpad pointer 0x70, which advances by 40,
 * and its link into the ordering table word at the display buffer D_80098934[0] + 0x78.
 *
 * Expectations. (1) `lits`: literal rows written by hand (frame, row, h). (2) `model()`: the asm on a copy of ps1ram and the scratchpad; the whole of both from the C's run must equal the model's. Model-only controls
 * (each must differ from the asm model on at least three cases): modulus 17, the stop at -16, the byte 8 threshold 0xA4, h * 17, h not reset, the frame not stored, mode 0 and 1 swapped, the next h from list[row],
 * the third sprite dropped, row 0 not drawn, the sprites drawn at y not y2, the h compare without the +1, the advance at remainder 1, byte 8 = 3. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ovl/stgrec.h"
void st1e__Stg_scroll_sprite_list(StgRec *obj);

#define O_ARG 0x001F0000u   /* the record passed in */
#define O_DB 0x001F4000u    /* the display buffer: the ordering-table word at +0x78 */
#define O_PRIM 0x001F8000u  /* the primitive area, 32 KB */
#define O_SPR 0x00105330u   /* St1e_scroll_sprite_data: 195 sprites of 4 bytes */
#define O_LIST 0x0010563Cu  /* then the list: 168 rows of 4 bytes */
#define O_DBPTR 0x00098934u /* D_80098934[0] */
#define NROW 168

static u8 keep_ram[PS1_RAM_SIZE], pat_ram[PS1_RAM_SIZE], model_ram[PS1_RAM_SIZE], asm_ram[PS1_RAM_SIZE];
static u8 keep_scr[PS1_SCRATCH_SIZE], model_scr[PS1_SCRATCH_SIZE], asm_scr[PS1_SCRATCH_SIZE];

static void w16(u8 *ram, u32 o, u16 v) {
    ram[o] = (u8)v;
    ram[o + 1] = (u8)(v >> 8);
}

static void w32(u8 *ram, u32 o, u32 v) {
    w16(ram, o, (u16)v);
    w16(ram, o + 2, (u16)(v >> 16));
}

static u16 r16(const u8 *ram, u32 o) {
    return (u16)((u32)ram[o] | (u32)ram[o + 1] << 8);
}

static u32 r32(const u8 *ram, u32 o) {
    return (u32)ram[o] | (u32)ram[o + 1] << 8 | (u32)ram[o + 2] << 16 | (u32)ram[o + 3] << 24;
}

/* Stg_draw_scroll_sprite on the model: sprite idx of the table drawn at row y */
static void sprite(u8 *ram, u8 *scr, unsigned mode, u8 idx, s16 y) {
    u32 cur, p, db, ot, tag;
    const u8 *s;
    int u0, v0, u1, x0, x1;

    if (idx == 0)
        return;
    cur = r32(scr, 0x70);
    w32(scr, 0x70, cur + 40);
    p = cur & 0x1FFFFFu;
    /* PS1-layout: sprite bytes u0 (0), v0 (1), u1 (2), tpage (3) */
    s = ram + O_SPR + 4u * idx;
    u0 = s[0];
    v0 = s[1];
    u1 = s[2];
    w32(ram, p, 0x09000000u);
    w32(ram, p + 4, 0x2C808080u);
    w16(ram, p + 14, 0x7C00);
    w16(ram, p + 22, s[3]);
    ram[p + 12] = (u8)u0;
    ram[p + 13] = (u8)v0;
    ram[p + 20] = (u8)u1;
    ram[p + 21] = (u8)v0;
    ram[p + 28] = (u8)u0;
    ram[p + 29] = (u8)(v0 + 0xF);
    ram[p + 36] = (u8)u1;
    ram[p + 37] = (u8)(v0 + 0xF);
    if (mode == 0) {
        x0 = 0x90 - (u1 - u0);
        x1 = 0x90;
    } else if (mode == 1) {
        x0 = 0x20;
        x1 = 0x11F;
    } else {
        x0 = 0xB0;
        x1 = 0x12F;
    }
    w16(ram, p + 8, (u16)x0);
    w16(ram, p + 10, (u16)y);
    w16(ram, p + 16, (u16)x1);
    w16(ram, p + 18, (u16)y);
    w16(ram, p + 24, (u16)x0);
    w16(ram, p + 26, (u16)(y + 0x10));
    w16(ram, p + 32, (u16)x1);
    w16(ram, p + 34, (u16)(y + 0x10));
    db = r32(ram, O_DBPTR) & 0x1FFFFFu;
    ot = r32(ram, db + 0x78);
    tag = r32(ram, p);
    w32(ram, p, (tag >> 24 << 24) | (ot & ((1u << 24) - 1)));
    w32(ram, db + 0x78, (ot >> 24 << 24) | (cur & ((1u << 24) - 1)));
}

/* the asm on a ram and scratchpad copy; flaw 0 is the asm, 1.. the model-only controls */
static void model(u8 *ram, u8 *scr, unsigned flaw) {
    s32 frame = (s32)r32(ram, O_ARG + 0x28);
    int row = (s16)r16(ram, O_ARG + 0x2C);
    u16 h = r16(ram, O_ARG + 0x2E);
    s32 y = 0x102 - frame % (flaw == 1 ? 17 : 18);
    int r = row;
    int t;

    if (flaw == 11 ? row > 0 : row >= 0) {
        for (;;) {
            s32 y2;
            s16 ys;

            if ((s16)y < (flaw == 2 ? -16 : -17))
                break;
            y2 = y - (s16)h * (flaw == 4 ? 17 : 18);
            ys = (s16)(flaw == 12 ? y : y2);
            sprite(ram, scr, flaw == 8 ? 1 : 0, ram[O_LIST + 4 * r], ys);
            sprite(ram, scr, flaw == 8 ? 0 : 1, ram[O_LIST + 4 * r + 1], ys);
            if (flaw != 10)
                sprite(ram, scr, 2, ram[O_LIST + 4 * r + 2], ys);
            if (r > 0)
                h = ram[O_LIST + 4 * (flaw == 9 ? r : r - 1) + 3];
            r--;
            y = y2 - 18;
            if (r < 0)
                break;
        }
    }
    if (flaw != 7)
        w32(ram, O_ARG + 0x28, (u32)(frame + 1));
    if ((frame + 1) % 18 == (flaw == 6 ? 1 : 0)) {
        row = (s16)r16(ram, O_ARG + 0x2C);
        h = r16(ram, O_ARG + 0x2E);
        t = ram[O_LIST + 4 * row + 3];
        if (t == 0) {
            w16(ram, O_ARG + 0x2C, (u16)(row + 1));
            if (flaw != 5)
                w16(ram, O_ARG + 0x2E, 0);
        } else {
            h = (u16)(h + 1);
            w16(ram, O_ARG + 0x2E, h);
            if ((s16)h == (flaw == 14 ? t : t + 1)) {
                w16(ram, O_ARG + 0x2C, (u16)(row + 1));
                if (flaw != 5)
                    w16(ram, O_ARG + 0x2E, 0);
            }
        }
    }
    if ((s16)r16(ram, O_ARG + 0x2C) >= (flaw == 3 ? 0xA4 : 0xA5))
        ram[O_ARG + 8] = flaw == 13 ? 3 : 2;
}

#define NFLAW 14

typedef struct {
    s32 frame;
    int row;
    u16 h;
} Lit;

/* written by hand */
static const Lit lits[] = {
    {17, 0, 0},      {5, 15, 0},       {35, 0xA4, 0}, {0, 0xA5, 0},   {0, 0xA7, 3},   {0, -1, 0},   {0, -2, 5},    {100, 3, 0x8000},
    {100, 3, 0xFFFF}, {-18, 40, 2},    {-1, 0xA6, 1}, {53, 0xA7, 0},  {0, 0, 0},      {1, 1, 0xFFFF}, {89, 0x80, 2},
};

static int sf_run(const char *what, s32 frame, int row, u16 h, unsigned seen[NFLAW + 1]) {
    int ok = 1;
    unsigned f;

    memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
    memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE);
    w32(ps1ram, O_ARG + 0x28, (u32)frame);
    w16(ps1ram, O_ARG + 0x2C, (u16)row);
    w16(ps1ram, O_ARG + 0x2E, h);
    ps1ram[O_ARG + 8] = 1;
    w32(ps1ram, O_DBPTR, PS1_KSEG0_BASE | O_DB);
    w32(g_scratch, 0x70, PS1_KSEG0_BASE | O_PRIM);
    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);
    memcpy(model_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(model_scr, g_scratch, PS1_SCRATCH_SIZE);
    model(model_ram, model_scr, 0);
    st1e__Stg_scroll_sprite_list((StgRec *)(ps1ram + O_ARG));
    if (memcmp(model_ram, ps1ram, PS1_RAM_SIZE) != 0) {
        u32 k;

        for (k = 0; k < PS1_RAM_SIZE; k++)
            if (model_ram[k] != ps1ram[k]) {
                fprintf(stderr, "st1e Stg_scroll_sprite_list(%s) frame %d row %d h %u: ram[%06X] got %02X, model %02X\n", what, frame, row, h, k, ps1ram[k],
                        model_ram[k]);
                break;
            }
        ok = 0;
    }
    if (memcmp(model_scr, g_scratch, PS1_SCRATCH_SIZE) != 0) {
        fprintf(stderr, "st1e Stg_scroll_sprite_list(%s): the scratchpad differs from the model\n", what);
        ok = 0;
    }
    if (seen) {
        memcpy(asm_ram, keep_ram, PS1_RAM_SIZE);
        memcpy(asm_scr, keep_scr, PS1_SCRATCH_SIZE);
        model(asm_ram, asm_scr, 0);
        for (f = 1; f <= NFLAW; f++) {
            memcpy(model_ram, keep_ram, PS1_RAM_SIZE);
            memcpy(model_scr, keep_scr, PS1_SCRATCH_SIZE);
            model(model_ram, model_scr, f);
            if (memcmp(asm_ram, model_ram, PS1_RAM_SIZE) != 0 || memcmp(asm_scr, model_scr, PS1_SCRATCH_SIZE) != 0)
                seen[f]++;
        }
    }
    return ok;
}

void functest_st1e_Stg_scroll_sprite_list(void) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    u8 old_scr[PS1_SCRATCH_SIZE];
    unsigned i, f, seen[NFLAW + 1] = {0};
    u32 k, s = 0x51C3A9E5u;

    FT_CHECK(old_ram != NULL);
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(old_scr, g_scratch, PS1_SCRATCH_SIZE);
#define NEXT() (s = s * 1664525u + 1013904223u, s >> 8)
    for (k = 0; k < PS1_RAM_SIZE; k++)
        pat_ram[k] = (u8)NEXT();
    /* Literal cases use the same valid sprite index range as the random cases. */
    for (k = 0; k < NROW; k++) {
        unsigned c;

        for (c = 0; c < 3; c++)
            pat_ram[O_LIST + 4 * k + c] %= 195;
        pat_ram[O_LIST + 4 * k + 3] %= 5;
    }
    for (i = 0; i < sizeof lits / sizeof lits[0]; i++) {
        char name[32];

        snprintf(name, sizeof name, "row %u", i);
        FT_CHECK(sf_run(name, lits[i].frame, lits[i].row, lits[i].h, NULL));
    }
    for (i = 0; i < 600; i++) {
        char name[32];
        s32 frame;
        int row;
        u16 h;
        u32 t, v;

        /* a fresh list: sprite indexes below 195 (0 draws nothing) and small line counts */
        for (k = 0; k < NROW; k++) {
            unsigned c;

            for (c = 0; c < 3; c++) {
                t = NEXT() % 5u;
                v = NEXT() % 195u;
                pat_ram[O_LIST + 4 * k + c] = (u8)(t == 0 ? 0 : v);
            }
            t = NEXT() % 4u;
            pat_ram[O_LIST + 4 * k + 3] = (u8)t;
        }
        t = NEXT() % 3u;
        v = NEXT() % 400u;
        if (t == 0) {
            frame = (s32)(18u * v + 17u);
        } else {
            t = NEXT() % 4000u;
            frame = (s32)t - 500;
        }
        t = NEXT() % 8u;
        v = NEXT() % 0xA8u;
        if (t == 0) {
            row = 0;
        } else if (t == 1) {
            row = 0xA3 + (int)(v % 5u);
        } else if (t == 2) {
            row = (int)(v % 4u);
        } else {
            row = (int)v;
        }
        t = NEXT() % 5u;
        v = NEXT();
        if (t == 0)
            h = 0;
        else if (t == 1 || t == 2)
            h = (u16)(v % 5u);
        else if (t == 3)
            h = (u16)(v % 8u);
        else
            h = (u16)v;
        snprintf(name, sizeof name, "random %u", i);
        FT_CHECK(sf_run(name, frame, row, h, seen));
    }
#undef NEXT
    for (f = 1; f <= NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "st1e Stg_scroll_sprite_list: the model-only control %u differs from the asm on %u cases\n", f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, old_scr, PS1_SCRATCH_SIZE);
    free(old_ram);
}
