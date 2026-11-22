/* DATA-OK: fixture offsets and values derived from the target instructions. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "memmap.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>

void st05__Title_setup_after_disc_load(StgRec *);
#define REC 0x1f0000u
#define TILE 0x137dc0u
#define PTR 0x0bc7f0u
static int calls;
static long long hook(int kind, long long a, long long b, long long c) {
    static const u32 off[] = {0, 0x28, 0x3c, 0x50, 0x64, 0x78};
    if (calls == 0) {
        u32 pos;
        memcpy(&pos, ps1ram + REC + 0x14, 4);
        FT_CHECK(kind == FTG_E6C0 && a == 0 && b == 0 && c == 0 && pos == 0);
    } else {
        u32 ptr;
        memcpy(&ptr, ps1ram + PTR, 4);
        FT_CHECK(calls <= 6 && kind == FTG_EAE8);
        if (calls <= 6) FT_CHECK((u8 *)(intptr_t)a == ps1ram + 0x12e7e8u + off[calls - 1]);
        FT_CHECK(ptr == PS1_KSEG0_BASE + 0x12e8e8u);
    }
    calls++;
    return 0;
}
static void word(u8 *p, u32 v) { memcpy(p, &v, 4); }
static void half(u8 *p, u16 v) { memcpy(p, &v, 2); }
void functest_st05_Title_setup_after_disc_load(void) {
    u8 saved_rec[0x180], saved_tile[0x40], saved_ptr[4], expected_rec[0x180], expected_tile[0x40];
    u8 saved_flag = ps1ram[TILE - 4];
    unsigned i, n;
    memcpy(saved_rec, ps1ram + REC, sizeof saved_rec);
    memcpy(saved_tile, ps1ram + TILE, sizeof saved_tile);
    memcpy(saved_ptr, ps1ram + PTR, sizeof saved_ptr);
    ft_gen_hook = hook; ft_st1a_wrap = 1;
    for (n = 0; n < 4; n++) {
        for (i = 0; i < sizeof expected_rec; i++) expected_rec[i] = (u8)(i * 31 + n * 47);
        for (i = 0; i < sizeof expected_tile; i++) expected_tile[i] = (u8)(i * 17 + n * 61);
        memcpy(ps1ram + REC, expected_rec, sizeof expected_rec);
        memcpy(ps1ram + TILE, expected_tile, sizeof expected_tile);
        calls = 0;
        st05__Title_setup_after_disc_load((StgRec *)(ps1ram + REC));
        FT_CHECK(calls == 7);
        FT_CHECK(ps1ram[TILE - 4] == 0);
        word(expected_rec + 0x14, 0);
        word(expected_rec + 0xa4, PS1_KSEG0_BASE + 0x12ee38u);
        expected_rec[8] = 1; expected_rec[10] = 0; expected_rec[11] = 0;
        word(expected_rec + 12, 0);
        for (i = 0; i < 2; i++) {
            u8 *p = expected_tile + 16 * i;
            p[3] = 3; p[4] = p[5] = p[6] = 8; p[7] = 0x62;
            half(p + 8, 0); half(p + 10, 0); half(p + 12, 320); half(p + 14, 240);
        }
        expected_tile[0x38] = 0;
        FT_CHECK(memcmp(ps1ram + REC, expected_rec, sizeof expected_rec) == 0);
        FT_CHECK(memcmp(ps1ram + TILE, expected_tile, sizeof expected_tile) == 0);
    }
    ft_st1a_wrap = 0; ft_gen_hook = NULL;
    ps1ram[TILE - 4] = saved_flag;
    memcpy(ps1ram + REC, saved_rec, sizeof saved_rec);
    memcpy(ps1ram + TILE, saved_tile, sizeof saved_tile);
    memcpy(ps1ram + PTR, saved_ptr, sizeof saved_ptr);
}
