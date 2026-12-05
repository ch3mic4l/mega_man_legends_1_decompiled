/* DATA-OK: synthetic cursor bytes, script tables and low-RAM bytes; no game data.
 * st17 Stg_script_pair_advance_player and its st19 twin of the same name (identical asm) step a two-channel script cursor (16 bytes: f0..f5 bytes, f8 and
 * fC script addresses) every frame and copy each channel's current byte to the player's f168 / f169. The cursor is 0 until
 * func_80117AA4 / func_80111C08 sets the script addresses, and the PS1 then reads low RAM (address idx + 1, then idx) and goes on
 * (m7-stagefix3). The model below is the asm's: per channel, the s8 code at [addr + idx + 1]; not 0x7E: idx = 0 on 0x7F, else
 * idx + 1; then both output bytes = [addr + idx]. Each case runs a 0 address on one or both channels, both low-RAM images (zeros;
 * Redux's bytes) and codes 0x7E, 0x7F and others; RAM must equal the model's, and nothing is called. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <string.h>

void st17__Stg_script_pair_advance_player(u8 *);
void st19__Stg_script_pair_advance_player(u8 *);

#define PL 0x140000u
#define TABLE 0x180000u
static u8 saved[PS1_RAM_SIZE], expected[PS1_RAM_SIZE];
static unsigned calls;

static long long no_call(int kind, long long a, long long b, long long c, long long d) {
    (void)kind; (void)a; (void)b; (void)c; (void)d;
    calls++;
    return 0;
}

static u32 get32(const u8 *p) { u32 v; memcpy(&v, p, 4); return v; }
static void put32(u8 *p, u32 v) { memcpy(p, &v, 4); }

/* one channel of the asm: index byte at cur + idx_off, address word at cur + addr_off, outputs at cur + out_a and cur + out_b */
static void model_channel(u8 *ram, u32 cur, unsigned idx_off, unsigned addr_off, unsigned out_a, unsigned out_b) {
    u32 base = get32(ram + cur + addr_off) & 0x1FFFFFu;
    s32 idx = (s8)ram[cur + idx_off];
    s8 code = (s8)ram[base + idx + 1];

    if (code != 0x7E) {
        idx = code == 0x7F ? 0 : (s8)(idx + 1);
        ram[cur + idx_off] = (u8)idx;
    }
    ram[cur + out_a] = ram[cur + out_b] = ram[base + idx];
}

static void run(unsigned which, u32 cur) {
    static const u8 redux_low[8] = {0x03, 0x00, 0x00, 0x00, 0x80, 0x0c, 0x5a, 0x27};
    static const u8 index[] = {0, 1, 3, 6};
    /* the byte at [idx + 1] of a real table: other, 0x7E (stay), 0x7F (back to 0) */
    static const u8 code[] = {0x05, 0x7E, 0x7F};
    unsigned low, mode, ix, cd, i;

    for (low = 0; low < 2; low++) for (mode = 0; mode < 3; mode++) for (ix = 0; ix < 4; ix++) for (cd = 0; cd < 3; cd++) {
        for (i = 0; i < sizeof expected; i++) {
            expected[i] = (u8)(i * 37 + 11 + which);
        }
        if (low) {
            memcpy(expected, redux_low, sizeof redux_low);
        } else {
            memset(expected, 0, 8);
        }
        memset(expected + 8, 0, 8); /* channel 2's index 7 reads byte 8 */
        /* channel 1's table at TABLE, channel 2's at TABLE + 0x100, each with the code at its idx + 1 */
        expected[TABLE + index[ix] + 1] = code[cd];
        expected[TABLE + 0x100 + (index[ix] ^ 1) + 1] = code[(cd + 1) % 3];
        /* mode 0: both addresses 0; mode 1: f8 0, fC a real table; mode 2: f8 a real table, fC 0 */
        memset(expected + cur, 0, 16);
        expected[cur + 2] = index[ix];
        expected[cur + 5] = (u8)(index[ix] ^ 1);
        put32(expected + cur + 8, mode == 2 ? PS1_KSEG0_BASE + TABLE : 0);
        put32(expected + cur + 12, mode == 1 ? PS1_KSEG0_BASE + TABLE + 0x100 : 0);
        memcpy(ps1ram, expected, sizeof expected);
        model_channel(expected, cur, 2, 8, 0, 1);
        model_channel(expected, cur, 5, 12, 3, 4);
        expected[PL + 0x168] = expected[cur + 0];
        expected[PL + 0x169] = expected[cur + 3];
        calls = 0;
        if (which == 0) {
            st17__Stg_script_pair_advance_player(ps1ram + PL);
        } else {
            st19__Stg_script_pair_advance_player(ps1ram + PL);
        }
        FT_CHECK(calls == 0);
        FT_CHECK(memcmp(ps1ram, expected, sizeof expected) == 0);
    }
}

void functest_script_low_cursor(void) {
    /* each copy's cursor (D_80122B68 in st17, St19_script_pair_first_value in st19; PS1 address & 0x1FFFFF) */
    static const u32 cur[2] = {0x122B68, 0x11F4B8};
    FtAnimHook *oldhook = ft_hook_anim;
    unsigned which;

    memcpy(saved, ps1ram, sizeof saved);
    ft_hook_anim = no_call;
    for (which = 0; which < 2; which++) {
        run(which, cur[which]);
    }
    ft_hook_anim = oldhook;
    memcpy(ps1ram, saved, sizeof saved);
}
