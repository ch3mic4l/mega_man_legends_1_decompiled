/* DATA-OK: synthetic record values and offsets transcribed from Effect_scale_step_fade.s.
 * The register model follows the original branch targets, including delay-slot
 * defaults, signed halfword reloads and byte wrapping. The RotMatrixY double
 * records its exact arguments and the complete pre-call matrix, then writes a
 * marker to prove that the callee sees and changes the production record.
 * Literal rows cross-check colour/state/scale/angle; a boundary grid and 4096
 * random cases compare the whole RAM, scratchpad and GTE state. Four hand
 * mutants must differ: lost mode mask, lost default grey, late scale and no fade. */
#include "functest.h"
#include "common.h"
#include "memmap.h"
#include "runtime.h"
#include "gte_state.h"
#include "wraps.h"
#include <string.h>
#include <stdio.h>

struct ScaleFadeRecord; /* defined in src/main/effect_scale_radial.c; the test passes its PS1 RAM address */
void Effect_scale_step_fade(struct ScaleFadeRecord *fx);
#define REC 0x190000u
static u8 initial[PS1_RAM_SIZE], expected[PS1_RAM_SIZE], flawed[PS1_RAM_SIZE];
static u32 random_state = 0x477A0u;
static u32 rnd(void) { random_state ^= random_state << 13; random_state ^= random_state >> 17; random_state ^= random_state << 5; return random_state; }
/* PS1-layout: little-endian bytes 0/1 of a two-byte buffer. */
static u32 rd16(const u8 *p) { return p[0] | ((u32)p[1] << 8); }
static s32 sx16(u32 v) { return (v & 0x8000u) ? (s32)(v & 0x7FFFu) - 0x8000 : (s32)(v & 0x7FFFu); }
/* PS1-layout: little-endian bytes 0/1 of a two-byte buffer. */
static void wr16(u8 *p, u32 v) { p[0] = v; p[1] = v >> 8; }
/* PS1-layout: two halfwords at 0/2 of a four-byte buffer. */
static void wr32(u8 *p, u32 v) { wr16(p, v); wr16(p + 2, v >> 16); }
typedef struct { s32 angle; u32 off, calls; u8 matrix[32]; } Call;
static Call got;
static MATRIX *rotate(s32 angle, MATRIX *matrix) {
    got.angle = angle; got.off = (u8 *)matrix - ps1ram; got.calls++;
    memcpy(got.matrix, matrix, 32);
    /* PS1-layout: matrix translation x at +24 within its 32-byte storage. */
    wr32((u8 *)matrix + 24, 0x5A17C0DEu);
    return matrix;
}

/* Unsigned registers make sll/addu/subu wrapping explicit. Labels follow the
 * assembly rather than the production switch's consolidated update. */
static void model(u8 *img, Call *call, int mutant) {
    u8 *p = img + REC;
    /* PS1-layout: mode +3, state +8, timer/angle +0xA/B, size +0x3E, speed/accel +0x44/46. */
    u32 v0, v1, a2 = 0, mode = p[3] & (mutant == 1 ? 0xFF : 0xF);
    memset(call, 0, sizeof(*call));
    if (mode == 2) goto m2;
    if (mode == 5) goto m5;
    if (mode == 6) goto m6;
    v0 = rd16(p + 0x44); v1 = rd16(p + 0x46); v0 += v1; wr16(p + 0x44, v0);
    v1 = rd16(p + 0x3E); v1 += v0; wr16(p + 0x3E, v1);
    if (mode == 1) {
        /* PS1-layout: size +0x3E, state +8 and speed +0x44. */
        if (sx16(v1) < 0) { wr16(p + 0x3E, 0); p[8]++; }
        v0 = (u32)sx16(rd16(p + 0x44)); a2 = 0x80;
        if ((s32)v0 > 0) goto colour;
        v0 = rd16(p + 0x3E);
        if (sx16(v0) >= 0x100) goto colour;
        a2 = (u32)(sx16(v0) >> 1); goto colour;
    }
    /* PS1-layout: state +8, timer/angle +0xA/B, size +0x3E, speed/accel +0x44/46;
     * colour +0x40 and the 32-byte matrix at +0x18..37. */
    v0 = (u32)sx16(rd16(p + 0x44)); a2 = mutant == 2 ? 0 : 0x80;
    if ((s32)v0 > 0) goto colour;
    v0 = (u32)sx16(v1);
    if ((s32)v0 < 100) { wr16(p + 0x3E, 0); p[8]++; }
    wr16(p + 0x46, 0); wr16(p + 0x44, mode == 4 ? (u32)-20 : (u32)-10);
    v1 = (u32)sx16(rd16(p + 0x3E));
    if (mode == 4) { if ((s32)v1 <= 0x400) a2 = (u32)((s32)v1 >> 3); }
    else if ((s32)v1 < 0x100) a2 = v1 - 100;
    goto colour;
m2:
    v1 = rd16(p + 0x44); v0 = rd16(p + 0x46); v1 += v0; wr16(p + 0x44, v1);
    v0 = rd16(p + 0x3E); v0 += v1; wr16(p + 0x3E, v0);
    if (sx16(rd16(p + 0x44)) <= 0) { wr16(p + 0x3E, 0); p[8]++; }
    v0 = (u32)sx16(rd16(p + 0x3E)); a2 = 0x80;
    if ((s32)v0 < 0x10F) goto colour;
    v0 = p[0xA] + 14; v1 = v0 & 0xFF; p[0xA] = v0;
    a2 = v1 < 0x81 ? 0x80 - v1 : 0; goto colour;
m5:
    v1 = rd16(p + 0x44); v0 = rd16(p + 0x46); v1 += v0; wr16(p + 0x44, v1);
    v0 = rd16(p + 0x3E); v0 += v1; wr16(p + 0x3E, v0);
    if (sx16(rd16(p + 0x44)) < 0x82) p[0xA]++;
    if (p[0xA] >= 8) { p[0xA] = 8; p[8]++; }
    v1 = 8 - p[0xA]; a2 = v1 << 4; goto colour;
m6:
    v0 = rd16(p + 0x44); v1 = rd16(p + 0x46); v0 += v1; wr16(p + 0x44, v0);
    v1 = rd16(p + 0x3E); v1 += v0; wr16(p + 0x3E, v1); a2 = 0x80;
    if (sx16(v1) <= 0x800) goto colour;
    v0 = p[0xA] + 10; v1 = v0 & 0xFF; p[0xA] = v0;
    a2 = v1 < 0x81 ? 0x80 - v1 : 0;
    if (!a2 && mutant != 4) { wr16(p + 0x3E, 0); p[8]++; }
colour:
    wr32(p + 0x40, (a2 << 8) | 0x02000000 | a2 | (a2 << 16));
    wr32(p + 0x18, 0x1000); wr32(p + 0x20, 0x1000); wr32(p + 0x28, 0x1000);
    wr32(p + 0x1C, 0); wr32(p + 0x24, 0); wr32(p + 0x2C, 0); wr32(p + 0x30, 0); wr32(p + 0x34, 0);
    v0 = rd16(p + 0x3E);
    if (mutant != 3) { wr16(p + 0x28, v0); wr16(p + 0x20, v0); wr16(p + 0x18, v0); }
    p[0xB]++;
    call->angle = (u32)p[0xB] << 7; call->off = REC + 0x18; call->calls = 1;
    memcpy(call->matrix, p + 0x18, 32);
    wr32(p + 0x30, 0x5A17C0DEu);
}

static u32 killed[5], cases;
static void run_case(u32 mode, u32 size, u32 speed, u32 accel, u32 timer, u32 angle, u32 state,
                     int literal, u32 colour, u32 out_size, u32 out_state, u32 out_timer) {
    u8 *p = initial + REC;
    Call want, bad;
    u8 scratch[0x400];
    u32 gte_before[64], gte_after[64];
    memset(p - 16, 0xBC, 0x100);
    /* PS1-layout: mode +3, state +8, timer/angle +0xA/B, size +0x3E, speed/accel +0x44/46. */
    p[3] = mode; p[8] = state; p[0xA] = timer; p[0xB] = angle;
    wr16(p + 0x3E, size); wr16(p + 0x44, speed); wr16(p + 0x46, accel);
    memcpy(expected, initial, sizeof(expected)); model(expected, &want, 0);
    if (literal) {
        u8 packed[4]; wr32(packed, colour);
        FT_CHECK(memcmp(expected + REC + 0x40, packed, 4) == 0);
        FT_CHECK(rd16(expected + REC + 0x3E) == out_size);
        FT_CHECK(expected[REC + 8] == out_state);
        FT_CHECK(expected[REC + 0xA] == out_timer);
        FT_CHECK(want.angle == (s32)(((angle + 1) & 0xFF) * 128));
    }
    memcpy(ps1ram, initial, sizeof(initial)); memcpy(scratch, g_scratch, sizeof(scratch));
    pc_gte_get_regs(gte_before);
    memset(&got, 0, sizeof(got)); Effect_scale_step_fade((struct ScaleFadeRecord *)(ps1ram + REC));
    FT_CHECK(memcmp(ps1ram, expected, sizeof(expected)) == 0);
    FT_CHECK(memcmp(&got, &want, sizeof(want)) == 0);
    FT_CHECK(memcmp(scratch, g_scratch, sizeof(scratch)) == 0);
    pc_gte_get_regs(gte_after);
    FT_CHECK(memcmp(gte_before, gte_after, sizeof(gte_before)) == 0);
    for (int m = 1; m < 5; m++) if (!killed[m]) {
        memcpy(flawed, initial, sizeof(flawed)); model(flawed, &bad, m);
        killed[m] = memcmp(flawed, expected, sizeof(expected)) != 0 || memcmp(&bad, &want, sizeof(want)) != 0;
    }
    cases++;
}
void functest_Effect_scale_step_fade(void) {
    static const u32 scales[] = {0, 99, 100, 255, 256, 270, 271, 1024, 1025, 2048, 2049, 32767, 32768, 65535};
    static const u32 velocities[] = {0, 1, 129, 130, 32767, 32768, 65535};
    memset(initial, 0x39, sizeof(initial)); memset(killed, 0, sizeof(killed)); cases = 0;
    ft_hook_RotMatrixY = rotate;
    run_case(0, 300, 0, 0, 0, 255, 0, 1, 0x02808080, 300, 0, 0);
    run_case(0, 99, 0, 0, 0, 0, 255, 1, 0xFFFFFF9C, 0, 0, 0);
    run_case(1, 200, 0, 0, 0, 0, 0, 1, 0x02646464, 200, 0, 0);
    run_case(2, 271, 1, 0, 120, 0, 0, 1, 0x02000000, 272, 0, 134);
    run_case(4, 1024, 0, 0, 0, 0, 0, 1, 0x02808080, 1024, 0, 0);
    run_case(5, 300, 129, 0, 7, 0, 0, 1, 0x02000000, 429, 1, 8);
    run_case(6, 2049, 0, 0, 118, 0, 0, 1, 0x02000000, 0, 1, 128);
    run_case(5, 0, 129, 0, 255, 255, 255, 1, 0x02808080, 129, 255, 0);
    run_case(6, 2049, 0, 0, 250, 0, 255, 1, 0x027C7C7C, 2049, 255, 4);
    run_case(1, 32768, 1, 0, 0, 0, 255, 1, 0x02808080, 0, 0, 0);
    run_case(6, 2048, 0, 0, 118, 0, 0, 1, 0x02808080, 2048, 0, 118);
    for (u32 mode = 0; mode < 16; mode++) for (u32 i = 0; i < sizeof(scales)/sizeof(scales[0]); i++)
        for (u32 j = 0; j < sizeof(velocities)/sizeof(velocities[0]); j++)
            run_case(mode | 0xA0, scales[i], velocities[j], (j & 1) ? 1 : 65535, (i * 17) & 255, 255, 255, 0, 0, 0, 0, 0);
    for (u32 i = 0; i < 4096; i++) run_case(rnd(), rnd(), rnd(), rnd(), rnd(), rnd(), rnd(), 0, 0, 0, 0, 0);
    ft_hook_RotMatrixY = NULL;
    for (int m = 1; m < 5; m++) FT_CHECK(killed[m]);
    printf("Effect_scale_step_fade: %u cases, six fade rules, four mutants killed\n", cases);
}
