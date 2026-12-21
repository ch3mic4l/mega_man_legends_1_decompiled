/* DATA-OK: synthetic records and tables. Expectations follow the st17 asm: a movement call,
 * signed-byte countdown reload and three allocation attempts at zero, or a decrement otherwise;
 * then four point copies to the stored effects, subtracting the table's unsigned Y byte. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "memmap.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>

void st17__St17_step_cursor_effect_group(u8 *);
#define REC 0x140000u
#define FX 0x150000u
#define SPAWN 0x151000u
#define TABLE 0x11BCC8u
#define SIZE 0x580u
static unsigned nr, na, nm, scenario;
static const unsigned draws[] = {7, 1, 2, 3};
static long long gen(int kind, long long a, long long b, long long c) {
    (void)a; (void)b; (void)c;
    if (kind == FTG_RAND) return draws[nr++];
    return 0;
}
static long long alloc_hook(int kind, long long a, long long b, long long c) {
    unsigned n = na++;
    (void)a; (void)b; (void)c;
    FT_CHECK(kind == FTG_31618);
    return scenario == 1 && n == 1 ? 0 : (long long)(intptr_t)(ps1ram + SPAWN + n * 0x80);
}
static void move(u8 *p, s32 x, s32 y, s32 z) {
    nm++;
    FT_CHECK(p == ps1ram + REC && x == -123 && y == 456 && z == -789);
}
static void put16(u8 *p, u16 v) { memcpy(p, &v, 2); }
static void put32(u8 *p, u32 v) { memcpy(p, &v, 4); }
void functest_st17_St17_step_cursor_effect_group(void) {
    static u8 saved_rec[SIZE], saved_fx[0x200], saved_spawn[0x180], saved_table[0xA0];
    u8 expected_rec[SIZE], expected_fx[0x200], expected_spawn[0x180];
    unsigned s, i;
    memcpy(saved_rec, ps1ram + REC, SIZE); memcpy(saved_fx, ps1ram + FX, 0x200);
    memcpy(saved_spawn, ps1ram + SPAWN, 0x180); memcpy(saved_table, ps1ram + TABLE, 0xA0);
    for (s = 0; s < 4; s++) {
        u8 *r = ps1ram + REC;
        memset(r, 0xA5, SIZE); memset(ps1ram + FX, 0xCD, 0x200);
        memset(ps1ram + SPAWN, 0xD6, 0x180); memset(ps1ram + TABLE, 0, 0xA0);
        put16(r + 0x44 /* PS1-layout */, (u16)-123); put16(r + 0x46 /* PS1-layout */, 456); put16(r + 0x48 /* PS1-layout */, (u16)-789);
        put16(r + 0x4E4, s < 2 ? 0 : s == 2 ? 1 : (u16)-32768); /* PS1-layout */
        for (i = 0; i < 15; i++) {
            put16(r + 0x180 + i*8, 0x1000 + i); /* PS1-layout */
            put16(r + 0x182 + i*8, i + 2); /* PS1-layout */
            put16(r + 0x184 + i*8, 0x3000 + i); /* PS1-layout */
            put16(r + 0x186 + i*8, 0x4000 + i); /* PS1-layout */
        }
        for (i = 0; i < 4; i++) {
            ps1ram[TABLE + 2*i] = 14-i*3; ps1ram[TABLE + 2*i+1] = 0xF0+i;
            put32(r + 0x504 + 4*i, PS1_KSEG0_BASE + FX + i*0x80); /* PS1-layout */
        }
        ps1ram[0x11BD48 + 7] = 0xFE;
        for (i = 0; i < 3; i++) ps1ram[0x11BD50 + i+1] = 2+i*4;
        memcpy(expected_rec, r, SIZE); memcpy(expected_fx, ps1ram + FX, 0x200);
        memcpy(expected_spawn, ps1ram + SPAWN, 0x180);
        put16(expected_rec + 0x4E4, s < 2 ? (u16)-2 : s == 2 ? 0 : 0x7FFF);
        for (i = 0; i < 4; i++) {
            unsigned idx = 14-i*3;
            memcpy(expected_fx + i*0x80 + 0x1C, r + 0x180 + idx*8, 6); /* PS1-layout */
            put16(expected_fx + i*0x80 + 0x1E, (u16)(idx + 2 - (0xF0+i)));
        }
        if (s < 2) for (i = 0; i < 3; i++) if (!(s == 1 && i == 1)) {
            u8 *p = expected_spawn + i*0x80;
            p[0] = 5; p[2] = 0x80; p[3] = 2; p[0xD] = 2;
            memcpy(p + 0x38, r + 0x180 + (2+i*4)*8, 8); /* PS1-layout */
        }
        nr = na = nm = 0; scenario = s;
        ft_gen_hook = gen; ft_hook_debris = alloc_hook; ft_hook_Actor_move_by_heading = move;
        st17__St17_step_cursor_effect_group(r);
        FT_CHECK(nm == 1 && nr == (s < 2 ? 4u : 0u) && na == (s < 2 ? 3u : 0u));
        FT_CHECK(memcmp(r, expected_rec, SIZE) == 0);
        FT_CHECK(memcmp(ps1ram + FX, expected_fx, 0x200) == 0);
        FT_CHECK(memcmp(ps1ram + SPAWN, expected_spawn, 0x180) == 0);
    }
    ft_gen_hook = NULL; ft_hook_debris = NULL; ft_hook_Actor_move_by_heading = NULL;
    memcpy(ps1ram + REC, saved_rec, SIZE); memcpy(ps1ram + FX, saved_fx, 0x200);
    memcpy(ps1ram + SPAWN, saved_spawn, 0x180); memcpy(ps1ram + TABLE, saved_table, 0xA0);
}
