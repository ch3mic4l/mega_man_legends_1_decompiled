/* DATA-OK: test helper, not game data (scratchpad offsets and synthetic values only). */
/* The model of Map_edge_move_nearer for the tests of Map_edge_move_nearer and Map_edge_move (wmtest.h harness): the asm read register by register on the memory image, the
 * second record at WM_A1 or, in the aliased runs, the same record as arg0 (the asm stores arg0's halfword and loads arg1's afterwards). The callees are the models of
 * wmtest.h (written from their asm). Path ids, as the `*path` of the harness: 0 the y move, then 1 + 3 * refused + kind, kind 0 the x move straight, 1 the x move after
 * the S+0xFF & 3 / |e2| < |e0| detour, 2 the z move; refused 0 = arg2 bit 0 clear, 1 = the y move refused for its size, 2 = refused by S+0xFF & 0x30. */
#ifndef WM400_H
#define WM400_H

#include "wmtest.h"

static int wm_alias; /* the second record is the first */

static u16 wm_nearer(const u8 *img, u32 lo, u32 hi, s32 p) {
    s32 d1 = wm_abs((s32)wm_rs16(img, lo) - p);
    s32 t = (s32)wm_rs16(img, hi) - p;

    return (d1 < wm_abs(t) ? wm_r16(img, lo) : wm_r16(img, hi));
}

/* returns the result; fills e[0..2] as the asm leaves them on its stack */
static s32 wm_400(u8 *img, s32 flags, s16 *e, int *path) {
    u32 b = wm_alias ? WM_A0 : WM_A1;
    s32 x = wm_rs16(img, WM_A0), y = wm_rs16(img, WM_A0 + 2), z = wm_rs16(img, WM_A0 + 4);
    s32 ax, az, m, refused = 0;
    u16 v;

    e[0] = (s16)(wm_nearer(img, 0xF0, 0xF8, x) - (u16)x);
    e[2] = (s16)(wm_nearer(img, 0xF4, 0xFC, z) - (u16)z);
    v = (flags & 2) ? wm_r16(img, 0xF2) : wm_nearer(img, 0xF2, 0xFA, y);
    e[1] = (s16)(v - (u16)y);
    ax = wm_abs(e[0]);
    az = wm_abs(e[2]);
    if (flags & 1) {
        m = az <= ax ? az : ax;
        if (wm_abs(e[1]) < m) {
            if (wm_r8(img, 0xFF) & 0x30)
                refused = 2;
            else {
                wm_add16(img, WM_A0 + 2, e[1]);
                wm_add16(img, b + 2, e[1]);
                wm_w16(img, 0x102, (u16)-(u16)e[1]);
                *path = 0;
                return wm_bf4(img, e);
            }
        } else
            refused = 1;
    }
    if (az >= ax && !(wm_r8(img, 0xFF) & 3)) {
        wm_add16(img, WM_A0, e[0]);
        wm_add16(img, b, e[0]);
        wm_b74(img, e);
        *path = 1 + 3 * (int)refused;
        return 0;
    }
    if (ax < az) {
        wm_add16(img, WM_A0, e[0]);
        wm_add16(img, b, e[0]);
        wm_b74(img, e);
        *path = 2 + 3 * (int)refused;
        return 0;
    }
    wm_add16(img, WM_A0 + 4, e[2]);
    wm_add16(img, b + 4, e[2]);
    wm_bb4(img, e);
    *path = 3 + 3 * (int)refused;
    return 0;
}

#endif
