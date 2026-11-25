/* DATA-OK: test fixtures, not game data. The offsets are read off the asm; the record bytes and values are made up. */
/* Equivalence test of st17 func_80105CF8 (src/ovl/st17/text_80105A0C.c, 12 B, MATCHING; the C symbol of the PC build is
 * st17__func_80105CF8). The expectation comes from the original asm: `andi a1, a1, 0x3FF; jr ra; sh a1, 0x94(a0)`: the
 * halfword at +0x94 of the record becomes value & 0x3FF, and no other byte of the record changes. */
#include "functest.h"

#include "common.h"
#include "ovl/stgrec.h"

#include <string.h>

void st17__func_80105CF8(StgRec *rec, s32 value);

#define LEN 0x100u

static u8 rec_bytes[LEN] __attribute__((aligned(8)));
static u8 want[LEN];

void functest_st17_func_80105CF8(void) {
    static const s32 fixed[] = {0, 1, 0x3FF, 0x400, 0x7FF, -1, -0x400, 0x7FFFFFFF, -0x7FFFFFFF - 1, 0x12345, 0xFFFF, 0x8000};
    unsigned c;

    for (c = 0; c < 400; c++) {
        s32 value = c < sizeof(fixed) / sizeof(fixed[0]) ? fixed[c] : (s32)(c * 0x9E3779B1u);
        unsigned i;
        u16 h;

        for (i = 0; i < LEN; i++) rec_bytes[i] = (u8)(i * 7 + c * 13 + 0x5A);
        memcpy(want, rec_bytes, LEN);
        h = (u16)((u32)value & 0x3FFu);
        memcpy(want + 0x94, &h, 2);
        st17__func_80105CF8((StgRec *)rec_bytes, value);
        FT_CHECK(memcmp(rec_bytes, want, LEN) == 0);
    }
}
