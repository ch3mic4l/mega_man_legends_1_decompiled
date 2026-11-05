/* DATA-OK: synthetic inputs. Asm 3400..346C clears the listed sub halfwords
 * (C=-1), loads unsigned table[rec[2]][A] into sub[8], clears words 28/2C,
 * calls 6478(sub+30,0,0). Then flag bit 2, F9C4(rec,0), attributes, reload
 * table[rec[2]][C]<<4 to 6E/B0/B2, 78=8011B054, bytes 8..B=1,0,0,0.
 * No conditional branches. The reset double changes rec[2] to prove the
 * second table lookup reloads its index, and decoy entries expose bad indices. */
#include "st17_fixture.h"
void st17__func_801033E4(StgRec *, s32 *);
static unsigned index_value, scaled_byte;
static long long call(int kind, long long a, long long b, long long c) {
    if (f_phase == 0) {
        FT_CHECK(kind == FTG_6478);
        f_args(a, b, c, F_BLK + 0x30, 0, 0);
        f_expected[0] |= 2;
    } else {
        FT_CHECK(kind == FTG_F9C4 && f_phase == 1);
        f_args(a, b, c, 0, 0, 0);
        f_both8(2, (u8)(index_value ^ 255));
        f_put32(0x158, 0x02000200);
        f_put32(0x15c, 0x42100200);
        f_expected[0xad] = 255;
        f_put32(0x64, 0);
        f_expected[0xac] = 0;
        f_put16(0x44, 0); f_put16(0x46, 0); f_put16(0x48, 0);
        f_put32(0x78, PS1_A(ps1ram + 0x11b054));
        f_expected[8] = 1;
        f_expected[9] = f_expected[10] = f_expected[11] = 0;
        f_put16(0x6e, (u16)(scaled_byte << 4));
        f_put16(0xb0, (u16)(scaled_byte << 4));
        f_put16(0xb2, (u16)(scaled_byte << 4));
    }
    f_phase++;
    return 0;
}
void functest_st17_func_801033E4(void) {
    static const unsigned clear[] = {4, 0xe, 0x10, 0xa, 0x18, 0x16, 0x14, 0x12, 0x1a, 0x1c, 0x1e, 0x24, 0x22, 0x20};
    u32 saved_table;
    memcpy(&saved_table, ps1ram + 0x98844, 4);
    f_save(call);
    for (unsigned i = 0; i < 256; i++) {
        index_value = i; scaled_byte = i ^ 0xa5;
        f_seed(i);
        f_both8(0, (u8)i); f_both8(2, (u8)i);
        for (unsigned j = 0; j < 256; j++) f_both32(F_TAB + 4 * j, PS1_A(f_ptr(F_DESC + 0x40)));
        f_both32(F_TAB + 4 * i, PS1_A(f_ptr(F_DESC)));
        f_both32(F_TAB + 4 * (i ^ 255), PS1_A(f_ptr(F_DESC + 0x20)));
        f_both8(F_DESC + 0xa, (u8)i);
        f_both8(F_DESC + 0x2c, (u8)scaled_byte);
        f_both8(F_DESC + 0x4a, (u8)(i ^ 255));
        f_both8(F_DESC + 0x4c, (u8)(scaled_byte ^ 255));
        u32 table = PS1_A(f_ptr(F_TAB));
        memcpy(ps1ram + 0x98844, &table, 4);
        for (unsigned j = 0; j < sizeof clear / sizeof clear[0]; j++) f_put16(F_BLK + clear[j], 0);
        f_put16(F_BLK + 0xc, 0xffff);
        f_put16(F_BLK + 8, (u16)i);
        f_put32(F_BLK + 0x28, 0); f_put32(F_BLK + 0x2c, 0);
        st17__func_801033E4((StgRec *)f_ptr(0), (s32 *)f_ptr(F_BLK));
        FT_CHECK(f_phase == 2);
        f_check();
        FT_CHECK(memcmp(ps1ram + 0x98844, &table, 4) == 0);
    }
    f_restore();
    memcpy(ps1ram + 0x98844, &saved_table, 4);
}
