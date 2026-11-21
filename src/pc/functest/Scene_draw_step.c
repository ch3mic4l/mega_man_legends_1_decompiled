/* DATA-OK: synthetic scene slots, matrices and clock answers, no game data.
 * Oracle follows Scene_draw_step.s: two matrix loads, mode-selected map draw,
 * 32 filtered slots with RTPS, player MVMVA, block copies and two timers.
 * Call boundaries compare RAM, scratchpad, all GTE registers and arguments.
 * The map double changes the matrix to expose a missing second load. */
#include "functest.h"
#include "common.h"
#include "gte.h"
#include "gte_state.h"
#include "runtime.h"
#include <string.h>
#include <stdint.h>
void Scene_draw_step(void);
void __real_Map_window_draw(void);
void __real_Map_draw_tiles(void);
void __real_Map_draw_visible_models(void);
void __real_Effect_draw_radial_mesh(s32, s32, s32, s32);
s32 (*ft_scene_vsync)(s32);
enum { SYNC, MAP1, MAP2, RING, END };
typedef struct {
    u32 kind, args[4], timers[3], flags[2], gte[64];
    u8 sp[PS1_SCRATCH_SIZE];
} Call;
static Call calls[40];
static u8 saved[PS1_RAM_SIZE], expected[PS1_RAM_SIZE];
static u8 saved_sp[PS1_SCRATCH_SIZE], expected_sp[PS1_SCRATCH_SIZE];
static u32 saved_gte[64], expected_gte[64];
static u32 count, cursor, tick, ticks[4], seed = 0x238B4;
static int active, modeling;
static u32 rng(void) { seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5; return seed; }
static u32 rd(const void *p) { u32 x; memcpy(&x, p, 4); return x; }
static void wr(void *p, u32 x) { memcpy(p, &x, 4); }
static u32 event(u32 kind, s32 a, s32 b, s32 c, s32 d) {
    Call actual, *wanted;
    memset(&actual, 0, sizeof actual);
    actual.kind = kind;
    actual.args[0] = a; actual.args[1] = b; actual.args[2] = c; actual.args[3] = d;
    memcpy(actual.timers, ps1ram + 0xD9BE4, 12);
    actual.flags[0] = rd(ps1ram + 0x98A08); actual.flags[1] = rd(ps1ram + 0x989AC);
    pc_gte_get_regs(actual.gte); memcpy(actual.sp, g_scratch, sizeof actual.sp);
    if (modeling) { FT_CHECK(count < 40); if (count < 40) calls[count++] = actual; }
    else {
        FT_CHECK(cursor < count);
        if (cursor < count) {
            wanted = &calls[cursor++];
            FT_CHECK(memcmp(&actual, wanted, sizeof actual) == 0);
            /* Only the two flags and timer words change RAM before a callee. */
            memcpy(expected + 0xD9BE4, wanted->timers, 12);
            wr(expected + 0x98A08, wanted->flags[0]); wr(expected + 0x989AC, wanted->flags[1]);
            FT_CHECK(memcmp(ps1ram, expected, PS1_RAM_SIZE) == 0);
        }
    }
    if (kind == MAP1 || kind == MAP2) {
        /* The callee can change the matrix that the caller must reload. */
        wr(g_scratch + 0x1C, 19); wr(g_scratch + 0x20, (u32)-29); wr(g_scratch + 0x24, 1000);
    }
    return kind == SYNC ? ticks[tick++ % 4] : 0;
}
void Map_window_draw(void) { if (active) event(MAP1, 0,0,0,0); else __real_Map_window_draw(); }
void Map_draw_tiles(void) { if (active) event(MAP2, 0,0,0,0); else __real_Map_draw_tiles(); }
void Map_draw_visible_models(void) { if (active) event(END, 0,0,0,0); else __real_Map_draw_visible_models(); }
void Effect_draw_radial_mesh(s32 a, s32 b, s32 c, s32 d) {
    if (active) event(RING, a,b,c,d); else __real_Effect_draw_radial_mesh(a,b,c,d);
}
static s32 sync_hook(s32 mode) { FT_CHECK(mode == 1); return (s32)event(SYNC, mode,0,0,0); }
static void load_matrix(void) {
    unsigned i;
    for (i = 0; i != 8; ++i) pc_gte_ctc2(i, rd(g_scratch + 8 + i * 4));
}
static void model(void) {
    unsigned i;
    u32 start, xy, depth, slot, vz;
    if (rd(ps1ram + 0x98824)) return;
    wr(ps1ram + 0x98A08, 0); wr(ps1ram + 0x989AC, 0);
    g_scratch[0x75] = ps1ram[0xC0DE6];
    load_matrix(); memcpy(g_scratch + 0x1D0, ps1ram + 0x97C90, 32);
    start = event(SYNC, 1,0,0,0); wr(ps1ram + 0xD9BE4, start);
    event(g_scratch[0x75] == 1 ? MAP1 : MAP2, 0,0,0,0);
    wr(ps1ram + 0xD9BE8, (event(SYNC, 1,0,0,0) - rd(ps1ram + 0xD9BE4)) & 65535);
    load_matrix();
    for (i = 0; i < 32; ++i) {
        slot = 0x9CF88 + i * 268;
        if (ps1ram[slot+2] != 51 || !(ps1ram[slot] & 1) || ps1ram[slot+3] != 254) continue;
        pc_gte_mtc2(0, rd(ps1ram + slot + 172)); pc_gte_mtc2(1, rd(ps1ram + slot + 176));
        pc_gte_cmd(0x180001);
        xy = pc_gte_mfc2(14); depth = pc_gte_mfc2(7);
        if ((s32)depth > 0) event(RING, (s16)xy, (s16)(xy >> 16), ps1ram[slot+10]*2, ps1ram[slot+11]*2);
    }
    pc_gte_mtc2(0, rd(ps1ram + 0xB51C4));
    /* VZ's high half is ignored by the GTE write. */
    vz = ps1ram[0xB51C8] | (u32)ps1ram[0xB51C9] << 8;
    pc_gte_mtc2(1, vz); pc_gte_cmd(0x480012);
    for (i = 0; i < 3; ++i) wr(g_scratch + 0x1B8 + i * 4, pc_gte_mfc2(25+i));
    wr(g_scratch + 0x7C, ps1ram[0xC4C48] ? 0 : 0x2000000);
    wr(g_scratch + 0x1BC, rd(g_scratch + 0x1C0) + 370);
    memcpy(g_scratch + 0x100, ps1ram + 0xC0DC0, 32);
    memcpy(g_scratch + 0x120, ps1ram + 0x97C90, 32);
    start = event(SYNC, 1,0,0,0); wr(ps1ram + 0xD9BE4, start);
    event(END, 0,0,0,0);
    wr(ps1ram + 0xD9BEC, (event(SYNC, 1,0,0,0) - rd(ps1ram + 0xD9BE4)) & 65535);
}
static void one(unsigned row) {
    unsigned i; s16 xyz[4]; u32 regs[64] = {0};
    memset(ps1ram, 0xA5, PS1_RAM_SIZE); memset(g_scratch, 0x5A, PS1_SCRATCH_SIZE);
    wr(ps1ram + 0x98824, row % 11 == 0 ? (1u << 31) : 0);
    ps1ram[0xC0DE6] = row % 4; ps1ram[0xC0DE7] = 0xFE;
    ps1ram[0xC4C48] = row % 2 ? 0x80 : 0;
    memset(g_scratch + 8, 0, 32);
    wr(g_scratch + 8, 4096); wr(g_scratch + 16, 4096); wr(g_scratch + 24, 4096);
    wr(g_scratch + 0x24, 500);
    regs[58] = 100; pc_gte_set_regs(regs);
    for (i = 0; i < 32; ++i) {
        u32 slot = 0x9CF88 + i*268;
        ps1ram[slot] = i % 5 ? 0x81 : 0x80;
        ps1ram[slot+2] = i % 7 ? 51 : 50; ps1ram[slot+3] = i % 3 ? 254 : 255;
        ps1ram[slot+10] = rng(); ps1ram[slot+11] = rng();
        xyz[0] = (s16)(rng()%2048-1024); xyz[1] = (s16)(rng()%2048-1024);
        xyz[2] = (i % 2 ? 2000 : -2000); xyz[3] = (s16)rng();
        memcpy(ps1ram + slot+172, xyz, 8);
    }
    xyz[0] = -300; xyz[1] = 700; xyz[2] = -900; memcpy(ps1ram + 0xB51C4, xyz, 6);
    for (i = 0; i < 4; ++i) ticks[i] = row % 2 ? (0x7FFFFFF0u + i*32) : (0xFFFFFFF0u + i*31);
    memcpy(saved, ps1ram, sizeof saved); memcpy(saved_sp, g_scratch, sizeof saved_sp); pc_gte_get_regs(saved_gte);
    modeling = 1; count = tick = 0; model();
    memcpy(expected, ps1ram, sizeof expected); memcpy(expected_sp, g_scratch, sizeof expected_sp); pc_gte_get_regs(expected_gte);
    memcpy(ps1ram, saved, sizeof saved); memcpy(g_scratch, saved_sp, sizeof saved_sp); pc_gte_set_regs(saved_gte);
    /* The event checker starts with the initial RAM image. */
    memcpy(expected, saved, sizeof expected);
    modeling = 0; cursor = tick = 0; active = 1; ft_scene_vsync = sync_hook;
    Scene_draw_step(); active = 0; ft_scene_vsync = 0;
    FT_CHECK(cursor == count);
    /* Final timer values are independently reconstructed, including unsigned wrap. */
    if (!rd(saved + 0x98824)) {
        wr(expected + 0x98A08, 0); wr(expected + 0x989AC, 0);
        wr(expected + 0xD9BE4, ticks[2]); wr(expected + 0xD9BE8, (ticks[1]-ticks[0]) & 65535);
        wr(expected + 0xD9BEC, (ticks[3]-ticks[2]) & 65535);
    }
    FT_CHECK(memcmp(ps1ram, expected, sizeof expected) == 0);
    FT_CHECK(memcmp(g_scratch, expected_sp, sizeof expected_sp) == 0);
    pc_gte_get_regs(regs); FT_CHECK(memcmp(regs, expected_gte, sizeof regs) == 0);
}
void functest_Scene_draw_step(void) {
    unsigned i; for (i = 0; i < 48; ++i) one(i);
    memcpy(ps1ram, saved, sizeof saved); memcpy(g_scratch, saved_sp, sizeof saved_sp); pc_gte_set_regs(saved_gte);
}
