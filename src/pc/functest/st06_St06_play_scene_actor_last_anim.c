/* DATA-OK: synthetic PS1-layout record and four-byte animation rows.
 * st06 St06_play_scene_actor_last_anim (232 B asm, MATCHING; m7-stgapply68 r1): lbu +9 (f09); zero: lbu +8 (f08), row = St06_scene_actor_anim_rows + f08 * 4,
 * 22A8(rec, row[0], row[1]), then lbu +9 again (after the call), +1, sb +9. Nonzero: 8 bytes +0x14 -> +0x2C, 16 bytes
 * +0x1C -> +0x34, 8 bytes +0x54 -> +0x5C, then 2488(rec). Both paths end with C8CC(rec, 0x30, 0x200, 0).
 * The callees rewrite the record (f09 too), so the reload after 22A8 shows; complete images at each call check order. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>

void st06__St06_play_scene_actor_last_anim(StgRec *);
extern u8 St06_scene_actor_anim_rows[];
#define WIN 0x200
static u8 *active, expected[WIN], table[1024];
static struct { int kind; long long b, c; u8 image[WIN]; } calls[3];
static unsigned count, cursor, mode;
static void effects(u8 *p) {
    unsigned i;
    if (mode == 0) return;
    for (i = 0; i < WIN; i++) p[i] ^= (u8)(i * 17 + mode * 31);
    p[9] = (u8)(mode == 3 ? 255 : mode * 90); /* PS1-layout */
}
static void emit(int kind, long long b, long long c) {
    FT_CHECK(count < 3);
    if (count >= 3) return;
    calls[count].kind = kind; calls[count].b = b; calls[count].c = c;
    memcpy(calls[count++].image, expected, WIN);
    effects(expected);
}
static long long call(int kind, long long a, long long b, long long c) {
    FT_CHECK(cursor < count);
    if (cursor >= count) return 0;
    FT_CHECK(kind == calls[cursor].kind && (u8 *)(intptr_t)a == active && b == calls[cursor].b && c == calls[cursor].c);
    FT_CHECK(memcmp(active, calls[cursor].image, WIN) == 0);
    FT_CHECK(memcmp(St06_scene_actor_anim_rows, table, sizeof table) == 0);
    effects(active); cursor++;
    return 0;
}
void functest_st06_St06_play_scene_actor_last_anim(void) {
    u8 saved[WIN], saved_table[sizeof table];
    FtGenHook *oldhook = ft_gen_hook;
    unsigned state, row, i;
    active = ps1ram + 0x140000;
    memcpy(saved, active, WIN); memcpy(saved_table, St06_scene_actor_anim_rows, sizeof table);
    for (i = 0; i < sizeof table; i++) table[i] = (u8)(i * 73 + (i / 4) * 31 + 17);
    memcpy(St06_scene_actor_anim_rows, table, sizeof table); ft_gen_hook = call;
    for (state = 0; state < 256; state++) for (row = 0; row < (state == 0 ? 256u : 1u); row++)
        for (mode = 0; mode < 4; mode++) {
            for (i = 0; i < WIN; i++) expected[i] = (u8)(i * 37 + state * 13 + row + mode);
            expected[8] = state == 0 ? (u8)row : (u8)(state * 13); expected[9] = (u8)state;
            memcpy(active, expected, WIN); count = cursor = 0;
            if (state == 0) {
                emit(FTG_22A8, table[expected[8] * 4], table[expected[8] * 4 + 1]);
                expected[9] = (u8)(expected[9] + 1);
            } else {
                memcpy(expected + 0x2C, expected + 0x14, 8); memcpy(expected + 0x34, expected + 0x1C, 16);
                memcpy(expected + 0x5C, expected + 0x54, 8); emit(FTG_2488, 0, 0);
            }
            emit(FTG_C8CC, 0x30, 0x200);
            st06__St06_play_scene_actor_last_anim((StgRec *)active);
            FT_CHECK(cursor == count && memcmp(active, expected, WIN) == 0);
        }
    ft_gen_hook = oldhook;
    memcpy(active, saved, WIN); memcpy(St06_scene_actor_anim_rows, saved_table, sizeof table);
}
