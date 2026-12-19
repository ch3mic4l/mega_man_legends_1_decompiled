/* DATA-OK: synthetic PS1-layout record, no game data.
 * st05 St05_step_one_shot_hop (504 B asm, MATCHING; m7-stgapply68 r1): jump table on lbu +0xA (state) for 0..4, else nothing.
 * 0: sb 0x25 +0xAC, sh -11 +0x44, sh -24 +0x46, sb 7 +0x110, state + 1, sh 4 +0x34C, sh 0 +0x350, +0x348 &= 0xFFF7; on.
 * 1: c = lhu +0x34C - 1, sh; c >= 0 (s16): c < 2: FEA4(rec, lh +0x44, lh +0x46, 0), B414(rec); else nothing. c < 0:
 * sh 11 +0x34C, sb 0x26 +0xAC, state + 1; on. 2: v = lhu +0x34C - 1; d = 8 - v; sh v +0x34C; a1 = lh +0x44 << 4;
 * sh d << 3 +0x46; FEA4(rec, a1, (d << 19) >> 12, 0); r = B414(rec); r == 0: done; r & 0xF00: sh 0 +0x44; r & 0x1000
 * and lh +0x34C (after the calls) <= 0: sh 0x26 +0x34C, sb 0x27 +0xAC, state + 1. 3: c = lhu +0x34C - 1, sh; c < 0:
 * sh 0x11 +0x34C, sb 0x28 +0xAC, state + 1; on. 4: c = lhu +0x34C - 1, sh; c < 0: +0x348 |= 9, sb 6 +0x110.
 * Each callee rewrites the record (a different change per call), so every reload after a call shows. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>

void st05__St05_step_one_shot_hop(StgRec *);
#define REC 0x140000u
#define WIN 0x400
#define K_MOVE 1
#define K_PROBE 2
static u8 *active, expected[WIN];
static struct { int kind; s32 a, b, c; u8 image[WIN]; } calls[4];
static unsigned count, cursor, mode;
static s32 probe;
static u16 get16(const u8 *p) { u16 v; memcpy(&v, p, 2); return v; }
static void put16(u8 *p, u16 v) { memcpy(p, &v, 2); }
static void effects(u8 *p, unsigned n) {
    unsigned i;
    if (mode == 0) return;
    for (i = 0; i < WIN; i++) p[i] ^= (u8)(i * 31 + mode * 59 + n * 101); /* a different change per call */
}
static void emit(int kind, s32 a, s32 b, s32 c) {
    FT_CHECK(count < 4);
    if (count >= 4) return;
    calls[count].kind = kind; calls[count].a = a; calls[count].b = b; calls[count].c = c;
    memcpy(calls[count].image, expected, WIN);
    effects(expected, count++);
}
static void take(int kind, u8 *rec, s32 a, s32 b, s32 c) {
    FT_CHECK(cursor < count);
    if (cursor >= count) return;
    FT_CHECK(rec == active && kind == calls[cursor].kind && a == calls[cursor].a && b == calls[cursor].b && c == calls[cursor].c);
    FT_CHECK(memcmp(active, calls[cursor].image, WIN) == 0);
    effects(active, cursor++);
}
static void move(u8 *rec, s32 a, s32 b, s32 c) { take(K_MOVE, rec, a, b, c); }
static s32 probe_call(u8 *rec) { take(K_PROBE, rec, 0, 0, 0); return probe; }
/* PS1-layout: the record offsets below are the asm's (+0xA state, +0xAC, +0x44, +0x46, +0x110, sub at +0x348). */
static void model(u8 *e) {
    u32 v, d;
    /* PS1-layout: +0xA. */
    switch (e[0xA]) {
    case 0:
        /* PS1-layout: +0x110, +0x44, +0x46, +0xA, +0xAC. */
        e[0xAC] = 0x25; put16(e + 0x44, (u16)-11); put16(e + 0x46, (u16)-24); e[0x110] = 7; e[0xA]++;
        /* PS1-layout: +0x348, +0x34C, +0x350. */
        put16(e + 0x34C, 4); put16(e + 0x350, 0); put16(e + 0x348, get16(e + 0x348) & 0xFFF7);
        /* fallthrough */
    case 1:
        /* PS1-layout: +0x34C. */
        v = get16(e + 0x34C) - 1u; put16(e + 0x34C, (u16)v);
        if ((s16)v >= 0) {
            if ((s16)v < 2) {
                /* PS1-layout: +0x44, +0x46. */
                emit(K_MOVE, (s16)get16(e + 0x44), (s16)get16(e + 0x46), 0);
                emit(K_PROBE, 0, 0, 0);
            }
            return;
        }
        /* PS1-layout: +0x34C, +0xA, +0xAC. */
        put16(e + 0x34C, 11); e[0xAC] = 0x26; e[0xA]++;
        /* fallthrough */
    case 2:
        /* PS1-layout: +0x34C. */
        v = get16(e + 0x34C) - 1u; d = 8u - v;
        /* PS1-layout: +0x34C. */
        put16(e + 0x34C, (u16)v);
        {
            /* PS1-layout: +0x44. */
            s32 a1 = (s32)((u32)(s32)(s16)get16(e + 0x44) << 4);
            /* PS1-layout: +0x46. */
            put16(e + 0x46, (u16)(d << 3));
            emit(K_MOVE, a1, (s32)(d << 19) >> 12, 0);
        }
        emit(K_PROBE, 0, 0, 0);
        if (probe == 0) return;
        /* PS1-layout: +0x44. */
        if (probe & 0xF00) put16(e + 0x44, 0);
        /* PS1-layout: +0x34C. */
        if ((probe & 0x1000) && (s16)get16(e + 0x34C) <= 0) {
            /* PS1-layout: +0x34C, +0xA, +0xAC. */
            put16(e + 0x34C, 0x26); e[0xAC] = 0x27; e[0xA]++;
        }
        return;
    case 3:
        /* PS1-layout: +0x34C. */
        v = get16(e + 0x34C) - 1u; put16(e + 0x34C, (u16)v);
        if ((s16)v >= 0) return;
        /* PS1-layout: the countdown at +0x34C, +0xAC and the state at +0xA. */
        put16(e + 0x34C, 0x11); e[0xAC] = 0x28; e[0xA]++;
        /* fallthrough */
    case 4:
        /* PS1-layout: the countdown at +0x34C, the flags at +0x348 and +0x110. */
        v = get16(e + 0x34C) - 1u; put16(e + 0x34C, (u16)v);
        if ((s16)v >= 0) return;
        put16(e + 0x348, get16(e + 0x348) | 9); e[0x110] = 6;
        return;
    }
}
void functest_st05_St05_step_one_shot_hop(void) {
    static const u8 states[] = {0, 1, 2, 3, 4, 5, 0x80, 0xFF};
    static const u16 counts[] = {0, 1, 2, 3, 8, 9, 0x7FFF, 0x8000, 0xFFFF, 0x0101};
    static const s32 probes[] = {0, 0x100, 0x1000, 0x1100, 0x1F00, -1, 0x2000, 0x0800};
    static const u16 xs[] = {0, 0x7FFF, 0x8000, 0xFFF5};
    u8 saved[WIN];
    FtMove *oldmove = ft_hook_Actor_move_by_heading;
    FtProbeRec *oldprobe = ft_hook_Contact_move_actor;
    unsigned s, c, p, x, i;
    active = ps1ram + REC;
    memcpy(saved, active, WIN);
    ft_hook_Actor_move_by_heading = move; ft_hook_Contact_move_actor = probe_call;
    for (s = 0; s < 8; s++) for (c = 0; c < 10; c++) for (p = 0; p < 8; p++) for (x = 0; x < 4; x++)
        for (mode = 0; mode < 3; mode++) {
            for (i = 0; i < WIN; i++) expected[i] = (u8)(i * 43 + s * 7 + c * 11 + p * 13 + x * 3 + mode);
            expected[0xA] = states[s]; /* PS1-layout */
            put16(expected + 0x34C /* PS1-layout */, counts[c]);
            put16(expected + 0x44 /* PS1-layout */, xs[x]);
            memcpy(active, expected, WIN); count = cursor = 0; probe = probes[p];
            model(expected);
            st05__St05_step_one_shot_hop((StgRec *)active);
            FT_CHECK(cursor == count && memcmp(active, expected, WIN) == 0);
        }
    ft_hook_Actor_move_by_heading = oldmove; ft_hook_Contact_move_actor = oldprobe;
    memcpy(active, saved, WIN);
}
