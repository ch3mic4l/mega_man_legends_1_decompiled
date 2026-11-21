/* DATA-OK: test fixtures, not game data. The hex literals are record offsets read off the asm and ps1ram offsets of scratch buffers; every value is generated. */
/* Equivalence test of the FUNCTIONAL `Stg_route_check_entry` of the st05 overlay (src/ovl/st05/text_8011A194.c; the C symbol of the PC build is st05__Stg_route_check_entry). The expectation is a model written
 * from the original asm, instruction by instruction. r = the stage record, sub = r + 0xCC (the word at r+0xCC is the address of a table of 8-byte cells):
 *
 *   - flags = byte r+0xDB: when (flags & 0xE0) == 0x40 the function calls Stg_cell_select_next(r) (a recording double here replaces the weakened production function in pc_functest
 *     and checks the argument is the record itself),
 *     clears bit 0x40 of r+0xDB and returns 0;
 *   - else dir = (s16 r+0x56) >> 10 (the low byte is stored at r+0xD8 at once), x = ((s16 r+0x14) >> 9) + 0x40 and z = ((s16 r+0x18) >> 9) + 0x40, with z + 1 for dir 0 and x + 1 for dir 1;
 *   - cell = table + (byte r+0xDA) * 8: x must equal cell[0] and z cell[1], else the result is 0 (nothing more is stored); bit = (cell[2] & 0x10) >> 4;
 *   - r+0xDE = (u16 r+0x14 & 0x1FF) + (u16 r+0x18 & 0x1FF), or 0x200 minus that when dir (as a byte) < 2; r+0xE2 = x - 0x40; r+0xE4 = z - 0x40;
 *   - dir odd: r+0xE4 = z - 0x41 + (((bit + ((dir >> 1) & 1) + 1) & 1) * 2); else r+0xE2 = r+0xE2 - 1 + (((bit + ((dir >> 1) & 1)) & 1) * 2); then r+0xE2 and r+0xE4 are shifted left by 9;
 *   - r+0xD9 = (dir + 3) & 3 when bit, else (dir + 1) & 3; the result is 1.
 *
 * Paths counted: the call path, a miss on x, a miss on z, and the full path for each of the dirs 0..3 with each bit.
 * The st06 copy Stg_route_check_entry and the st08 copy Stg_route_check_entry (same asm, FUNCTIONAL since m7-lastasm3) run the same cases; their Stg_cell_select_next doubles
 * record only while this test runs and call the production function otherwise. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "wraps.h"

#include <stdint.h>
#include <string.h>

s32 st05__Stg_route_check_entry(u8 *);
s32 st06__Stg_route_check_entry(u8 *);
s32 st08__Stg_route_check_entry(u8 *);
void st05__Stg_cell_select_next(StgRec *);
void st06__Stg_cell_select_next(StgRec *);
void st08__Stg_cell_select_next(StgRec *);
void __real_st06__Stg_cell_select_next(StgRec *);
void __real_st08__Stg_cell_select_next(StgRec *);

#define REC 0x001F0000u
#define REC_LEN 0x400u
#define GUARD 0x100u /* bytes around the record, checked unchanged */
#define DB 0x00181000u /* the cell table: 8 bytes a cell, 256 cells */
#define DB_LEN 0x810u

static u32 seed;
static u8 g_rec_at_call[REC_LEN];
static unsigned g_calls;
static StgRec *g_arg_at_call; /* the record argument of the last Stg_cell_select_next call */
static int g_active; /* the st06 and st08 doubles record only while this test runs */

static u32 rnd(void) {
    seed = seed * 1664525u + 1013904223u;
    return seed >> 8;
}

static u32 rd32(const u8 *m, u32 off) {
    u32 v;

    memcpy(&v, m + off, 4);
    return v;
}
static s16 rd16(const u8 *m, u32 off) {
    s16 v;

    memcpy(&v, m + off, 2);
    return v;
}
static void wr32(u8 *m, u32 off, u32 v) { memcpy(m + off, &v, 4); }
static void wr16(u8 *m, u32 off, s32 v) {
    s16 h = (s16)v;

    memcpy(m + off, &h, 2);
}

/* the recording double of Stg_cell_select_next: logs the record argument (checked against the tested record), then a snapshot of the record */
void st05__Stg_cell_select_next(StgRec *r) {
    g_arg_at_call = r;
    g_calls++;
    memcpy(g_rec_at_call, ps1ram + REC, REC_LEN);
}
void st06__Stg_cell_select_next(StgRec *r) {
    if (!g_active) {
        __real_st06__Stg_cell_select_next(r);
        return;
    }
    st05__Stg_cell_select_next(r);
}
void st08__Stg_cell_select_next(StgRec *r) {
    if (!g_active) {
        __real_st08__Stg_cell_select_next(r);
        return;
    }
    st05__Stg_cell_select_next(r);
}

/* x and z of the asm (before the compare), and the direction byte it stores */
static void cells(const u8 *m, s32 *x, s32 *z, u8 *dir) {
    s32 d = (s32)rd16(m, 0x56) >> 10;
    s32 cx = ((s32)rd16(m, 0x14) >> 9) + 0x40;
    s32 cz = ((s32)rd16(m, 0x18) >> 9) + 0x40;

    *dir = (u8)d;
    if (*dir == 0) {
        cz += 1;
    } else if (*dir == 1) {
        cx += 1;
    }
    *x = cx;
    *z = cz;
}

/* the asm over an image m of the record (the cell bytes come from ps1ram); the result is the return value */
static s32 model(u8 *m, unsigned *called) {
    u32 tbl = rd32(m, 0xCC);
    const u8 *cell;
    s32 x, z, sum, bit, dir;
    u8 d;
    s16 f16, f18;

    *called = 0;
    if ((m[0xDB] & 0xE0) == 0x40) { /* PS1-layout: byte image of the record */
        *called = 1;
        m[0xDB] &= 0xBF; /* PS1-layout */
        return 0;
    }
    cells(m, &x, &z, &d);
    m[0xD8] = d; /* PS1-layout */
    cell = ps1ram + (tbl & 0x1FFFFFu) + (u32)m[0xDA] * 8u; /* PS1-layout */
    if ((s16)x != (s16)cell[0]) { /* PS1-layout */
        return 0;
    }
    if ((s16)z != (s16)cell[1]) { /* PS1-layout */
        return 0;
    }
    bit = (cell[2] & 0x10) >> 4; /* PS1-layout */
    sum = ((u16)rd16(m, 0x14) & 0x1FF) + ((u16)rd16(m, 0x18) & 0x1FF);
    wr16(m, 0xDE, sum);
    dir = m[0xD8]; /* PS1-layout */
    if (dir < 2) {
        wr16(m, 0xDE, 0x200 - sum);
    }
    wr16(m, 0xE2, x - 0x40);
    wr16(m, 0xE4, z - 0x40);
    if (dir & 1) {
        wr16(m, 0xE4, z - 0x41 + (((bit + ((dir >> 1) & 1) + 1) & 1) * 2));
    } else {
        wr16(m, 0xE2, (u16)rd16(m, 0xE2) - 1 + (((bit + ((dir >> 1) & 1)) & 1) * 2));
    }
    f16 = (s16)((u16)rd16(m, 0xE2) << 9);
    f18 = (s16)((u16)rd16(m, 0xE4) << 9);
    wr16(m, 0xE2, f16);
    wr16(m, 0xE4, f18);
    m[0xD9] = (u8)(bit ? (dir + 3) & 3 : (dir + 1) & 3); /* PS1-layout */
    return 1;
}

static void run(s32 (*fn)(u8 *)) {
    static u8 ram_save[PS1_RAM_SIZE];
    static u8 guard_save[REC_LEN + 2 * GUARD];
    u32 hits[16]; /* 0: call, 1: miss on x, 2: miss on z, 3 + dir * 2 + bit: full path */
    u32 c, i;

    for (i = 0; i < 16; i++) {
        hits[i] = 0;
    }
    memcpy(ram_save, ps1ram, PS1_RAM_SIZE);
    seed = 4242;
    for (c = 0; c < 40000; c++) {
        u8 want[REC_LEN], got[REC_LEN], init[REC_LEN];
        u32 kseg = (c & 1) ? PS1_KSEG1_BASE : PS1_KSEG0_BASE;
        u32 arm = rnd() % 6;
        unsigned want_called;
        s32 want_ret, got_ret, x, z;
        u8 d, idx;

        for (i = 0; i < DB_LEN; i++) {
            ps1ram[DB + i] = (u8)rnd();
        }
        for (i = 0; i < REC_LEN + 2 * GUARD; i++) {
            ps1ram[REC - GUARD + i] = (u8)rnd();
        }
        wr32(ps1ram + REC, 0xCC, kseg + DB);
        /* arm 0: the call path; else a direction 0..3 mostly (the angle word 0..0xFFF), sometimes any word */
        if (arm == 0) {
            ps1ram[REC + 0xDB] = (u8)((rnd() & 0x1F) | 0x40);
        } else {
            u8 f = (u8)rnd();

            if ((f & 0xE0) == 0x40) {
                f ^= 0x20;
            }
            ps1ram[REC + 0xDB] = f;
        }
        wr16(ps1ram + REC, 0x56, rnd() % 8 == 0 ? (s32)rnd() : (s32)(rnd() % 0x1000));
        cells(ps1ram + REC, &x, &z, &d);
        idx = ps1ram[REC + 0xDA];
        /* the cell: matching both (arm 1..3), a miss on x (4), a miss on z (5) */
        if (arm == 1 || arm == 2 || arm == 3 || arm == 4 || arm == 5) {
            ps1ram[DB + (u32)idx * 8u] = (u8)(arm == 4 ? x + 1 + (s32)(rnd() % 3) : x);
            ps1ram[DB + (u32)idx * 8u + 1] = (u8)(arm == 5 ? z + 1 + (s32)(rnd() % 3) : z);
        }
        memcpy(init, ps1ram + REC, REC_LEN);
        memcpy(guard_save, ps1ram + REC - GUARD, sizeof(guard_save));
        memcpy(want, ps1ram + REC, REC_LEN);
        want_ret = model(want, &want_called);
        g_calls = 0;
        g_arg_at_call = NULL;
        got_ret = fn(ps1ram + REC);
        memcpy(got, ps1ram + REC, REC_LEN);
        FT_CHECK(got_ret == want_ret);
        FT_CHECK(g_calls == want_called);
        if (want_called) {
            FT_CHECK(g_arg_at_call == (StgRec *)(ps1ram + REC)); /* the asm passes the record itself in a0 */
            FT_CHECK(memcmp(g_rec_at_call, init, REC_LEN) == 0);
        }
        FT_CHECK(memcmp(got, want, REC_LEN) == 0);
        FT_CHECK(memcmp(ps1ram + REC - GUARD, guard_save, GUARD) == 0);
        FT_CHECK(memcmp(ps1ram + REC + REC_LEN, guard_save + GUARD + REC_LEN, GUARD) == 0);
        if (want_called) {
            hits[0]++;
        } else if (!want_ret) {
            /* a miss on x writes only the direction byte; on z too (x matched): told apart by the cell */
            hits[arm == 4 ? 1 : 2]++;
        } else {
            hits[3 + (u32)(got[0xD8] & 3) * 2 + (u32)((ps1ram[DB + (u32)idx * 8u + 2u] & 0x10) != 0)]++;
        }
    }
    for (i = 0; i < 11; i++) {
        FT_CHECK(hits[i] > 200);
    }
    memcpy(ps1ram, ram_save, PS1_RAM_SIZE);
}

void functest_st05_Stg_route_check_entry(void) { run(st05__Stg_route_check_entry); }
void functest_st06_Stg_route_check_entry(void) {
    g_active = 1;
    run(st06__Stg_route_check_entry);
    g_active = 0;
}
void functest_st08_Stg_route_check_entry(void) {
    g_active = 1;
    run(st08__Stg_route_check_entry);
    g_active = 0;
}
