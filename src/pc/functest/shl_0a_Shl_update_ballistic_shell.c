/* DATA-OK: synthetic shell records, animation pairs and inputs, no game data.
 * Asm model: hit probe then signed +7C gate; burst, sound, free on death;
 * otherwise copy old position/fixed words, wrap velocity and fixed motion,
 * extract high halves, advance the byte counter, read its masked table pair
 * and register. Complete PS1-layout snapshots and callback changes check
 * every store, argument and call order, with guards and table sentinels. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void shl_0a__Shl_update_ballistic_shell(StgHdlRec *);
extern u8 Shl0a_shell_frame_uv[16];
#define REC 0x140000u
#define SIZE (sizeof(StgRec) + 32)
#define HIT 71200
#define SOUND 71201
#define RELEASE 71202
#define BURST FTG_SOLSW109_SHL_BURST
#define REGISTER FTG_SOLSW109_SHL_REGISTER
static u8 expected[SIZE], pairs[16];
static unsigned count, seen, mutation;
static s32 hit_result;
static u16 after_probe;
typedef struct { int kind; u8 bytes[SIZE]; } Event;
static Event events[4];
static u16 half(unsigned off) { u16 v; memcpy(&v, expected + 16 + off, 2); return v; }
static u32 word(unsigned off) { u32 v; memcpy(&v, expected + 16 + off, 4); return v; }
static void put_half(unsigned off, u16 v) { memcpy(expected + 16 + off, &v, 2); }
static void put_word(unsigned off, u32 v) { memcpy(expected + 16 + off, &v, 4); }
static void effect(u8 *p, int kind) {
    if (!mutation) return;
    p[16 + 0x14] ^= 0x31; p[16 + 0x1C] ^= 0x71; p[16 + 0xAC] ^= 0x80;
    if (kind == HIT) {
        memcpy(p + 16 + 0x7C, &after_probe, 2); /* PS1-layout */
        p[16 + 0x44] ^= 0x80; p[16 + 0x46] ^= 0xFF; p[16 + 0x0B] ^= 0x80;
    }
}
static void emit(int kind) {
    FT_CHECK(count < 4); if (count >= 4) return;
    events[count].kind = kind; memcpy(events[count].bytes, expected, SIZE);
    effect(expected, kind); count++;
}
static void observe(int kind, const void *p) {
    FT_CHECK(p == ps1ram + REC && seen < count); if (seen >= count) return;
    FT_CHECK(kind == events[seen].kind);
    FT_CHECK(memcmp(ps1ram + REC - 16, events[seen].bytes, SIZE) == 0);
    effect(ps1ram + REC - 16, kind); seen++;
}
static s32 probe(u8 *p, s32 mask) { FT_CHECK(mask == 0x40); observe(HIT, p); return hit_result; }
static long long hook(int kind, long long a, long long b, long long c) {
    FT_CHECK((kind == BURST || kind == REGISTER) && b == 0 && c == 0);
    observe(kind, (void *)(intptr_t)a); return 0;
}
static void sound(s32 id, void *pos) { FT_CHECK(id == 0x130 && pos == ps1ram + REC + 0x14); observe(SOUND, ps1ram + REC); }
static void release(int kind, long long p) { FT_CHECK(kind == FTP_1930); observe(RELEASE, (void *)(intptr_t)p); }
static void model(void) {
    unsigned index;
    emit(HIT);
    if (hit_result || half(0x7C)) { emit(BURST); emit(SOUND); emit(RELEASE); return; }
    memcpy(expected + 16 + 0x34, expected + 16 + 0x1C, 16);
    memcpy(expected + 16 + 0x2C, expected + 16 + 0x14, 8);
    put_half(0x46, (u16)(half(0x46) + half(0x4E)));
    put_word(0x1C, word(0x1C) + (u32)((s32)(s16)half(0x44) * 256));
    put_word(0x24, word(0x24) + (u32)((s32)(s16)half(0x48) * 256));
    put_half(0x14, half(0x1E)); put_half(0x90, half(0x1E));
    put_word(0x20, word(0x20) + (u32)((s32)(s16)half(0x46) * 256));
    expected[16 + 11]++;
    put_half(0x18, half(0x26)); put_half(0x94, half(0x26));
    put_half(0x16, half(0x22)); put_half(0x92, half(0x22));
    index = (expected[16 + 11] & 7) * 2;
    expected[16 + 0x96] = pairs[index]; expected[16 + 0x97] = pairs[index + 1];
    emit(REGISTER);
}
void functest_shl_0a_Shl_update_ballistic_shell(void) {
    static const s32 hits[] = {0, 1, -1, 0x7FFF, 0x8000, 0x10000, (-2147483647 - 1)};
    static const u16 halves[] = {0, 1, 0x7FFF, 0x8000, 0xFFFF};
    static const u32 fixed[] = {0, 1, 0x7FFFFFFF, (1u << 31), 0xFFFFFFFF, 0xA57800FF};
    u8 saved[SIZE], saved_pairs[16]; FtGenHook *old_gen = ft_gen_hook;
    FtHit37694 *old_hit = ft_hook_hit37694; FtPoolHook *old_pool = ft_hook_pool;
    FtSoundWord *old_sound = ft_hook_Sound_queue_command_at_word;
    unsigned h, f, v, x, b, i;
    int old_wrap = ft_solsw109_wrap;
    memcpy(saved, ps1ram + REC - 16, SIZE); memcpy(saved_pairs, Shl0a_shell_frame_uv, 16);
    for (i = 0; i < 16; i++) pairs[i] = (u8)(i * 71 + 0x93);
    memcpy(Shl0a_shell_frame_uv, pairs, 16);
    ft_gen_hook = hook; ft_solsw109_wrap = 1; ft_hook_hit37694 = probe; ft_hook_pool = release; ft_hook_Sound_queue_command_at_word = sound;
    for (mutation = 0; mutation < 2; mutation++) for (h = 0; h < sizeof(hits) / sizeof(hits[0]); h++)
    for (f = 0; f < sizeof(halves) / sizeof(halves[0]); f++) for (v = 0; v < sizeof(halves) / sizeof(halves[0]); v++)
    for (x = 0; x < sizeof(fixed) / sizeof(fixed[0]); x++) for (b = 0; b < 256; b++) {
        for (i = 0; i < SIZE; i++) expected[i] = (u8)(i * 37 + h * 71 + f * 13 + v * 7 + x * 11 + b + (i >> 4) * 11);
        put_half(0x7C, halves[f]); after_probe = halves[(f + 1) % 5]; hit_result = hits[h];
        put_half(0x44, halves[v]); put_half(0x46, halves[(v + 1) % 5]); put_half(0x48, halves[(v + 2) % 5]); put_half(0x4E, halves[(v + 3) % 5]);
        put_word(0x1C, fixed[x]); put_word(0x20, fixed[(x + 1) % 6]); put_word(0x24, fixed[(x + 2) % 6]); expected[16 + 11] = (u8)b;
        memcpy(ps1ram + REC - 16, expected, SIZE); seen = count = 0; model();
        shl_0a__Shl_update_ballistic_shell((StgHdlRec *)(ps1ram + REC));
        FT_CHECK(seen == count && memcmp(ps1ram + REC - 16, expected, SIZE) == 0);
        FT_CHECK(memcmp(Shl0a_shell_frame_uv, pairs, 16) == 0);
    }
    ft_solsw109_wrap = old_wrap; ft_gen_hook = old_gen; ft_hook_hit37694 = old_hit; ft_hook_pool = old_pool; ft_hook_Sound_queue_command_at_word = old_sound;
    memcpy(ps1ram + REC - 16, saved, SIZE); memcpy(Shl0a_shell_frame_uv, saved_pairs, 16);
}
