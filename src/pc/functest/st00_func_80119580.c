/* DATA-OK: synthetic fixtures and assembly-derived offsets, no game data.
 * Equivalence test of st00's FUNCTIONAL `func_80119580` (src/ovl/st00/text_80118B1C.c; PC symbol st00__func_80119580), modelled on the asm (func_80119580.s):
 * idx = record byte +3 * 4; slot = lhu D_8011CF38[idx], flag = lhu D_8011CF3A[idx] (the whole halfword). flag != 0: for i = 0..15, every iteration loads
 * lb +0xD (t), lw +0x14, lw +0x18, the halfwords prev[i] and cur[i], lb +0xC (d); per 5-bit channel c = prev_c + (cur_c - prev_c) * t / d (div, towards
 * zero); sh to D_800AD168 + (slot + i) * 2 of r | (g << 5 | 0xFFFF8000) | b << 10. flag == 0: if lb +0xD is 0, func_800176DC(word +0x14,
 * D_800AD168 + slot * 2, 1) (runs for real: memmove of one 32-byte block, its own test); else nothing. Destinations over the colour arrays and over the
 * record's +0xC..+0x13 (from a deterministic write of a prev == cur colour, so the new divisor is nonzero) make every per-iteration reload show.
 * The copy path's source and destination are word-aligned: func_800176DC moves words with lw/sw, which raise an address error on the PS1
 * when misaligned, so the game never passes such pointers (flag == 0 rounds the arrays down to a word and the slot down to an even index).
 * The whole RAM must agree with the model. Hand mutant: `~0x7FFF` -> `~0xFFFF` (bit 15 lost; fails). */
#include "functest.h"
#include "runtime.h"
#include "ps1ptr.h"
#include "memmap.h"
#include "ovl/stganim.h"
#include <string.h>

void st00__func_80119580(StgAnim *anim);

#define IMG 0x000ad168u   /* D_800AD168: the image-word table */
#define TABLE 0x0011cf38u /* D_8011CF38 (slot) / D_8011CF3A (flag), 4 bytes per script */
#define REC 0x000b0000u   /* the record: inside the reach of a u16 slot, so destinations can cover it */
#define PREV 0x000b8000u  /* colour arrays, also inside that reach */
#define CUR 0x000bc000u
#define FREE 0x000c0000u  /* destinations clear of the record and the arrays: FREE .. IMG + 0x20000 */

static u8 saved[PS1_RAM_SIZE], initial[PS1_RAM_SIZE], expected[PS1_RAM_SIZE];
static u32 rng_state = 0x5f3a91c7u;

static u32 rng(void) {
    rng_state ^= rng_state << 13; rng_state ^= rng_state >> 17; rng_state ^= rng_state << 5;
    return rng_state;
}
static u32 get16(const u8 *p) { return (u32)p[0] | (u32)p[1] << 8; } /* PS1-layout: little-endian halfword. */
static void put16(u8 *p, u32 v) { p[0] = v; p[1] = v >> 8; }          /* PS1-layout: little-endian halfword. */
static u32 get32(const u8 *p) { return get16(p) | get16(p + 2) << 16; } /* PS1-layout: little-endian word. */
static void put32(u8 *p, u32 v) { put16(p, v); put16(p + 2, v >> 16); } /* PS1-layout: little-endian word. */
static s32 sb(u8 v) { return (s8)v; }

static void model(u8 *m) {
    u32 id = m[REC + 3];
    u32 slot = get16(m + TABLE + id * 4), flag = get16(m + TABLE + 2 + id * 4);
    u32 i;
    if (flag != 0) {
        for (i = 0; i < 16; i++) {
            s32 t = sb(m[REC + 0xd]);
            u32 pv = get32(m + REC + 0x14) & 0x1fffffu, cv = get32(m + REC + 0x18) & 0x1fffffu;
            s32 p = get16(m + pv + i * 2), c = get16(m + cv + i * 2);
            s32 d = sb(m[REC + 0xc]);
            s32 pr = p & 0x1f, pg = (p & 0x3e0) >> 5, pbl = (p & 0x7c00) >> 10;
            s32 r = pr + ((c & 0x1f) - pr) * t / d;
            s32 g = pg + (((c & 0x3e0) >> 5) - pg) * t / d;
            s32 b = pbl + (((c & 0x7c00) >> 10) - pbl) * t / d;
            put16(m + IMG + (slot + i) * 2, (u32)r | ((u32)g << 5 | 0xffff8000u) | (u32)b << 10);
        }
    } else if (m[REC + 0xd] == 0) {
        memmove(m + IMG + slot * 2, m + (get32(m + REC + 0x14) & 0x1fffffu), 32);
    }
}

void functest_st00_func_80119580(void) {
    static const u32 flags[] = {0, 1, 0x100, 0x8000, 0xffff};
    unsigned n, i;
    memcpy(saved, ps1ram, sizeof(saved));
    for (i = 0; i < sizeof(initial); i++) initial[i] = (u8)rng();
    for (n = 0; n < 2400; n++) {
        unsigned mode = n % 6; /* 0, 1 free; 2 over cur + 2; 3 over prev + 2; 4 over the record; 5 exactly over cur */
        u32 id = rng() & 0xff, flag = flags[(n / 6) % 5], slot, j = 0;
        u32 pv = PREV + (rng() & 0x7e), cv = CUR + (rng() & 0x7e);
        if (flag == 0) { pv &= ~3u; cv &= ~3u; } /* the copy path reads words from pv */
        s32 t, d;
        memcpy(ps1ram, initial, sizeof(initial));
        for (i = 0; i < 16; i++) { put16(ps1ram + pv + i * 2, rng()); put16(ps1ram + cv + i * 2, rng()); }
        switch (mode) {
        case 2: slot = (cv + 2 - IMG) / 2; break;
        case 3: slot = (pv + 2 - IMG) / 2; break;
        case 4:
            j = 12 + (n / 30) % 3; /* write j lands on +0xC; writes after it reach +0x12 at most, never the pointers */
            slot = (REC + 0xc - IMG) / 2 - j;
            put16(ps1ram + cv + j * 2, get16(ps1ram + pv + j * 2) | 1); put16(ps1ram + pv + j * 2, get16(ps1ram + cv + j * 2));
            break;
        case 5: slot = (cv - IMG) / 2; break;
        default: slot = (FREE - IMG) / 2 + (rng() % (0xffffu - 16 - (FREE - IMG) / 2)); break;
        }
        switch ((n / 6) % 8) { /* ticks: zero, equal, half, past the end, negative, random */
        case 0: t = 0; d = 1 + (rng() & 0x3f); break;
        case 1: d = 1 + (rng() & 0x7e); t = d; break;
        case 2: d = 2 * (1 + (rng() & 0x3f)); t = d / 2; break;
        case 3: d = 1 + (rng() & 0xf); t = d + 1 + (rng() & 0x3f); break;
        case 4: d = 1 + (rng() & 0x3f); t = -(s32)(rng() & 0x7f); break;
        case 5: d = -1 - (s32)(rng() & 0x7f); t = (s8)rng(); break;
        default: t = (s8)rng(); do d = (s8)rng(); while (d == 0); break;
        }
        if (flag == 0) slot &= ~1u; /* the copy path writes words to D_800AD168 + slot * 2 */
        ps1ram[REC + 3] = (u8)id; ps1ram[REC + 0xc] = (u8)d; ps1ram[REC + 0xd] = (u8)t;
        put32(ps1ram + REC + 0x14, PS1_KSEG0_BASE | pv); put32(ps1ram + REC + 0x18, PS1_KSEG0_BASE | cv);
        put16(ps1ram + TABLE + id * 4, slot); put16(ps1ram + TABLE + 2 + id * 4, flag);
        memcpy(expected, ps1ram, sizeof(expected));
        model(expected);
        st00__func_80119580((StgAnim *)(ps1ram + REC));
        FT_CHECK(memcmp(ps1ram, expected, sizeof(expected)) == 0);
    }
    memcpy(ps1ram, saved, sizeof(saved));
}
