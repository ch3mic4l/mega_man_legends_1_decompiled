/* DATA-OK: synthetic actor, child, player and table bytes. PS1-layout.
 * Model derived from the assembly: phases 0/1/default, group gate,
 * unsigned spawn/near distances, allocation failure/success, burst limit,
 * turn/move/hit/sound call order, collision exit and signed height rollback.
 * Whole images at each call and return include child stores and callback
 * reloads; the collision result survives the optional sound call. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include <stdint.h>
#include <string.h>
void st13__func_80112348(StgRec *);
extern u32 D_8009884C;
#define BASE 0x140000u
#define WIN 0xA00u
#define PLAYER 0xB51B0u
#define PWIN 0x800u
#define DATA 0x120000u
#define DSIZE 0x4000u
enum { P_ALLOC, P_BIRTH_SOUND, P_TURN, P_MOVE, P_HIT, P_HIT_SOUND, P_DONE };
static u8 expected[WIN], player[PWIN];
static unsigned pending, allocation, change, seed;
static s32 turn_result, hit_result;
static u16 new_angle, new_y, old_y;
static u8 new_sound, new_burst, new_kind, new_selector;
static void put16(unsigned off, u16 v) { memcpy(expected + off, &v, 2); }
static void put32(unsigned off, u32 v) { memcpy(expected + off, &v, 4); }
static u16 get16(unsigned off) { u16 v; memcpy(&v, expected + off, 2); return v; }
static void live8(unsigned off, u8 v) { expected[off] = ps1ram[BASE + off] = v; }
static void live16(unsigned off, u16 v) { put16(off, v); memcpy(ps1ram + BASE + off, &v, 2); }
static void snapshot(void) {
    FT_CHECK(memcmp(ps1ram + BASE, expected, WIN) == 0);
    FT_CHECK(memcmp(ps1ram + PLAYER, player, PWIN) == 0);
}
static void leave(unsigned state) { expected[9] = (u8)state; put16(0xA, 0); expected[0xAC] = expected[0xAD]; pending = P_DONE; }
static void after_hit(void) {
    s32 dy;
    if ((u32)hit_result & 0xF00) { leave(9); return; }
    dy = (s16)get16(0x16) - (s16)get16(0x2E);
    if (dy > 32 || dy < -32) {
        memcpy(expected + 0x14, expected + 0x2C, 8); memcpy(expected + 0x1C, expected + 0x34, 16);
    }
    pending = P_DONE;
}
static void after_spawn(void) {
    unsigned limit = ps1ram[DATA + 0x2000 + expected[2] * 16 + (s8)expected[0xD] * 16 + 0xB];
    if (expected[0xB] < limit) { expected[0xB]++; put16(0x514, 30); }
    else { expected[0xB] = 0; put16(0x514, 120); }
    pending = P_TURN;
}
static u8 *allocate(void) {
    unsigned off = allocation == 1 ? 0x600 : 0;
    snapshot(); FT_CHECK(pending == P_ALLOC);
    if (change) { live8(0xB, new_burst); live8(2, new_kind); live8(0xD, new_selector); live16(0x4E2, new_angle); }
    if (!allocation) { after_spawn(); return NULL; }
    expected[off] = 1; expected[off + 2] = 6; memcpy(expected + off + 0x14, expected + 0x180, 8);
    put16(off + 0x16, (u16)(get16(off + 0x16) + 96));
    put32(off + 0x1C, (u32)get16(off + 0x14) << 16); put32(off + 0x24, (u32)get16(off + 0x18) << 16);
    put32(off + 0x20, (u32)get16(off + 0x16) << 16); put32(off + 0x9C, 0); put32(off + 0xA0, 0);
    put16(off + 0x64, get16(0x4E2) & 0xFFF); pending = P_BIRTH_SOUND;
    return ps1ram + BASE + off;
}
static void sound(s16 id, void *pos) {
    snapshot(); FT_CHECK(pos == ps1ram + BASE + 0x14);
    if (pending == P_BIRTH_SOUND) {
        FT_CHECK(id == 0xB2);
        if (change) { live8(0xB, (u8)(new_burst ^ 0x80)); live8(2, (u8)(new_kind ^ 0x43)); live8(0xD, (u8)(new_selector ^ 0xA5)); }
        after_spawn(); return;
    }
    FT_CHECK(pending == P_HIT_SOUND && id == 0xD5);
    if (change) { live8(0xAD, (u8)(expected[0xAD] ^ 0x69)); live16(0x16, new_y); live16(0x2E, old_y); }
    after_hit();
}
static s32 turn(SVECTOR *a, SVECTOR *b, s16 angle, s32 limit) {
    snapshot(); FT_CHECK(pending == P_TURN && (u8 *)a == ps1ram + BASE + 0x14 && (u8 *)b == ps1ram + PLAYER + 0x14);
    FT_CHECK(angle == (s16)get16(0x56) && limit == 0x20);
    if (change) { live16(0x56, new_angle); player[0x30] ^= 0xA5; ps1ram[PLAYER + 0x30] = player[0x30]; }
    put16(0x66, (u16)turn_result); put16(0x56, (u16)((get16(0x56) + (u32)turn_result) & 0xFFF));
    pending = P_MOVE; return turn_result;
}
static void move(u8 *a, s32 x, s32 y, s32 z) {
    snapshot(); FT_CHECK(pending == P_MOVE && a == ps1ram + BASE && x == 0x100 && y == 0 && z == 0);
    if (change) { live8(0xA6, (u8)(new_sound ^ 0x80)); live16(0x16, (u16)(new_y ^ 0x8100)); }
    pending = P_HIT;
}
static long long hook(int kind, long long a, long long b, long long c) {
    snapshot(); FT_CHECK(pending == P_HIT && kind == FTG_B414 && (u8 *)(intptr_t)a == ps1ram + BASE && b == 0 && c == 0);
    if (change) { live8(0xA6, new_sound); live16(0x16, new_y); live16(0x2E, old_y); }
    if (expected[0xA6]) pending = P_HIT_SOUND; else after_hit();
    return hit_result;
}
static void exercise(unsigned phase, u16 group, u16 timer, u16 near_timer, u32 distance, unsigned alloc,
                     unsigned kind, unsigned selector, u8 burst, s32 turn_value, s32 hit, u16 y, u16 previous_y, u8 sound_byte, unsigned mode) {
    unsigned i;
    seed = phase + group + timer + kind + selector + burst + y;
    for (i = 0; i < WIN; i++) expected[i] = (u8)(i * 37 + seed * 13 + (i >> 4));
    for (i = 0; i < PWIN; i++) player[i] = (u8)(i * 29 + seed);
    expected[0xA] = (u8)phase; expected[2] = (u8)kind; expected[0xD] = (u8)selector; expected[0xB] = burst; expected[0xA6] = sound_byte;
    put16(0x4E0, group); put16(0x514, timer); put16(0x516, near_timer); put32(0x80, distance);
    put16(0x16, y); put16(0x2E, previous_y);
    allocation = alloc; change = mode; turn_result = turn_value; hit_result = hit;
    new_angle = (u16)(0x8000u + kind * 17); new_y = y; old_y = previous_y; new_sound = sound_byte;
    new_burst = burst; new_kind = (u8)(kind ^ 0x51); new_selector = (u8)(selector ^ 0xB9);
    memcpy(ps1ram + BASE, expected, WIN); memcpy(ps1ram + PLAYER, player, PWIN); pending = P_DONE;
    if (phase == 0) { expected[0xA] = 1; expected[0xB] = 0; expected[0xAC] = 4; put16(0x4E8, 0); }
    if (phase <= 1) {
        if (!(group & 0x10)) { expected[0xAC] = expected[0xAD]; put16(0x4E0, group | 1); }
        else if (timer == 0 && distance <= 0x1FFFFFu) pending = P_ALLOC;
        else if (near_timer == 0 && distance <= 0x1FFFFu) leave(4);
        else pending = P_TURN;
    }
    st13__func_80112348((StgRec *)(ps1ram + BASE));
    FT_CHECK(pending == P_DONE); snapshot();
    FT_CHECK(D_8009884C == PS1_A(ps1ram + DATA));
}
void functest_st13_func_80112348(void) {
    static const u16 counters[] = {0, 1, 0x7FFF, 0x8000, 0xFFFF};
    static const u16 groups[] = {0, 1, 0x10, 0x11, 0x8000, 0xFFFE};
    static const u32 distances[] = {0, 0x1FFFE, 0x1FFFF, 0x20000, 0x1FFFFE, 0x1FFFFF, 0x200000, 0x7FFFFFFFu, 0xFFFFFFFFu};
    static const s32 hits[] = {0, 0xFF, 0x100, 0x800, 0x1000, -1};
    static const s32 turns[] = {0, 1, -1, 0x7FFF, 0x8000, 0x12345678};
    static const u16 heights[] = {0, 1, 32, 33, 0xFFFF, 0xFFE0, 0xFFDF, 0x7FFF, 0x8000};
    static const u8 sounds[] = {0, 1, 0x7F, 0x80, 0xFF};
    u8 saved[WIN], saved_player[PWIN], saved_data[DSIZE], data_expected[DSIZE]; u32 oldroot = D_8009884C;
    FtGenHook *old = ft_gen_hook; FtAlloc *oldalloc = ft_hook_func_80031518; FtSound *oldsound = ft_hook_func_8001A050;
    FtTurn *oldturn = ft_hook_func_80031BEC; FtMove *oldmove = ft_hook_func_8002FEA4; FtProbeRec *oldhit = ft_hook_func_8004B414;
    unsigned p, g, t, n, d, a, b, h, s, m, k, i;
    memcpy(saved, ps1ram + BASE, WIN); memcpy(saved_player, ps1ram + PLAYER, PWIN); memcpy(saved_data, ps1ram + DATA, DSIZE);
    for (i = 0; i < DSIZE; i++) ps1ram[DATA + i] = (u8)(i * 29 + (i >> 5) * 17);
    for (k = 0; k < 256; k++) { u32 address = PS1_A(ps1ram + DATA + 0x2000 + k * 16); memcpy(ps1ram + DATA + k * 4, &address, 4); }
    memcpy(data_expected, ps1ram + DATA, DSIZE); D_8009884C = PS1_A(ps1ram + DATA);
    ft_gen_hook = hook; ft_hook_func_80031518 = allocate; ft_hook_func_8001A050 = sound; ft_hook_func_80031BEC = turn; ft_hook_func_8002FEA4 = move; ft_hook_func_8004B414 = NULL;
    for (p = 0; p < 256; p++) exercise(p, 0x10, 1, 1, 0x200000, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
    for (p = 0; p < 2; p++) for (g = 0; g < 6; g++) for (t = 0; t < 5; t++) for (n = 0; n < 5; n++) for (d = 0; d < 9; d++) for (a = 0; a < 3; a++)
        exercise(p, groups[g], counters[t], counters[n], distances[d], a, d * 29, t * 63, (u8)(d * 31), turns[d % 6], hits[n % 6], heights[d], 0, sounds[t], 0);
    for (k = 0; k < 256; k++) for (s = 0; s < 256; s++) for (a = 0; a < 2; a++)
        exercise(1, 0x10, 0, 1, 0x1FFFFF, a, k, s, (u8)(k + s), turns[k % 6], hits[s % 6], heights[k % 9], heights[s % 9], sounds[(k + s) % 5], 1);
    /* Burst-limit equality and both adjacent byte values on unchanged tables. */
    for (k = 0; k < 256; k++) for (s = 0; s < 256; s += 17) {
        u8 limit = ps1ram[DATA + 0x2000 + k * 16 + (s8)s * 16 + 0xB];
        for (a = 0; a < 3; a++) exercise(1, 0x10, 0, 1, 0x1FFFFF, 0, k, s, (u8)(limit + a - 1), 0, 0, 0, 0, 0, 0);
    }
    for (a = 0; a < 9; a++) for (b = 0; b < 9; b++) for (h = 0; h < 6; h++) for (s = 0; s < 5; s++) for (m = 0; m < 2; m++)
        exercise(1, 0x10, 1, 1, 0x200000, 0, a * 29, b * 29, 0, turns[h], hits[h], heights[a], heights[b], sounds[s], m);
    FT_CHECK(memcmp(ps1ram + DATA, data_expected, DSIZE) == 0);
    ft_gen_hook = old; ft_hook_func_80031518 = oldalloc; ft_hook_func_8001A050 = oldsound; ft_hook_func_80031BEC = oldturn; ft_hook_func_8002FEA4 = oldmove; ft_hook_func_8004B414 = oldhit;
    D_8009884C = oldroot; memcpy(ps1ram + BASE, saved, WIN); memcpy(ps1ram + PLAYER, saved_player, PWIN); memcpy(ps1ram + DATA, saved_data, DSIZE);
}
