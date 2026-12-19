/* DATA-OK: synthetic record bytes and values, no game data.
 * st0a Stg_woods_boss_step_circle (FUNCTIONAL), modelled on its asm. r = record + 0x440, pl = Player_work.
 * State (+0xA) 0: state 1, fAC = 1, f64/f66 negated when r->f0 & 0x80, r->f4 = 0x78, then state 1's
 * body; any other state: only the tail. State 1: pos -> +0x4A8, +0x1C..0x2B -> +0x4B0; FFC4(+0x4A8,
 * +0x4B0, ((s16)f56 + f42) & 0xFFF, 0x800, 0, 0); turn = BEC(pos, +0x4A8, (s16)f56, 0x20); f56 += turn,
 * f42 -= turn (& 0xFFF); St0a_woods_boss_orbit_center -> +0x4A8, St0a_woods_boss_orbit_center_fix -> +0x4B0; a = f64 + 80031198(St0a_woods_boss_orbit_center, pos);
 * FFC4(.., a & 0xFFF, 0x5000, 0, 0); fF2 |= 1; f42 = (a + f66 - f56) & 0xFFF; +0x4A8 -> pos, +0x4B0 ->
 * +0x1C. Then f0D: player holding the record (pl+0x76 != 0, pl+0xC0 == the record): f4--, only below 0
 * f0D = St0a_woods_boss_pick_next_attack (4 if +0x442 & 0xF < 6, else 3); else f4--, below 0 the same (threshold 9);
 * else with f40 == 0: |pl.y - pos.y| < 0x200: t = (s16)BEC(pos, pl pos, (s16)f56, 0x80), |t| < 0x80
 * and f80 <= 0x1FFFFF -> 2, |t| < 0x80 and f80 <= 0x11FFFFF -> 0xB; else t = (s16)BEC(.., 0x600),
 * |t| < 0x600 -> 1. A pick sets f44 = (f56 + f42) & 0xFFF and f0 |= 1. Tail: fA6 != 0 -> sound
 * 0xF6 with pos. St0a_woods_boss_pick_next_attack is the real one (same unit). */
#include "functest.h"
#include "memmap.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st0a__Stg_woods_boss_step_circle(StgRec *);
#define REC 0x140000u
#define WIN 0x600u
#define PL 0xB51B0u
#define PLWIN 0xD0u
#define VEC 0x116248u /* St0a_woods_boss_orbit_center (8 B) and St0a_woods_boss_orbit_center_fix (16 B) */
#define R 0x440u
static u8 expected[WIN], plimg[PLWIN], vec[24];
static unsigned phase, rng, sounds;
static s32 ret_turn, ret_bear, ret_t;
static unsigned want_lim; /* 0: no second BEC expected */
static unsigned hits[16];
static u16 g16(unsigned off) { u16 v; memcpy(&v, expected + off, 2); return v; }
static u32 g32(unsigned off) { u32 v; memcpy(&v, expected + off, 4); return v; }
static void p16(unsigned off, u16 v) { memcpy(expected + off, &v, 2); }
static unsigned next(void) { rng = rng * 1103515245u + 12345u; return rng >> 16; }
static void image(void) {
    FT_CHECK(memcmp(ps1ram + REC, expected, WIN) == 0);
    FT_CHECK(memcmp(ps1ram + PL, plimg, PLWIN) == 0 && memcmp(ps1ram + VEC, vec, 24) == 0);
}
static void poke(unsigned off, u8 v) { expected[off] = ps1ram[REC + off] = v; }
static int holds(void) {
    u32 c; memcpy(&c, plimg + 0xC0, 4);
    return plimg[0x76] != 0 && c == (PS1_KSEG0_BASE | REC);
}
static s8 e95c(void) { return (g16(R + 2) & 0xF) < (holds() ? 6u : 9u) ? 4 : 3; }
static void pick(s8 v) {
    expected[0xD] = (u8)v;
    p16(R + 0x44, (u16)((g16(0x56) + g16(R + 0x42)) & 0xFFF));
    p16(R, g16(R) | 1);
}
static int sabs(s32 v) { return v < 0 ? -v : v; }
/* after the second move: the f0D choice up to a second BEC call or the end */
static void choose(void) {
    s16 cnt = (s16)(g16(R + 4) - 1);
    p16(R + 4, (u16)cnt);
    want_lim = 0;
    if (holds()) {
        if (cnt >= 0) { hits[0]++; return; }
        hits[1]++; pick(e95c()); return;
    }
    if (cnt < 0) { hits[2]++; pick(e95c()); return; }
    if (g16(R + 0x40) != 0) { hits[3]++; return; }
    {
        s16 py, ry; memcpy(&py, plimg + 0x16, 2); memcpy(&ry, expected + 0x16, 2);
        want_lim = sabs((s32)py - ry) < 0x200 ? 0x80 : 0x600;
    }
}
static void after_turn2(s32 v) {
    s16 t = (s16)v;
    u32 f80 = g32(0x80);
    if (want_lim == 0x80) {
        if (sabs(t) < 0x80 && f80 <= 0x1FFFFFu) { hits[4]++; pick(2); }
        else if (sabs(t) < 0x80 && f80 <= 0x11FFFFFu) { hits[5]++; pick(0xB); }
        else hits[6]++;
    } else {
        if (sabs(t) < 0x600) { hits[7]++; pick(1); }
        else hits[8]++;
    }
    want_lim = 0;
}
static void ffc4(s16 *pos, s32 *fix, s32 ang, s32 a, s32 b, s32 c) {
    unsigned i;
    image();
    FT_CHECK((u8 *)pos == ps1ram + REC + 0x4A8 && (u8 *)fix == ps1ram + REC + 0x4B0 && b == 0 && c == 0);
    if (phase == 0) {
        FT_CHECK(a == 0x800 && ang == (s32)(((s16)g16(0x56) + g16(R + 0x42)) & 0xFFF));
        for (i = 0; i < 24; i++) poke(0x4A8 + i, (u8)next());
        phase = 1;
    } else {
        s32 s0;
        FT_CHECK(phase == 3 && a == 0x5000 && ang == (s32)((g16(0x64) + ret_bear) & 0xFFF));
        for (i = 0; i < 24; i++) poke(0x4A8 + i, (u8)next());
        if (next() & 1) { /* a height near the player's */
            s16 py, d = (s16)((s32)(next() % 0x420) - 0x210);
            memcpy(&py, plimg + 0x16, 2); py = (s16)(py - d);
            poke(0x4AA, (u8)py); poke(0x4AB, (u8)((u16)py >> 8));
        }
        /* junk the hook leaves in fields stored after it */
        poke(R + 0x42, (u8)next()); poke(R + 0xF2, (u8)(next() & 0xFE)); poke(0x15, (u8)next());
        p16(R + 0xF2, g16(R + 0xF2) | 1);
        s0 = (s32)g16(0x64) + ret_bear + g16(0x66) - g16(0x56);
        p16(R + 0x42, (u16)(s0 & 0xFFF));
        memcpy(expected + 0x14, expected + 0x4A8, 8);
        memcpy(expected + 0x1C, expected + 0x4B0, 16);
        phase = 4;
        choose();
        if (want_lim == 0) phase = 6;
    }
}
static s32 bec(SVECTOR *a, SVECTOR *b, s16 base, s32 lim) {
    image();
    FT_CHECK((u8 *)a == ps1ram + REC + 0x14 && base == (s16)g16(0x56));
    if (phase == 1) {
        FT_CHECK((u8 *)b == ps1ram + REC + 0x4A8 && lim == 0x20);
        p16(0x56, (u16)((g16(0x56) + ret_turn) & 0xFFF));
        p16(R + 0x42, (u16)((g16(R + 0x42) - ret_turn) & 0xFFF));
        memcpy(expected + 0x4A8, vec, 24);
        phase = 2;
        return ret_turn;
    }
    FT_CHECK(phase == 4 && (u8 *)b == ps1ram + PL + 0x14 && lim == (s32)want_lim);
    after_turn2(ret_t);
    phase = 6;
    return ret_t;
}
static s32 bear(SVECTOR *a, SVECTOR *b) {
    image();
    FT_CHECK(phase == 2 && (u8 *)a == ps1ram + VEC && (u8 *)b == ps1ram + REC + 0x14);
    phase = 3;
    return ret_bear;
}
static void sound(s16 id, void *pos) {
    image();
    FT_CHECK(id == 0xF6 && (u8 *)pos == ps1ram + REC + 0x14 && (s8)expected[0xA6] != 0);
    sounds++;
}
static void exercise(unsigned seed) {
    static const u8 states[] = {0, 1, 1, 0, 2, 3, 0x80, 0xFF};
    static const u16 counts[] = {0, 1, 2, 0x8000, 0x7FFF, 0xFFFF};
    static const s32 ts[] = {0, 0x7F, -0x7F, 0x80, -0x80, 0x10010, -0x10080, 0x5FF, -0x5FF, 0x600, -0x600, 0x7FFF, -0x8000, 0x30000};
    static const u32 f80s[] = {0, 0x1FFFFF, 0x200000, 0x11FFFFF, 0x1200000, 0xFFFFFFFFu, PS1_KSEG0_BASE};
    unsigned i, st;
    u32 c;
    rng = seed;
    for (i = 0; i < WIN; i++) expected[i] = (u8)next();
    for (i = 0; i < PLWIN; i++) plimg[i] = (u8)next();
    for (i = 0; i < 24; i++) vec[i] = (u8)next();
    st = states[next() % 8];
    expected[0xA] = (u8)st;
    p16(R + 4, counts[next() % 6]);
    p16(R + 0x40, (next() % 3) == 0 ? (u16)(1u << (next() % 16)) : 0);
    p16(R + 2, (u16)((next() & 0xFFF0) | (next() % 16)));
    memcpy(expected + 0x80, &f80s[next() % 7], 4);
    expected[0xA6] = (next() % 3) == 0 ? 0 : (u8)(next() | 1);
    plimg[0x76] = (next() % 3) == 0 ? 0 : (u8)(next() | 1);
    c = (next() % 2) ? (PS1_KSEG0_BASE | REC) : (PS1_KSEG0_BASE | (REC + 4 * (next() % 4 + 1)));
    memcpy(plimg + 0xC0, &c, 4);
    ret_turn = (s32)(next() << 8) - 0x800000;
    ret_bear = (s32)(next() << 4) - 0x80000;
    ret_t = ts[next() % 14];
    memcpy(ps1ram + REC, expected, WIN); memcpy(ps1ram + PL, plimg, PLWIN); memcpy(ps1ram + VEC, vec, 24);
    phase = st <= 1 ? 0 : 6; sounds = 0;
    if (st == 0) {
        expected[0xA] = 1; expected[0xAC] = 1;
        if (g16(R) & 0x80) { p16(0x64, (u16)-g16(0x64)); p16(0x66, (u16)-g16(0x66)); hits[9]++; }
        p16(R + 4, 0x78);
    }
    if (st <= 1) { memcpy(expected + 0x4A8, expected + 0x14, 8); memcpy(expected + 0x4B0, expected + 0x1C, 16); }
    else hits[10]++;
    st0a__Stg_woods_boss_step_circle((StgRec *)(ps1ram + REC));
    FT_CHECK(phase == 6);
    FT_CHECK(sounds == ((s8)expected[0xA6] != 0 ? 1u : 0u));
    image();
}
void functest_st0a_Stg_woods_boss_step_circle(void) {
    u8 saved[WIN], savedpl[PLWIN], savedvec[24];
    FtPosMove *oldmove = ft_hook_Position_add_rotated_offset;
    FtTurn *oldturn = ft_hook_Bearing_step_yaw;
    FtBearing *oldbear = ft_hook_Bearing_between_svec;
    FtSound *oldsound = ft_hook_Sound_queue_command_at;
    unsigned i;
    memcpy(saved, ps1ram + REC, WIN); memcpy(savedpl, ps1ram + PL, PLWIN); memcpy(savedvec, ps1ram + VEC, 24);
    memset(hits, 0, sizeof hits);
    ft_hook_Position_add_rotated_offset = ffc4; ft_hook_Bearing_step_yaw = bec; ft_hook_Bearing_between_svec = bear; ft_hook_Sound_queue_command_at = sound;
    for (i = 0; i < 6000; i++) exercise(i * 2654435761u + 7);
    for (i = 0; i <= 10; i++) FT_CHECK(hits[i] != 0); /* every branch taken */
    ft_hook_Position_add_rotated_offset = oldmove; ft_hook_Bearing_step_yaw = oldturn; ft_hook_Bearing_between_svec = oldbear; ft_hook_Sound_queue_command_at = oldsound;
    memcpy(ps1ram + REC, saved, WIN); memcpy(ps1ram + PL, savedpl, PLWIN); memcpy(ps1ram + VEC, savedvec, 24);
}
