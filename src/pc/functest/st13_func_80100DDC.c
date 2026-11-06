/* DATA-OK: synthetic records, pointer tables and descriptor bytes only.
 * PS1-layout: asm gates on byte0D, scratch bits0..1, B2 and low24 damage;
 * state6 sounds and returns. Otherwise modulo16 damage precedes sound, then
 * signed HP/B2 and unsigned descriptor byte9 decide the reaction. Four calls
 * are checked in order with full-record snapshots and deliberate callee writes.
 * Bearing upper-word cases, signed arguments and the final reload/add of 46/4E
 * follow the instructions, including stores in jal delay slots. */
#include "ftcov.h"
#include "ovl/stgrec.h"
#include "memmap.h"
#include "ps1ptr.h"
void __real_st13__func_80100DDC(StgRec *);
void __real_st1a__func_801169B0(StgRec *);
extern u32 D_8009884C;
#define REC 0x140010u
#define START (REC - 16u)
#define WIN 0x2420u
static u8 expected[WIN];
static unsigned step, serial, mutate;
static s32 sound_id;
static int reaction;
static u32 bearing;
static void put16(unsigned o, u32 v) { ftc_put16(expected, 16 + o, v); }
static void put32(unsigned o, u32 v) { ftc_put32(expected, 16 + o, v); }
static u32 get16(unsigned o) { return ftc_get16(expected, 16 + o); }
static void effect16(unsigned o, u32 v) {
    put16(o, v); ftc_put16(ps1ram + REC, o, v);
}
static void effect8(unsigned o, u8 v) { expected[16 + o] = ps1ram[REC + o] = v; }
static void compare(void) { FT_CHECK(memcmp(expected, ps1ram + START, WIN) == 0); }
static void sound(s16 id, void *pos) {
    compare(); FT_CHECK(step == 0 && id == sound_id && pos == ps1ram + REC + 0x14);
    /* On half the cases change all operands read after the sound call. */
    if (mutate) {
        static const u16 hp[] = {0, 1, 0x7FFF, 0x8000, 0xFFFF};
        static const u16 b2[] = {0, 15, 16, 17, 0x7FFF, 0x8000, 0xFFFF};
        effect16(0x6E, hp[serial % 5]); effect16(0xB2, b2[serial % 7]);
        effect8(2, (u8)(255 - expected[16 + 2]));
        effect16(0x15E, 0xD00D);
    }
    if (id == 0xA0) {
        u32 index = expected[16 + 2];
        unsigned threshold = expected[16 + 0x1000 + index * 16 + 9] * 16;
        put16(0x15E, 0x7FFF);
        reaction = ftc_s16(get16(0x6E)) <= 0 || ftc_s16(get16(0xB2)) >= (s32)threshold;
        if (ftc_s16(get16(0x6E)) <= 0) put16(0x6E, 0);
    }
    step++;
}
static long long animation(int kind, long long a, long long b, long long c) {
    compare(); FT_CHECK(reaction && step == 1 && kind == FTG_22A8);
    FT_CHECK(a == ftc_p(REC) && b == 11 && c == 0);
    effect16(0x56, 0x8000u + (serial & 0xFFFFu));
    effect16(0xB2, 0x1234); effect8(0x510, 0xFE);
    put16(0xB2, 0); put32(0x510, 0); step++;
    return 0;
}
static s32 angle(void *pos, u8 *sub, s16 yaw, s32 flag) {
    compare(); FT_CHECK(reaction && step == 2);
    FT_CHECK(pos == ps1ram + REC + 0x14 && sub == ps1ram + REC + 0x508);
    FT_CHECK(yaw == ftc_s16(get16(0x56)) && flag == 0);
    effect16(0x48, 0x8001u + (serial & 0xFFFFu));
    put16(0x56, (bearing >> 16) ? bearing : (bearing + 0x800) & 0xFFF);
    put16(0x44, -0x400); put16(0x46, -0x100); put16(0x4E, 0x40);
    expected[16 + 0x74] = 1; step++;
    return (s32)bearing;
}
static void move(u8 *rec, s32 x, s32 y, s32 z) {
    compare(); FT_CHECK(reaction && step == 3 && rec == ps1ram + REC);
    FT_CHECK(x == -0x400 && y == -0x100 && z == ftc_s16(get16(0x48)));
    effect16(0x46, 0xFFF0u + (serial & 0xFFFFu)); effect16(0x4E, 0x8000u + (serial & 0xFFFFu));
    effect8(9, 0xF0); effect8(10, 0xE1);
    expected[16 + 9] = 6; expected[16 + 10] = 0;
    put16(0x46, get16(0x46) + get16(0x4E)); step++;
}
static void run_case(void (*run)(StgRec *)) {
    static const u8 gates[] = {0, 1, 0x80, 0xFF};
    static const u16 ticks[] = {0, 1, 2, 0xFFFC};
    static const u16 b2s[] = {0, 1, 15, 16, 17, 0x7FFF, 0x8000, 0xFFFF};
    static const u32 damages[] = {0, (0xFFu << 24), 1, 0x01000001, ((1u << 24) - 1), 0x10000, 0x8000};
    static const u8 states[] = {0, 6, 0x86, 0xFF};
    static const u16 hps[] = {0, 1, 16, 0x7FFF, 0x8000, 0xFFFF};
    static const u8 thresholds[] = {0, 1, 2, 255};
    static const u32 bearings[] = {0, 1, 0x7FF, 0x800, 0xFFF, 0xFFFF, 0x10000, 0x12348000, 0xFFFFFFFF};
    unsigned g, t, b, d, s, h, q, i;
    for (g = 0; g < 4; g++) for (t = 0; t < 4; t++) for (b = 0; b < 8; b++)
    for (d = 0; d < 7; d++) for (s = 0; s < 4; s++) for (h = 0; h < 6; h++)
    for (q = 0; q < 4; q++) for (mutate = 0; mutate < 2; mutate++) {
        u32 damage = damages[d] & ((1u << 24) - 1);
        unsigned calls = 0;
        serial++; bearing = bearings[serial % 9]; reaction = 0; step = 0;
        ftc_fill(expected, WIN, serial);
        for (i = 0; i < 256; i++) {
            put32(0x800 + i * 4, PS1_KSEG0_BASE | (REC + 0x1000 + i * 16));
            expected[16 + 0x1000 + i * 16 + 9] = thresholds[(q + i) % 4];
        }
        expected[16 + 2] = (u8)serial;
        expected[16 + 0x0D] = gates[g]; expected[16 + 9] = states[s];
        put16(0x6E, hps[h]); put16(0xB2, b2s[b]); put32(0x500, damages[d]);
        memcpy(ps1ram + START, expected, WIN);
        memcpy(MEMMAP_PTR(SCRATCHPAD(2)), &ticks[t], 2);
        if (gates[g]) {
            if (!(ticks[t] & 3) && b2s[b]) put16(0xB2, b2s[b] - 1u);
            if (damage) {
                sound_id = states[s] == 6 ? 0xA3 : 0xA0; calls = 1;
                if (states[s] != 6) {
                    put16(0x6E, get16(0x6E) - damage);
                    put16(0xB2, get16(0xB2) + damage);
                }
            }
        }
        run((StgRec *)(ps1ram + REC));
        FT_CHECK(step == (reaction ? 4u : calls)); compare();
    }
}
void functest_st13_func_80100DDC(void) {
    u8 saved[WIN]; u16 saved_tick; u32 saved_root = D_8009884C;
    FtGenHook *saved_gen = ft_gen_hook;
    FtSound *saved_sound = ft_hook_func_8001A050;
    FtBearingTurn *saved_angle = ft_hook_func_80031F84;
    FtMove *saved_move = ft_hook_func_8002FEA4;
    memcpy(saved, ps1ram + START, WIN); memcpy(&saved_tick, MEMMAP_PTR(SCRATCHPAD(2)), 2);
    D_8009884C = PS1_KSEG0_BASE | (REC + 0x800);
    ft_gen_hook = animation; ft_hook_func_8001A050 = sound;
    ft_hook_func_80031F84 = angle; ft_hook_func_8002FEA4 = move;
    serial = 0; run_case(__real_st13__func_80100DDC); run_case(__real_st1a__func_801169B0);
    ft_gen_hook = saved_gen; ft_hook_func_8001A050 = saved_sound;
    ft_hook_func_80031F84 = saved_angle; ft_hook_func_8002FEA4 = saved_move;
    D_8009884C = saved_root; memcpy(MEMMAP_PTR(SCRATCHPAD(2)), &saved_tick, 2);
    memcpy(ps1ram + START, saved, WIN);
}
