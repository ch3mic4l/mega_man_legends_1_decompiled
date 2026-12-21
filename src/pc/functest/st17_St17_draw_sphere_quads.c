/* DATA-OK: test fixtures, not game data. The hex literals are record offsets and the primitive words read off the asm; the angles and positions are made up. */
/* Equivalence test of the FUNCTIONAL `St17_draw_sphere_quads` of the st17 overlay (src/ovl/st17/point_actors_shots.c; the C symbol of the PC build is st17__St17_draw_sphere_quads). The expectation comes from the original
 * asm, read instruction by instruction: c = (u8)(f0F * 6), radius = (s8)f0D * 2 + 0x64; for each of the 12 angle pairs (bytes at +0x28 + 2i, +0x29 + 2i): a = byte1 << 7, b = byte0 << 7,
 * sy = rsin(a) * radius >> 12, h = (s16)(rcos(a) * radius >> 12), x = f1C + (rcos(b) * h >> 12), z = f20 + (rsin(b) * h >> 12), y = f1E + sy (halfword adds). One primitive is taken from
 * Effect_take_sprite_primitive each time (here the real one, its cursor and queue in ps1ram): words +4 = c * 0x010101 | 0x2E000000, +8 = x | y << 16, +0xC = 0x3D480040, +0x10 = z (w = 0), +0x14 = 0x4E005F,
 * +0x18 = (s8)f0D + 0x50 (+ 0x82 when the byte D_800C4C50 is 7), +0x1C = 0x1F40, +0x20 = 0, +0x24 = 0x1F5F. rsin and rcos are the real ones. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "psyq/libgte.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <string.h>

void st17__St17_draw_sphere_quads(void *fx, s32 a1, s32 a2);

#define REC 0x00140000u   /* the effect record */
#define PRIMS 0x00150000u /* the primitive area the cursor starts at */
#define SCENE 0x000C4C50u /* D_800C4C50 */
#define COUNT 0x000988FCu /* Effect_sprite_queue_count */
#define LIST 0x000BE6D8u  /* Effect_sprite_queue */
#define CURSOR_PS1 SCRATCHPAD(0x70)
#define WIN 0x100u

static u32 rd32(u32 off) {
    u32 v;

    memcpy(&v, ps1ram + off, 4);
    return v;
}
static void wr32(u32 off, u32 v) {
    memcpy(ps1ram + off, &v, 4);
}
static void wr16(u32 off, u16 v) {
    memcpy(ps1ram + off, &v, 2);
}

void functest_st17_St17_draw_sphere_quads(void) {
    /* f0D: signed byte (negative too); f0F: colour multiplier (wraps past 42); scene byte: 7, 5 and others */
    static const u8 F0D[] = {0, 1, 0x7F, 0x80, 0xFF, 0x30, 0xE0};
    static const u8 F0F[] = {0, 1, 7, 0x2A, 0x2B, 0xFF};
    static const u8 SC[] = {7, 5, 0, 6, 8, 0xFF};
    static u8 keep_rec[WIN], keep_prims[0x400], keep_list[0x400];
    u32 *cursor = MEMMAP_PTR(CURSOR_PS1);
    u32 saved_cursor = *cursor, saved_count = rd32(COUNT), saved_scene = ps1ram[SCENE];
    u32 di, fi, si, pk, k, seed;

    memcpy(keep_rec, ps1ram + REC, sizeof(keep_rec));
    memcpy(keep_prims, ps1ram + PRIMS, sizeof(keep_prims));
    memcpy(keep_list, ps1ram + LIST, sizeof(keep_list));
    seed = 0x2545F491u;
    for (di = 0; di < sizeof(F0D); di++) {
        for (fi = 0; fi < sizeof(F0F); fi++) {
            for (si = 0; si < sizeof(SC); si++) {
                for (pk = 0; pk < 6; pk++) {
                    u8 ang[24];
                    u16 cx, cy, cz;
                    s32 radius = (s8)F0D[di] * 2 + 0x64;
                    u32 c = (u8)(F0F[fi] * 6);
                    u32 i;

                    for (k = 0; k < 24; k++) {
                        seed = seed * 1664525u + 1013904223u;
                        ang[k] = pk == 0 ? 0 : pk == 1 ? 0xFF : (u8)(seed >> 24);
                    }
                    cx = (u16)(pk * 0x1111u + 0x7000u);
                    cy = (u16)(pk * 0x0777u + 0xF000u);
                    cz = (u16)(pk * 0x3333u + 0x0123u);
                    memset(ps1ram + REC, 0xA5, WIN);
                    memset(ps1ram + PRIMS, 0xCD, 0x400);
                    memset(ps1ram + LIST, 0xA5, 0x400);
                    ps1ram[REC + 0x0D] = F0D[di];
                    ps1ram[REC + 0x0F] = F0F[fi];
                    wr16(REC + 0x1C, cx);
                    wr16(REC + 0x1E, cy);
                    wr16(REC + 0x20, cz);
                    memcpy(ps1ram + REC + 0x28, ang, 24);
                    ps1ram[SCENE] = SC[si];
                    wr32(COUNT, 0);
                    *cursor = PS1_A(ps1ram + PRIMS);
                    st17__St17_draw_sphere_quads(ps1ram + REC, 0x1234, 0x5678);

                    FT_CHECK(rd32(COUNT) == 12);
                    FT_CHECK(*cursor == PS1_A(ps1ram + PRIMS) + 12 * 0x28);
                    for (i = 0; i < 12; i++) {
                        u32 p = PRIMS + i * 0x28;
                        s32 a = ang[2 * i + 1] << 7, b = ang[2 * i] << 7;
                        s32 sy = rsin(a) * radius >> 12;
                        s16 h = (s16)(rcos(a) * radius >> 12);
                        u16 x = (u16)(cx + (rcos(b) * h >> 12));
                        u16 z = (u16)(cz + (rsin(b) * h >> 12));
                        u32 y = (u16)(cy + sy);
                        u32 tex = (u32)((s8)F0D[di] + (SC[si] == 7 ? 0x82 : 0x50));

                        FT_CHECK(rd32(LIST + 4 * i) == PS1_A(ps1ram + p));
                        FT_CHECK(rd32(p + 4) == (c * 0x010101u | 0x2E000000u));
                        FT_CHECK(rd32(p + 8) == (x | y << 16));
                        FT_CHECK(rd32(p + 0xC) == 0x3D480040u);
                        FT_CHECK(rd32(p + 0x10) == z);
                        FT_CHECK(rd32(p + 0x14) == 0x4E005Fu);
                        FT_CHECK(rd32(p + 0x18) == tex);
                        FT_CHECK(rd32(p + 0x1C) == 0x1F40u);
                        FT_CHECK(rd32(p + 0x20) == 0);
                        FT_CHECK(rd32(p + 0x24) == 0x1F5Fu);
                        FT_CHECK(rd32(p) == 0xCDCDCDCDu); /* the link word is left alone */
                    }
                    /* the record and the area behind the 12 primitives are untouched */
                    for (k = 0; k < WIN; k++) {
                        FT_CHECK(ps1ram[REC + k] == (k == 0x0D ? F0D[di] : k == 0x0F ? F0F[fi] : k == 0x1C ? (u8)cx : k == 0x1D ? (u8)(cx >> 8) : k == 0x1E ? (u8)cy : k == 0x1F ? (u8)(cy >> 8) : k == 0x20 ? (u8)cz : k == 0x21 ? (u8)(cz >> 8) : (k >= 0x28 && k < 0x40) ? ang[k - 0x28] : 0xA5));
                    }
                    for (k = 12 * 0x28; k < 0x400; k++) {
                        FT_CHECK(ps1ram[PRIMS + k] == 0xCD);
                    }
                }
            }
        }
    }
    *cursor = saved_cursor;
    wr32(COUNT, saved_count);
    ps1ram[SCENE] = (u8)saved_scene;
    memcpy(ps1ram + REC, keep_rec, sizeof(keep_rec));
    memcpy(ps1ram + PRIMS, keep_prims, sizeof(keep_prims));
    memcpy(ps1ram + LIST, keep_list, sizeof(keep_list));
}
