/* DATA-OK: synthetic fixtures and assembly-derived offsets, no game data.
 * Test of st00's FUNCTIONAL `Stg_entry_setup` (src/ovl/st00/stage_entry_and_intro_cues.c; PC symbol st00__Stg_entry_setup).
 * Contract: sets up a stage entry from the title-controller entry D_800C1B61: the scratch rectangle window from the entry's row, the
 * per-entry player and Pool_player_in_use bits of the jump table (entries 0..4), and the five per-entry calls with their table arguments.
 * Provenance: the model follows the asm (Stg_entry_setup.s), which re-reads the entry before each later call.
 * Coverage: every entry of the jump table and entries outside it; recording doubles log each call with the scratch window, the player
 * bytes and the entry, and may change the entry afterwards, so each re-read shows. Whole RAM, scratch and the call logs must agree.
 * Mutant: case 1 `f00 |= 3` -> `|= 1` fails. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ps1ptr.h"
#include "memmap.h"
#include <string.h>

void st00__Stg_entry_setup(void);

#define ENTRY 0x000c1b61u
#define PLACE 0x000c356du
#define PLAYER 0x000b51b0u
#define D888C 0x0009888cu
#define T22 0x0011a6f0u
#define TEA 0x0011ab3cu
#define T50 0x0011ac40u
#define RECS 0x0011ac54u
#define BLOCKS 0x0011ad1cu
#define INDICES 0x0011ade4u
#define TDC 0x0011a0fcu
#define RECTS 0x00164004u

typedef struct {
    u32 kind, a, b;
    u8 scratch[20], f00, f44e, entry, pad;
    u32 w8, d888c;
} Call;
typedef struct { unsigned n; Call c[8]; } Log;
static u8 saved[PS1_RAM_SIZE], initial[PS1_RAM_SIZE], expected[PS1_RAM_SIZE];
static u8 saved_scr[PS1_SCRATCH_SIZE], expected_scr[PS1_SCRATCH_SIZE];
static Log got, want;
static unsigned effects;
static const u8 entries[] = {0, 1, 2, 3, 4, 5, 6, 7, 0x7f, 0x80, 0xff};
#define NENT (sizeof(entries) / sizeof(entries[0]))

static u32 word(const u8 *p) {
    return (u32)p[0] | (u32)p[1] << 8 | (u32)p[2] << 16 | (u32)p[3] << 24; /* PS1-layout: little-endian word. */
}
static void put(u8 *p, u32 v) {
    p[0] = v; p[1] = v >> 8; p[2] = v >> 16; p[3] = v >> 24; /* PS1-layout: little-endian word. */
}
static int sb(u8 v) { return v < 128 ? v : (int)v - 256; }
/* Logs a call, then (by the case's effect bits) moves the entry byte to another of the tested values. */
static void call(Log *l, u8 *ram, u8 *scratch, u32 kind, u32 a, u32 b) {
    Call *c = &l->c[l->n++];
    c->kind = kind; c->a = a; c->b = b;
    memcpy(c->scratch, scratch + 0x40, sizeof(c->scratch)); /* PS1-layout: scratch 0x40..0x53. */
    c->f00 = ram[PLAYER]; c->f44e = ram[PLAYER + 0x44e]; c->entry = ram[ENTRY];
    c->w8 = word(ram + PLAYER + 8); c->d888c = word(ram + D888C);
    if (effects & (1u << kind)) {
        unsigned k;
        for (k = 0; k < NENT && entries[k] != ram[ENTRY]; k++)
            ;
        ram[ENTRY] = entries[(k + kind) % NENT];
    }
}
static void table(u32 *p) { call(&got, ps1ram, g_scratch, 1, PS1_A(p), 0); }
static long long gen(int kind, long long a, long long b, long long c) {
    (void)b; (void)c;
    call(&got, ps1ram, g_scratch, kind == FTG_DA8C ? 2 : 7, (u32)a, 0);
    return 0;
}
static void spawn(u8 *p, s32 place) { call(&got, ps1ram, g_scratch, 3, PS1_A(p), (u32)place); }
static void block(u8 *a, u8 *b) { call(&got, ps1ram, g_scratch, 4, PS1_A(a), PS1_A(b)); }
static void mode(s32 n) { call(&got, ps1ram, g_scratch, 5, (u32)n, 0); }

static void model(void) {
    u8 *ram = expected, *scr = expected_scr;
    int e;
    u32 o, w, h, x, y;
    call(&want, ram, scr, 1, word(ram + T22 + sb(ram[ENTRY]) * 4), 0);
    e = sb(ram[ENTRY]);
    o = RECTS + e * 8;
    w = ram[o + 2]; h = ram[o + 3]; x = ram[o]; y = ram[o + 1];
    scr[0x44] = w; scr[0x45] = 0; scr[0x46] = h; scr[0x47] = 0; /* PS1-layout: halfword sizes. */
    scr[0x40] = x; scr[0x42] = w + x; scr[0x41] = y; scr[0x43] = h + y; /* PS1-layout: byte corners. */
    put(scr + 0x4c, PS1_KSEG0_BASE | 0x0015c000u); /* PS1-layout: first clear primitive. */
    put(scr + 0x48, word(ram + o + 4)); /* PS1-layout: rectangle word. */
    switch ((u32)e < 5 ? e : -1) {
    case 0:
        put(ram + D888C, 1u << 31); /* bit 31 */
        put(ram + PLAYER + 8, 0);
        ram[PLAYER] &= 0xfc;
        call(&want, ram, scr, 2, 0x604, 0);
        break;
    case 1:
        ram[PLAYER + 0x44e] = 1;
        ram[PLAYER] |= 3;
        break;
    case 2:
    case 3:
        ram[PLAYER + 0x44e] = 1;
        break;
    case 4:
        put(ram + PLAYER + 8, 0);
        ram[PLAYER] &= 0xfc;
        call(&want, ram, scr, 2, 0x605, 0);
        break;
    default:
        break;
    }
    e = sb(ram[ENTRY]);
    put(scr + 0x50, word(ram + T50 + e * 4)); /* PS1-layout: entry word. */
    call(&want, ram, scr, 3, word(ram + TEA + e * 4), (u32)sb(ram[PLACE]));
    e = sb(ram[ENTRY]);
    call(&want, ram, scr, 4, PS1_KSEG0_BASE | (BLOCKS + word(ram + INDICES + e * 4) * 8), PS1_KSEG0_BASE | (RECS + e * 40));
    e = sb(ram[ENTRY]);
    call(&want, ram, scr, 5, word(ram + TDC + e * 4), 0);
}

void functest_st00_Stg_entry_setup(void) {
    unsigned i, k, fx;
    u32 rng = 0x2c61f0d3u;
    memcpy(saved, ps1ram, sizeof(saved)); memcpy(saved_scr, g_scratch, sizeof(saved_scr));
    for (i = 0; i < sizeof(initial); i++) {
        rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
        initial[i] = rng;
    }
    /* For the tested entries (whose table slots do not overlap): RAM addresses for the two pointer tables, small block indices. */
    for (k = 0; k < NENT; k++) {
        int e = sb(entries[k]);
        put(initial + INDICES + e * 4, (k * 7) % 23);
        put(initial + T22 + e * 4, PS1_KSEG0_BASE | (0x1000u + k * 0x2344u));
        put(initial + TEA + e * 4, PS1_KSEG0_BASE | (0x1800u + k * 0x1238u));
    }
    ft_hook_Backdrop_load_layers = table; ft_gen_hook = gen;
    ft_hook_Stage_spawn_entry_list = spawn; ft_hook_Scene_apply_environment = block;
    ft_hook_Map_overlay_select_stage_row = mode;
    for (k = 0; k < NENT; k++) for (fx = 0; fx < 64; fx++) for (i = 0; i < 2; i++) {
        effects = fx << 1;
        memcpy(ps1ram, initial, sizeof(initial));
        memset(g_scratch, 0xa7 ^ (u8)fx, PS1_SCRATCH_SIZE);
        ps1ram[ENTRY] = entries[k]; ps1ram[PLACE] = (u8)(fx * 37u + k);
        ps1ram[PLAYER] = i ? 0xff : (u8)(0x5a ^ fx); ps1ram[PLAYER + 0x44e] = (u8)(i ? 0 : 0x80 | fx);
        put(ps1ram + PLAYER + 8, i ? 0xffffffffu : 0x13572468u);
        put(ps1ram + D888C, i ? 0 : 0x7fffffffu);
        memcpy(expected, ps1ram, sizeof(expected));
        memcpy(expected_scr, g_scratch, sizeof(expected_scr));
        memset(&got, 0, sizeof(got)); memset(&want, 0, sizeof(want));
        model(); st00__Stg_entry_setup();
        FT_CHECK(memcmp(&got, &want, sizeof(got)) == 0);
        FT_CHECK(memcmp(ps1ram, expected, sizeof(expected)) == 0);
        FT_CHECK(memcmp(g_scratch, expected_scr, sizeof(expected_scr)) == 0);
    }
    ft_hook_Backdrop_load_layers = NULL; ft_gen_hook = NULL;
    ft_hook_Stage_spawn_entry_list = NULL; ft_hook_Scene_apply_environment = NULL;
    ft_hook_Map_overlay_select_stage_row = NULL;
    memcpy(ps1ram, saved, sizeof(saved)); memcpy(g_scratch, saved_scr, sizeof(saved_scr));
}
