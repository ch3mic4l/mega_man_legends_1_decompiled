/* DATA-OK: synthetic cursor records, indices and low-RAM bytes; no game data.
 * st13 Stg_script_cursors_advance advances the byte-string cursor pair St13_script_cursor_pair (f4 = St13_script_cursor1_script, f8 = St13_script_cursor2_script, positions fE / f11) every
 * frame of the area-2 console's message. The cursors are 0 until Stg_script_cursor1_select / Stg_script_cursor2_select load them, so the PS1 reads low
 * RAM (KUSEG 0) there; PS1_P made that a NULL read on the PC (SIGSEGV at the console with all three keys, m7-pcplay37). Each case
 * runs the function on 0 cursors (both low-RAM images: zeros and bytes with the 0x7E / 0x7F codes) and on a real string, against a
 * model of the original: the positions, the four bytes read, the player's f168/f169, and the rest of RAM unchanged. */
#include "functest.h"
#include "runtime.h"
#include <string.h>

void st13__Stg_script_cursors_advance(void);

#define CUR 0x118D34u    /* St13_script_cursor_pair & 0x1FFFFF */
#define PL 0x0B51B0u     /* Player_work */
#define STR 0x170000u    /* a byte string for the non-zero cursor cases */
static u8 saved[PS1_RAM_SIZE], expected[PS1_RAM_SIZE];
static u8 saved_scr[PS1_SCRATCH_SIZE], case_scr[PS1_SCRATCH_SIZE];

static void put32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static u32 get32(const u8 *p) { u32 v; memcpy(&v, p, 4); return v; }

/* the original's step of one cursor: the s8 after the position decides (0x7E stays, 0x7F to 0, else +1) */
static s8 step(const u8 *base, s8 pos) {
    s8 c = (s8)base[pos + 1];
    if (c == 0x7E) return pos;
    return c == 0x7F ? 0 : (s8)(pos + 1);
}

static const u8 *host(const u8 *img, u32 a) { return a == 0 ? img : img + (a & 0x1FFFFF); }

static void run(const u8 *low, unsigned nlow, u32 a4, u32 a8, s8 p4, s8 p8) {
    unsigned i;
    s8 n4, n8;

    for (i = 0; i < sizeof expected; i++) expected[i] = (u8)(i * 29 + 5);
    memcpy(expected, low, nlow);
    for (i = 0; i < 16; i++) expected[STR + i] = (u8)(i == 3 ? 0x7E : i == 6 ? 0x7F : 0x40 + i);
    memset(expected + CUR, 0, 0x14);
    put32(expected + CUR + 4, a4);
    put32(expected + CUR + 8, a8);
    expected[CUR + 0xE] = (u8)p4;
    expected[CUR + 0x11] = (u8)p8;
    memcpy(ps1ram, expected, sizeof expected);

    n4 = step(host(expected, a4), p4);
    expected[CUR + 0xE] = (u8)n4;
    expected[CUR + 0xC] = expected[CUR + 0xD] = host(expected, a4)[n4];
    n8 = step(host(expected, a8), p8);
    expected[CUR + 0x11] = (u8)n8;
    expected[CUR + 0xF] = expected[CUR + 0x10] = host(expected, a8)[n8];
    expected[PL + 0x168] = expected[CUR + 0xC];
    expected[PL + 0x169] = expected[CUR + 0xF];

    memcpy(case_scr, g_scratch, sizeof case_scr);
    st13__Stg_script_cursors_advance();
    FT_CHECK(memcmp(case_scr, g_scratch, sizeof case_scr) == 0);
    FT_CHECK(get32(ps1ram + CUR + 4) == a4 && get32(ps1ram + CUR + 8) == a8);
    FT_CHECK(memcmp(ps1ram, expected, sizeof expected) == 0);
}

void functest_st13_cursor_low(void) {
    static const u8 zeros[8] = {0};
    static const u8 codes[8] = {0x11, 0x7E, 0x22, 0x7F, 0x33, 0x44, 0x55, 0x66};
    static const s8 pos[] = {0, 1, 2, 3, 5};
    unsigned a, b;

    memcpy(saved, ps1ram, sizeof saved);
    memcpy(saved_scr, g_scratch, sizeof saved_scr);
    for (a = 0; a < 5; a++) for (b = 0; b < 5; b++) {
        run(zeros, sizeof zeros, 0, 0, pos[a], pos[b]);                                   /* both cursors 0, low RAM zero */
        run(codes, sizeof codes, 0, 0, pos[a], pos[b]);                                   /* both 0, low RAM with the codes */
        run(codes, sizeof codes, PS1_KSEG0_BASE + STR, 0, pos[a], pos[b]);                /* a loaded first cursor, the second 0 */
        run(codes, sizeof codes, 0, PS1_KSEG0_BASE + STR, pos[a], pos[b]);                /* the reverse */
        run(zeros, sizeof zeros, PS1_KSEG0_BASE + STR, PS1_KSEG0_BASE + STR, pos[a], pos[b]);   /* both loaded */
    }
    memcpy(ps1ram, saved, sizeof saved);
    memcpy(g_scratch, saved_scr, sizeof saved_scr);
    FT_CHECK(memcmp(ps1ram, saved, sizeof saved) == 0);
    FT_CHECK(memcmp(g_scratch, saved_scr, sizeof saved_scr) == 0);
}
