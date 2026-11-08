/* DATA-OK: synthetic fixtures and assembly-derived offsets, no game data.
 * Equivalence test of the FUNCTIONAL `func_8005D39C` (src/main/game_800485E4.c), modelled on the asm (func_8005D39C.s), loads and stores in order:
 * lh rec +4 offx, +6 offy, +8 tw, +0xA th; size & 0xFFFF != 0: w = size & 0xFF, h = (size & 0xFFFF) >> 8, else w = tw, h = th; lbu u = +0xC; p = scratch word
 * 0x70; lbu v = +0xD; scratch 0x70 = p + 0x28; p+0 = 0x09000000, read back; p+4 = (extra & 0xFFFFFF) | 0x2C000000; p+0xC = rec word +0xC (read after those
 * stores); lhu page = rec +0x12 (after the +0xC store); y0 = y + offy at +0xA, +0x12, y0 + h at +0x1A, +0x22; v at +0x15; x0 = x + offx at +8, +0x18;
 * u + tw at +0x14, +0x24, u at +0x1C, v + th at +0x1D, +0x25; then the word D_80098934 (db); then x0 + w at +0x10, +0x20, page at +0x16; the tag becomes
 * its read-back high byte with db +0x78's link; db +0x78, read again, gets p's 24-bit address under its own high byte.
 * Scenes: all apart; the record over the primitive (the late reads of +0xC and +0x12); D_80098934 inside the primitive at +0x10, +0x14, +0x20 (read
 * between the stores); db +0x78 on each primitive word. Whole RAM and scratchpad must agree with the model. Hand mutant: `v + th` -> `v + tw` (fails). */
#include "functest.h"
#include "runtime.h"
#include "ps1ptr.h"
#include "memmap.h"
#include <string.h>

void func_8005D39C(u8 *rec, s32 x, s32 y, u32 size, u32 extra);

#define DBPTR 0x00098934u /* D_80098934 */
#define LINK24 ((1u << 24) - 1) /* the 24-bit address of a primitive link word; its complement is the tag byte */

static u8 saved[PS1_RAM_SIZE], initial[PS1_RAM_SIZE], expected[PS1_RAM_SIZE];
static u8 saved_scr[PS1_SCRATCH_SIZE], expected_scr[PS1_SCRATCH_SIZE];
static u32 rng_state = 0x3d5e9a17u;

static u32 rng(void) {
    rng_state ^= rng_state << 13; rng_state ^= rng_state >> 17; rng_state ^= rng_state << 5;
    return rng_state;
}
static u32 get16(const u8 *p) { return (u32)p[0] | (u32)p[1] << 8; } /* PS1-layout: little-endian halfword. */
static void put16(u8 *p, u32 v) { p[0] = v; p[1] = v >> 8; }          /* PS1-layout: little-endian halfword. */
static u32 get32(const u8 *p) { return get16(p) | get16(p + 2) << 16; } /* PS1-layout: little-endian word. */
static void put32(u8 *p, u32 v) { put16(p, v); put16(p + 2, v >> 16); } /* PS1-layout: little-endian word. */
static s32 sh16(u32 v) { return (s16)v; }

static void model(u8 *m, u8 *scr, u32 rec, s32 x, s32 y, u32 size, u32 extra) {
    s32 offx = sh16(get16(m + rec + 4)), offy = sh16(get16(m + rec + 6));
    s32 tw = sh16(get16(m + rec + 8)), th = sh16(get16(m + rec + 0xa));
    s32 w, h, x0, y0;
    u32 u, v, pa, p, a3, page, dba, db;
    if ((size & 0xffff) != 0) { w = size & 0xff; h = (size & 0xffff) >> 8; }
    else { w = tw; h = th; }
    u = m[rec + 0xc];
    pa = get32(scr + 0x70); p = pa & 0x1fffffu; /* PS1-layout: scratch word 0x70 (primitive pointer). */
    v = m[rec + 0xd];
    put32(scr + 0x70, pa + 0x28); /* PS1-layout: scratch word 0x70 (primitive pointer). */
    put32(m + p, 0x09000000u); a3 = get32(m + p);
    put32(m + p + 4, (extra & LINK24) | 0x2c000000u);
    put32(m + p + 0xc, get32(m + rec + 0xc));
    page = get16(m + rec + 0x12);
    x0 = x + offx; y0 = y + offy;
    put16(m + p + 0xa, y0); put16(m + p + 0x12, y0);
    put16(m + p + 0x1a, y0 + h); put16(m + p + 0x22, y0 + h);
    m[p + 0x15] = v;
    put16(m + p + 8, x0); put16(m + p + 0x18, x0);
    m[p + 0x14] = u + tw; m[p + 0x1c] = u; m[p + 0x1d] = v + th; m[p + 0x24] = u + tw; m[p + 0x25] = v + th;
    dba = get32(m + DBPTR);
    put16(m + p + 0x10, x0 + w); put16(m + p + 0x20, x0 + w); put16(m + p + 0x16, page);
    db = dba & 0x1fffffu;
    put32(m + p, (a3 & ~LINK24) | (get32(m + db + 0x78) & LINK24));
    put32(m + db + 0x78, (get32(m + db + 0x78) & ~LINK24) | (pa & LINK24));
}

void functest_func_8005D39C(void) {
    static const u32 sizes[] = {0, 0x10000, 0xabcd0000u, 0xff, 0xff00, 0xffff, 0x1234, 0x0100};
    unsigned n, i;
    memcpy(saved, ps1ram, sizeof(saved)); memcpy(saved_scr, g_scratch, sizeof(saved_scr));
    for (i = 0; i < sizeof(initial); i++) initial[i] = (u8)rng();
    for (n = 0; n < 4000; n++) {
        unsigned mode = n % 4, sub = (n / 4) % 10;
        u32 rec = 0x140000u + (rng() & 0xfffc), p = 0x120000u + (rng() & 0xfffc), db = 0x100000u + (rng() & 0xfffc);
        u32 size = (n / 40) % 9 < 8 ? sizes[(n / 40) % 9] : rng(), extra = rng() | 0x01000000u;
        s32 x = (s32)rng() >> (rng() & 31), y = (s32)rng() >> (rng() & 31), offy, h;
        memcpy(ps1ram, initial, sizeof(initial));
        memset(g_scratch, 0x5c ^ (u8)n, PS1_SCRATCH_SIZE);
        switch (mode) {
        case 1: rec = p + 4 * (sub + 7) - 0x2c; break; /* rec = p - 0x10 .. p + 0x14 (4-byte steps over the primitive) */
        case 2: p = DBPTR - 4 * (sub % 3 == 0 ? 4 : sub % 3 == 1 ? 5 : 8); break; /* D_80098934 at p + 0x10 / 0x14 / 0x20 */
        case 3: db = p + 4 * sub - 0x78; break; /* db + 0x78 on the primitive's word sub */
        default: break;
        }
        put32(g_scratch + 0x70, PS1_KSEG0_BASE | p);
        if (mode != 2) put32(ps1ram + DBPTR, PS1_KSEG0_BASE | db);
        else {
            /* the word read between the stores must be a RAM address whichever half is late: high halves 0x8010..0x801D */
            offy = sh16(get16(ps1ram + rec + 6));
            h = (size & 0xffff) != 0 ? (s32)((size & 0xffff) >> 8) : sh16(get16(ps1ram + rec + 0xa));
            put16(ps1ram + rec + 0x12, 0x8010 + rng() % 14);
            switch (sub % 3) {
            case 0: y = 0x8010 + rng() % 14 - offy + (s32)(rng() & 0xff0000); put16(ps1ram + p + 0x10, rng() & 0xfffc); break;
            case 1: put16(ps1ram + p + 0x16, 0x8010 + rng() % 14); ps1ram[rec + 0xc] = (u8)((rng() & 0xfc) - get16(ps1ram + rec + 8)); break;
            default: y = 0x8010 + rng() % 14 - offy - h; put16(ps1ram + p + 0x20, rng() & 0xfffc); break;
            }
        }
        memcpy(expected, ps1ram, sizeof(expected)); memcpy(expected_scr, g_scratch, sizeof(expected_scr));
        model(expected, expected_scr, rec, x, y, size, extra);
        func_8005D39C(ps1ram + rec, x, y, size, extra);
        FT_CHECK(memcmp(ps1ram, expected, sizeof(expected)) == 0);
        FT_CHECK(memcmp(g_scratch, expected_scr, sizeof(expected_scr)) == 0);
    }
    memcpy(ps1ram, saved, sizeof(saved)); memcpy(g_scratch, saved_scr, sizeof(saved_scr));
}
