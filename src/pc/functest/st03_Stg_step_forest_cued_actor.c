/* DATA-OK: synthetic record bytes and scratchpad halfword, no game data.
 * st03 Stg_step_forest_cued_actor (asm), a switch on f08.
 * 0: f00 |= 2, F9C4(r, 0); words +0x158 = 0x021A021A, +0x15C = 0x21A, +0x78 = 0, +0x10 = 0, halfword +0x15E = 0x4210,
 *    halfwords +0x44/+0x46/+0x48/+0x4C/+0x4E/+0x50 = 0; 22A8(r, (s8)f0E, 0) (f0E read after F9C4); then f08 (re-read) + 1, f0D = 0.
 * 1: when (s16)f44 != 0: A050(0x10B, r + 0x14) only when scratchpad halfword +2 & 7 == 0, then FEA4(r, (s16)f44 re-read, 0, 0);
 *    then (s8)f0D == 0 -> 2488(r), else 22A8(r, (s8)f0E, 0) and f0D = 0; then C8CC(r, 0x30, 0x200, 0).
 * other f08: no call, no store. Complete images at every call. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "memmap.h"
#include "objhdr.h"
#include <stdint.h>
#include <string.h>
void st03__Stg_step_forest_cued_actor(ObjHdr *);
#define REC 0x140000u
#define WIN 0x200u
static u8 expected[WIN];
static u16 *scr;
static u16 scr_val;
static unsigned phase, want;
static int tick_sound, flip_d, new44, had44;
static s16 get16(unsigned off) { s16 v; memcpy(&v, expected + off, 2); return v; }
static void put16(u8 *p, u16 v) { memcpy(p, &v, 2); }
static void put32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static void poke(unsigned off, u8 v) { expected[off] = ps1ram[REC + off] = v; }
static int image_ok(void) { return memcmp(ps1ram + REC, expected, WIN) == 0 && *scr == scr_val; }
static void sound(s16 id, void *pos) {
    FT_CHECK(image_ok() && phase == 0 && want == 1 && id == 0x10B && (u8 *)pos == ps1ram + REC + 0x14);
    poke(0x44, (u8)new44); poke(0x45, (u8)(new44 >> 8));
    tick_sound = 1;
    phase = 1;
}
static void move(u8 *rec, s32 a, s32 b, s32 c) {
    FT_CHECK(image_ok() && phase == (unsigned)tick_sound && want == 1 && rec == ps1ram + REC && a == get16(0x44) && b == 0 && c == 0);
    poke(0xD, (u8)(expected[0xD] ^ flip_d)); poke(0xE, (u8)(expected[0xE] + 0x45));
    phase = 2;
}
static long long call(int kind, long long a, long long b, long long c) {
    FT_CHECK(image_ok() && (u8 *)(intptr_t)a == ps1ram + REC);
    if (want == 0) {
        if (kind == FTG_F9C4) {
            FT_CHECK(phase == 0 && b == 0 && c == 0);
            poke(0xE, (u8)(expected[0xE] ^ 0x81)); poke(0x159, 0x11); poke(0x15D, 0x12); poke(0x15F, 0x13); poke(0x7B, 0x14);
            poke(0x11, 0x15); poke(0x45, 0x16); poke(0x47, 0x17); poke(0x49, 0x18); poke(0x4D, 0x19); poke(0x4F, 0x1A); poke(0x51, 0x1B);
            put32(expected + 0x158, 0x021A021A); put32(expected + 0x15C, 0x21A); put32(expected + 0x78, 0); put32(expected + 0x10, 0);
            put16(expected + 0x15E, 0x4210);
            put16(expected + 0x44, 0); put16(expected + 0x46, 0); put16(expected + 0x48, 0);
            put16(expected + 0x4C, 0); put16(expected + 0x4E, 0); put16(expected + 0x50, 0);
            phase = 1;
            return 0;
        }
        FT_CHECK(kind == FTG_22A8 && phase == 1 && b == (s8)expected[0xE] && c == 0);
        poke(8, (u8)(expected[8] + 0x3B)); poke(0xD, 0x6D);
        expected[8]++; expected[0xD] = 0;
        phase = 3;
        return 0;
    }
    FT_CHECK(want == 1);
    if (kind == FTG_C8CC) {
        FT_CHECK(phase == 3 && b == 0x30 && c == 0x200);
        phase = 4;
        return 0;
    }
    FT_CHECK(phase == (had44 ? 2u : 0u)); /* (s8)f0D, read after FEA4, picks the call */
    if (expected[0xD] == 0) {
        FT_CHECK(kind == FTG_2488 && b == 0 && c == 0);
        poke(0x30, 0x77);
    } else {
        FT_CHECK(kind == FTG_22A8 && b == (s8)expected[0xE] && c == 0);
        poke(0xD, 0x5C); poke(0x31, 0x78);
        expected[0xD] = 0;
    }
    phase = 3;
    return 0;
}
static void exercise(unsigned f8, s16 f44, u16 sp, unsigned d, int flip, int n44, unsigned seed) {
    unsigned i, end;
    for (i = 0; i < WIN; i++) expected[i] = (u8)(i * 29 + seed * 3 + (i >> 4));
    expected[8] = (u8)f8; expected[0xD] = (u8)d; put16(expected + 0x44, (u16)f44);
    memcpy(ps1ram + REC, expected, WIN);
    *scr = scr_val = sp;
    want = f8 > 1 ? 2u : f8; phase = 0; had44 = f44 != 0; tick_sound = 0; flip_d = flip; new44 = n44;
    if (f8 == 0) expected[0] |= 2;
    st03__Stg_step_forest_cued_actor((ObjHdr *)(ps1ram + REC));
    end = f8 == 0 ? 3u : f8 == 1 ? 4u : 0u;
    FT_CHECK(phase == end && image_ok());
    if (f8 == 1) FT_CHECK(tick_sound == (f44 != 0 && (sp & 7) == 0));
}
void functest_st03_Stg_step_forest_cued_actor(void) {
    static const unsigned f8s[] = {0, 1, 2, 3, 0x80, 0xFF};
    static const s16 f44s[] = {0, 1, -1, (s16)0x8000, 0x100};
    static const u16 sps[] = {0, 1, 4, 7, 8, 0xFFF8, 0xFFFF};
    static const unsigned ds[] = {0, 1, 0x80, 0xFF};
    static const int flips[] = {0, 0x80};
    static const int n44s[] = {0, 0x1234, -2};
    u8 saved[WIN];
    u16 saved_scr;
    FtGenHook *oldhook = ft_gen_hook;
    FtSound *oldsnd = ft_hook_Sound_queue_command_at;
    FtSoundWord *oldsndw = ft_hook_Sound_queue_command_at_word;
    FtMove *oldmv = ft_hook_Actor_move_by_heading;
    unsigned a, b, s, d, f, n, cases = 0;
    scr = (u16 *)MEMMAP_PTR(SCRATCHPAD(0x2));
    memcpy(saved, ps1ram + REC, WIN); saved_scr = *scr;
    ft_gen_hook = call; ft_hook_Sound_queue_command_at = sound; ft_hook_Sound_queue_command_at_word = NULL; ft_hook_Actor_move_by_heading = move;
    for (a = 0; a < 6; a++) for (b = 0; b < 5; b++) for (s = 0; s < 7; s++) for (d = 0; d < 4; d++) for (f = 0; f < 2; f++) for (n = 0; n < 3; n++) {
        exercise(f8s[a], f44s[b], sps[s], ds[d], flips[f], n44s[n], cases);
        cases++;
    }
    FT_CHECK(cases == 6 * 5 * 7 * 4 * 2 * 3);
    ft_gen_hook = oldhook; ft_hook_Sound_queue_command_at = oldsnd; ft_hook_Sound_queue_command_at_word = oldsndw; ft_hook_Actor_move_by_heading = oldmv;
    memcpy(ps1ram + REC, saved, WIN); *scr = saved_scr;
}
