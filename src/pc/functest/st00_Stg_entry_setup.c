/* DATA-OK: synthetic fixtures and assembly-derived offsets, no game data.
 * st00's 524-byte entry setup (FUNCTIONAL, src/ovl/st00/text.c): table call for the signed entry D_800C1B61, the rectangle at
 * 8*entry into scratch 0x40..0x4F (reloaded entry), the switch on that entry (0: bit 31 of D_8009888C, player word +8 and mode
 * bits cleared, sound 0x604; 1: flag byte +0x44E and mode bits 0..1 set; 2, 3: flag byte; 4: as 0 without D_8009888C, sound
 * 0x605; 5..7: nothing), then the 0x50 word and the spawn call (reloaded entry, signed place byte), the block call and the
 * mode call (each with the entry reloaded). Recording doubles may change the entry after each call, which proves every reload;
 * each call snapshots the scratch, the player bytes and D_8009888C. Full RAM/scratch images and the call log must agree. */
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
#define FLAG888C 0x0009888cu
#define TABLE 0x0011a6f0u   /* D_8011A6F0: func_80022FD4's argument */
#define WORDS 0x0011ac40u   /* D_8011AC40: the 0x50 word */
#define SPAWNS 0x0011ab3cu  /* D_8011AB3C: func_8002EA50's list */
#define BLOCKS 0x0011ad1cu  /* D_8011AD1C: 8-byte blocks */
#define INDICES 0x0011ade4u /* D_8011ADE4: block index per entry */
#define RECORDS 0x0011ac54u /* D_8011AC54: 40-byte records */
#define MODES 0x0011a0fcu   /* D_8011A0FC: func_8005DC10's argument */
#define RECTS 0x00164004u

typedef struct {
    u32 kind, a, b;
    u8 scratch[24], pl0, pl44e, entry, pad;
    u32 pl8, f888c;
} Call;
typedef struct { unsigned n; Call c[6]; } Log;
static u8 saved[PS1_RAM_SIZE], initial[PS1_RAM_SIZE], expected[PS1_RAM_SIZE];
static u8 saved_scr[PS1_SCRATCH_SIZE], expected_scr[PS1_SCRATCH_SIZE];
static Log got, want;
static unsigned effects;

static u32 word(const u8 *p) {
    return (u32)p[0] | (u32)p[1] << 8 | (u32)p[2] << 16 | (u32)p[3] << 24; /* PS1-layout: little-endian word. */
}
static void put(u8 *p, u32 v) {
    p[0] = v; p[1] = v >> 8; p[2] = v >> 16; p[3] = v >> 24; /* PS1-layout: little-endian word. */
}
static int signed_byte(u8 v) { return v < 128 ? v : (int)v - 256; }
static void call(Log *l, u8 *ram, u8 *scratch, u32 kind, u32 a, u32 b) {
    Call *c = &l->c[l->n++];
    c->kind = kind; c->a = a; c->b = b;
    memcpy(c->scratch, scratch + 0x40, sizeof(c->scratch)); /* PS1-layout: scratch 0x40..0x57. */
    c->pl0 = ram[PLAYER]; c->pl44e = ram[PLAYER + 0x44e]; c->entry = ram[ENTRY];
    c->pl8 = word(ram + PLAYER + 8); c->f888c = word(ram + FLAG888C);
    if (effects & (1u << (kind - 1))) ram[ENTRY] = (ram[ENTRY] + kind * 3) & 7; /* a later reload sees the new entry */
}
static void table(u32 *p) { call(&got, ps1ram, g_scratch, 1, PS1_A(p), 0); }
static long long gen(int kind, long long a, long long b, long long c) {
    FT_CHECK(kind == FTG_DA8C && b == 0 && c == 0);
    call(&got, ps1ram, g_scratch, 2, (u32)a, 0);
    return 0;
}
static void spawn(u8 *p, s32 place) { call(&got, ps1ram, g_scratch, 3, PS1_A(p), (u32)place); }
static void block(u8 *a, u8 *b) { call(&got, ps1ram, g_scratch, 4, PS1_A(a), PS1_A(b)); }
static void mode(s32 n) { call(&got, ps1ram, g_scratch, 5, (u32)n, 0); }

static void model(void) {
    u8 *ram = expected, *scr = expected_scr, *pl = expected + PLAYER;
    unsigned o, w, h, x, y;
    int e;
    e = signed_byte(ram[ENTRY]);
    call(&want, ram, scr, 1, word(ram + TABLE + e * 4), 0);
    e = signed_byte(ram[ENTRY]); /* the switch uses this reload too */
    o = e * 8;
    w = ram[RECTS + o + 2]; h = ram[RECTS + o + 3];
    x = ram[RECTS + o]; y = ram[RECTS + o + 1];
    scr[0x44] = w; scr[0x45] = 0; scr[0x46] = h; scr[0x47] = 0; /* PS1-layout: halfword dimensions. */
    scr[0x40] = x; scr[0x42] = x + w; scr[0x41] = y; scr[0x43] = y + h; /* PS1-layout: byte corners. */
    put(scr + 0x4c, PS1_KSEG0_BASE | 0x0015c000u); /* PS1-layout: first clear primitive. */
    put(scr + 0x48, word(ram + RECTS + o + 4)); /* PS1-layout: rectangle word. */
    switch (e) {
    case 0:
        put(ram + FLAG888C, 0x80000000u);
        put(pl + 8, 0); /* PS1-layout */
        pl[0] &= 0xfc; /* PS1-layout */
        call(&want, ram, scr, 2, 0x604, 0);
        break;
    case 1: pl[0x44e] = 1; pl[0] |= 3; break; /* PS1-layout */
    case 2: case 3: pl[0x44e] = 1; break; /* PS1-layout */
    case 4:
        put(pl + 8, 0); /* PS1-layout */
        pl[0] &= 0xfc; /* PS1-layout */
        call(&want, ram, scr, 2, 0x605, 0);
        break;
    default: break;
    }
    e = signed_byte(ram[ENTRY]);
    put(scr + 0x50, word(ram + WORDS + e * 4)); /* PS1-layout: entry word. */
    call(&want, ram, scr, 3, word(ram + SPAWNS + e * 4), (u32)signed_byte(ram[PLACE]));
    e = signed_byte(ram[ENTRY]);
    call(&want, ram, scr, 4, PS1_KSEG0_BASE | (BLOCKS + word(ram + INDICES + e * 4) * 8),
         PS1_KSEG0_BASE | (RECORDS + e * 40));
    e = signed_byte(ram[ENTRY]);
    call(&want, ram, scr, 5, word(ram + MODES + e * 4), 0);
}

void functest_st00_Stg_entry_setup(void) {
    static const u8 places[] = {0, 1, 0x7f, 0x80, 0xfe};
    unsigned i, e, p, f, cases = 0;
    u32 rng = 0x2c6b19e5u;
    FtGenHook *old_gen = ft_gen_hook;
    memcpy(saved, ps1ram, sizeof(saved)); memcpy(saved_scr, g_scratch, sizeof(saved_scr));
    for (i = 0; i < sizeof(initial); i++) {
        rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
        initial[i] = rng;
    }
    /* Eight rows (entries 0..7), all synthetic; the WORDS rows 5..7 overlap RECORDS, written last so both sides read them. */
    for (i = 0; i < 8; i++) {
        put(initial + TABLE + 4 * i, PS1_KSEG0_BASE | (0x001e0000u + i * 64));
        put(initial + SPAWNS + 4 * i, PS1_KSEG0_BASE | (0x001e1000u + i * 40));
        put(initial + INDICES + 4 * i, (i * 3) % 7);
        put(initial + MODES + 4 * i, 0x41u * i - 3);
        put(initial + WORDS + 4 * i, 0x17305127u + i * 0x112233u);
    }
    ft_hook_func_80022FD4 = table; ft_gen_hook = gen;
    ft_hook_func_8002EA50 = spawn; ft_hook_func_800371A0 = block; ft_hook_func_8005DC10 = mode;
    for (e = 0; e < 8; e++) for (p = 0; p < sizeof places; p++) for (f = 0; f < 32; f++) {
        effects = f;
        memcpy(ps1ram, initial, sizeof(initial));
        memset(g_scratch, 0xa7, PS1_SCRATCH_SIZE);
        ps1ram[ENTRY] = e; ps1ram[PLACE] = places[p];
        ps1ram[PLAYER] = (u8)(0x5a + e * 0x21 + f); ps1ram[PLAYER + 0x44e] = (u8)(f * 7);
        memcpy(expected, ps1ram, sizeof(expected));
        memcpy(expected_scr, g_scratch, sizeof(expected_scr));
        memset(&got, 0, sizeof(got)); memset(&want, 0, sizeof(want));
        model(); st00__Stg_entry_setup();
        FT_CHECK(memcmp(&got, &want, sizeof(got)) == 0);
        FT_CHECK(memcmp(ps1ram, expected, sizeof(expected)) == 0);
        FT_CHECK(memcmp(g_scratch, expected_scr, sizeof(expected_scr)) == 0);
        cases++;
    }
    FT_CHECK(cases == 8 * 5 * 32);
    ft_hook_func_80022FD4 = NULL; ft_gen_hook = old_gen;
    ft_hook_func_8002EA50 = NULL; ft_hook_func_800371A0 = NULL; ft_hook_func_8005DC10 = NULL;
    memcpy(ps1ram, saved, sizeof(saved)); memcpy(g_scratch, saved_scr, sizeof(saved_scr));
}
