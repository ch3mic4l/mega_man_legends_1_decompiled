/* DATA-OK: patterned synthetic record, child, descriptor table and HUD rows; offsets read from the asm.
 * Asm 8010556C(rec): halves +0x54 = +0x58 = 0, +0 |= 0x42; Table_lookup_entry_stage(rec, 0); 0x02000200 at +0x158, word
 * 0x200 at +0x15C, words +0x64/+0x70/+0x74 = 0, +0x78 = D_80117ACC; Chase_init(rec + 0x334, 0, -0x60); then
 * from descriptor (D_80098844)[+2]: +0x73 = byte 0xA, halves +0x6E/+0xB0/+0xB2 = byte 8 << 6, halves +0x358 and
 * +0x35A = byte 0xB << 4 (read twice, after the +0x6E store); +8 = 1, +9 = 0, half +0x15E = 0, pads +0x186 + 8i =
 * 0x4210, +0x363 |= 4, +0xAC = +0xAD = 3; Actor_anim_select_no_yaw_pose(rec, 3, 0), Actor_pose_build_yaw(rec), child = Pool_take_class20_actor();
 * the child's fields from +0x56, +0x01 and the halves +0x180..+0x184; +0xC = child +1; the sub-record stores at
 * +0x2E8; Hud_row_take(rec, 0, 0, 0x60, 0x2C786060) runs for real. A NULL child skips the child stores and +0xC
 * reads PS1 RAM byte 1 (seeded, byte 0 kept different). Each case ends with a whole-RAM compare. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include "memmap.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
void st19__St19_init_eight_point_actor(u8 *);
#define REC 0x140000u
#define CHILD 0x144000u
#define TB 0x149000u      /* the table D_80098844 points at: 256 descriptor addresses */
#define DESC 0x14A000u    /* 256 descriptors of 16 bytes */
#define DW 0x98844u       /* D_80098844 */
#define DATA_7ACC 0x117ACCu /* D_80117ACC (masked) */
#define HUD 0xBBDC0u      /* Hud rows 2..4 (0x24 bytes each) */
#define CNT 0x98AF0u      /* Hud_rows_taken, the count of rows taken */
static u8 expected[sizeof(StgRec)], expected_child[0x60], expected_hud[3 * 0x24];
static unsigned calls;
static u8 late_idx, late_363, late_01, child_01;
static u16 late_56, late_pos[3];
static int alias; /* the descriptor is the record itself at +0x63: byte 0xB is the low byte of +0x6E */
static int null_child; /* Pool_take_class20_actor returns NULL */
static u8 *img; /* the whole of PS1 RAM as it must be after the call */
static void snapshot(void) {
    FT_CHECK(memcmp(ps1ram + REC, expected, sizeof(expected)) == 0);
    FT_CHECK(memcmp(ps1ram + CHILD, expected_child, sizeof(expected_child)) == 0);
    FT_CHECK(memcmp(ps1ram + HUD, expected_hud, sizeof(expected_hud)) == 0);
}
static void put16(u8 *p, unsigned off, u16 v) { memcpy(p + off, &v, 2); }
static void put32(u8 *p, unsigned off, u32 v) { memcpy(p + off, &v, 4); }
static void poke(unsigned off, u8 v) { expected[off] = ps1ram[REC + off] = v; }
static void poke16(unsigned off, u16 v) { put16(expected, off, v); put16(ps1ram, REC + off, v); }
/* the stores between Chase_init and Actor_anim_select_no_yaw_pose */
static void mid_stores(void) {
    u8 d8, dA, dB;
    u16 m;
    unsigned i;
    /* the descriptor bytes as the asm reads them (+0x6E is stored before byte 0xB is read) */
    d8 = alias ? expected[0x6B] : ps1ram[DESC + late_idx * 16u + 8];
    dA = alias ? expected[0x6D] : ps1ram[DESC + late_idx * 16u + 0xA];
    expected[0x73] = dA;
    m = (u16)(d8 << 6);
    put16(expected, 0x6E, m); put16(expected, 0xB0, m); put16(expected, 0xB2, m);
    dB = alias ? (u8)m : ps1ram[DESC + late_idx * 16u + 0xB];
    put16(expected, 0x358, (u16)(dB << 4)); put16(expected, 0x35A, (u16)(dB << 4));
    expected[8] = 1; expected[9] = 0; put16(expected, 0x15E, 0);
    for (i = 0; i < 8; i++) put16(expected, 0x186 + i * 8, 0x4210);
    expected[0x363] = (u8)(late_363 | 4);
    expected[0xAC] = 3; expected[0xAD] = 3;
}
static long long call(int kind, long long a, long long b, long long c) {
    const long long rec = (long long)(uintptr_t)(ps1ram + REC);
    if (calls == 2) mid_stores();
    snapshot();
    if (calls == 0) {
        FT_CHECK(kind == FTG_F9C4 && a == rec && b == 0 && c == 0);
        put32(expected, 0x158, 0x02000200u); put32(expected, 0x15C, 0x200u);
        put32(expected, 0x64, 0); put32(expected, 0x70, 0); put32(expected, 0x74, 0);
        put32(expected, 0x78, PS1_KSEG0_BASE + DATA_7ACC);
    } else if (calls == 1) {
        FT_CHECK(kind == FTG_6478 && a == (long long)(uintptr_t)(ps1ram + REC + 0x334) && b == 0 &&
                 c == (long long)(u32)-0x60);
        /* byte +2, the descriptor and byte +0x363 are read after this call */
        poke(2, late_idx); poke(0x363, late_363);
        if (alias) { put32(ps1ram, TB + late_idx * 4u, PS1_KSEG0_BASE + REC + 0x63); put32(img, TB + late_idx * 4u, PS1_KSEG0_BASE + REC + 0x63); }
    } else if (calls == 2) {
        FT_CHECK(kind == FTG_2304 && a == rec && b == 3 && c == 0);
    } else {
        FT_CHECK(calls == 3 && kind == FTG_346C && a == rec && b == 0 && c == 0);
    }
    calls++;
    return 0;
}
static long long hit(int kind, long long a, long long b, long long c) {
    unsigned i;
    FT_CHECK(calls == 4 && kind == FTG_ST08_31418 && a == 0 && b == 0 && c == 0);
    snapshot();
    /* +0x56, +0x01, the halves +0x180..+0x184 and the child's +0x01 are read after this call */
    poke16(0x56, late_56); poke(1, late_01);
    for (i = 0; i < 3; i++) poke16(0x180 + i * 2, late_pos[i]);
    calls++;
    if (null_child) return 0;
    expected_child[1] = ps1ram[CHILD + 1] = child_01;
    return (long long)(uintptr_t)(ps1ram + CHILD);
}
void functest_st19_St19_init_eight_point_actor(void) {
    static const u8 vals[] = {0, 1, 0x7F, 0x80, 0xFF};
    static const u16 halves[] = {0, 1, 0x7FFF, 0x8000, 0xFFFF};
    static const u8 low1[] = {0x5A, 0xA5, 0x80, 0xFF, 0x01}; /* PS1 RAM byte 1 for a NULL child */
    /* the HUD: count and the mode bytes of rows 2..4 (0 = free) */
    static const struct { u32 cnt; u8 modes[3]; } huds[] = {
        {0, {0, 0, 0}}, {1, {3, 0, 0}}, {2, {3, 1, 0}}, {0, {2, 3, 1}}, {3, {0, 0, 0}}, {0xFFFFFFFFu, {0, 0, 0}}};
    static u8 saved[sizeof(expected)], saved_child[sizeof(expected_child)], saved_hud[sizeof(expected_hud)];
    static u8 saved_tb[0x400], saved_desc[0x1000];
    u32 saved_dw, saved_cnt, saved_cnt_now;
    u8 saved_low[2];
    FtGenHook *saved_hook = ft_gen_hook, *saved_hit = ft_hook_st08_hit;
    unsigned n, h, k, i;
    img = malloc(PS1_RAM_SIZE);
    FT_CHECK(img != NULL);
    if (img == NULL) return;
    memcpy(saved, ps1ram + REC, sizeof(saved)); memcpy(saved_child, ps1ram + CHILD, sizeof(saved_child));
    memcpy(saved_hud, ps1ram + HUD, sizeof(saved_hud));
    memcpy(saved_tb, ps1ram + TB, sizeof(saved_tb)); memcpy(saved_desc, ps1ram + DESC, sizeof(saved_desc));
    memcpy(&saved_dw, ps1ram + DW, 4); memcpy(&saved_cnt, ps1ram + CNT, 4); memcpy(saved_low, ps1ram, 2);
    put32(ps1ram, DW, PS1_KSEG0_BASE + TB);
    ft_gen_hook = call; ft_hook_st08_hit = hit;
    for (n = 0; n < 2; n++) for (h = 0; h < sizeof(huds) / sizeof(huds[0]); h++) for (k = 0; k < 2 * sizeof(vals); k++) {
        const unsigned v = k % 5;
        u32 cnt = huds[h].cnt;
        int row = -1;
        alias = k >= 5;
        null_child = n == 1;
        for (i = 0; i < 256; i++) put32(ps1ram, TB + i * 4, PS1_KSEG0_BASE + DESC + i * 16);
        for (i = 0; i < 0x1000; i++) ps1ram[DESC + i] = (u8)(i * 13 + h * 3 + k);
        late_idx = (u8)(k * 50 + h * 3 + 1); late_363 = vals[(v + h) % 5]; late_01 = vals[(v + 1) % 5];
        child_01 = vals[(v + 2 + h) % 5]; late_56 = halves[(v + h) % 5];
        for (i = 0; i < 3; i++) late_pos[i] = halves[(v + i + 2 * h) % 5];
        for (i = 0; i < sizeof(expected); i++) expected[i] = (u8)(i * 37 + h * 11 + k * 5 + 3);
        for (i = 0; i < sizeof(expected_child); i++) expected_child[i] = (u8)(i * 29 + h * 7 + k + 0x40);
        for (i = 0; i < sizeof(expected_hud); i++) expected_hud[i] = (u8)(i * 23 + h * 5 + k + 0x11);
        for (i = 0; i < 3; i++) expected_hud[i * 0x24] = huds[h].modes[i];
        expected[2] = (u8)(late_idx ^ 0x5A); expected[0x363] = (u8)(late_363 ^ 0x21);
        expected[1] = (u8)(late_01 ^ 0x33);
        memcpy(ps1ram + REC, expected, sizeof(expected)); memcpy(ps1ram + CHILD, expected_child, sizeof(expected_child));
        memcpy(ps1ram + HUD, expected_hud, sizeof(expected_hud)); memcpy(ps1ram + CNT, &cnt, 4);
        ps1ram[1] = low1[(v + h) % 5]; ps1ram[0] = (u8)(ps1ram[1] ^ 0x3C);
        memcpy(img, ps1ram, PS1_RAM_SIZE);
        /* the stores before the first call */
        put16(expected, 0x54, 0); put16(expected, 0x58, 0); expected[0] |= 0x42;
        calls = 0;
        st19__St19_init_eight_point_actor(ps1ram + REC);
        FT_CHECK(calls == 5);
        /* the child (a NULL child is not written) */
        if (!null_child) {
            expected_child[0] = 1; expected_child[2] = 0x40; expected_child[3] = 0;
            expected_child[4] = 0; expected_child[5] = 0;
            put16(expected_child, 0x56, late_56);
            expected_child[0xC] = late_01; expected_child[0xD] = expected_child[0xE] = expected_child[0xF] = 0;
            for (i = 0; i < 3; i++) {
                put16(expected_child, 0x14 + i * 2, late_pos[i]);
                put32(expected_child, 0x1C + i * 4, (u32)(s32)(s16)late_pos[i] * 0x10000u);
            }
        }
        /* back on the record and its sub-record at +0x2E8; +0xC is the child's +1 (PS1 address 1 when NULL) */
        expected[0xC] = null_child ? ps1ram[1] : child_01;
        put32(expected, 0x78, PS1_KSEG0_BASE + DATA_7ACC);
        expected[0x364] = 0x14; expected[0x368] = 0xC; expected[0x369] = 8;
        put16(expected, 0x354, 0xF0); put16(expected, 0x350, 0); put16(expected, 0x352, 0);
        expected[0x366] = 0; expected[0x36A] = 0; put16(expected, 0x356, 0x68); expected[0x367] = 0;
        put32(expected, 0x314, 0); put32(expected, 0x31C, 0); put32(expected, 0x324, 0);
        expected[0x365] = 0;
        put32(expected, 0x32C, 0); put32(expected, 0x2F0, 0); put32(expected, 0x2E8, 0); put32(expected, 0x2EC, 0);
        put16(expected, 0x35C, 0);
        /* Hud_row_take(rec, 0, 0, 0x60, 0x2C786060): the first free row of 2..4 unless the count is 3 or more */
        if (cnt < 3) for (i = 0; i < 3; i++) if (huds[h].modes[i] == 0) { row = (int)i; break; }
        if (row >= 0) {
            u8 *r = expected_hud + row * 0x24;
            put16(r, 0x18, 0); put16(r, 0x1A, 0);
            r[0] = 3; r[0xD] = 1; r[0xC] = 0x60; /* PS1-layout */
            put32(r, 0x10, 0x2C786060u); put32(r, 0x20, PS1_KSEG0_BASE + REC);
            cnt++;
        }
        memcpy(&saved_cnt_now, ps1ram + CNT, 4);
        FT_CHECK(saved_cnt_now == cnt);
        snapshot();
        memcpy(img + REC, expected, sizeof(expected)); memcpy(img + CHILD, expected_child, sizeof(expected_child));
        memcpy(img + HUD, expected_hud, sizeof(expected_hud)); memcpy(img + CNT, &cnt, 4);
        FT_CHECK(memcmp(ps1ram, img, PS1_RAM_SIZE) == 0);
    }
    ft_gen_hook = saved_hook; ft_hook_st08_hit = saved_hit;
    memcpy(ps1ram + DW, &saved_dw, 4); memcpy(ps1ram + CNT, &saved_cnt, 4); memcpy(ps1ram, saved_low, 2);
    memcpy(ps1ram + REC, saved, sizeof(saved)); memcpy(ps1ram + CHILD, saved_child, sizeof(saved_child));
    memcpy(ps1ram + HUD, saved_hud, sizeof(saved_hud));
    memcpy(ps1ram + TB, saved_tb, sizeof(saved_tb)); memcpy(ps1ram + DESC, saved_desc, sizeof(saved_desc));
    free(img);
    img = NULL;
}
