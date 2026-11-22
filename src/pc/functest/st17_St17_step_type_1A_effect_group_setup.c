/* DATA-OK: synthetic inputs. Asm: byte A==0 sets C=0, sizes/colour, bit 2,
 * F9C4(rec,0), 22A8(rec,0,0), reload/increment A. Three outer passes of two
 * 31618() calls: non-NULL result gets bytes 0=1,2=1A,3=0,D=outer+1,C=rec[1].
 * On all paths, global C4C58==15 increments byte C. Every allocation mask
 * covers each NULL check in both directions; all state bytes and flag bytes
 * are exercised. Doubles change A and rec[1] to expose early cached reads. */
#include "st17_fixture.h"
void st17__St17_step_type_1A_effect_group_setup(StgRec *);
static unsigned state, alloc_mask, alloc_count, counter;
static long long call(int kind, long long a, long long b, long long c) {
    if (f_phase < 2) {
        FT_CHECK(kind == (f_phase == 0 ? FTG_F9C4 : FTG_22A8));
        f_args(a, b, c, 0, 0, 0);
        if (f_phase == 1) {
            f_both8(10, (u8)counter);
            f_expected[10]++;
        }
        f_phase++;
        return 0;
    }
    FT_CHECK(state == 0 && kind == FTG_31618 && a == 0 && b == 0 && c == 0);
    FT_CHECK(alloc_count < 6);
    f_check();
    unsigned n = alloc_count++;
    /* The allocator can affect the parent's owner byte before its reload. */
    f_both8(1, (u8)(counter + n * 31));
    f_phase++;
    if (n >= 6 || !(alloc_mask & (1u << n))) return 0;
    unsigned off = F_CHILD + n * 0x100;
    f_expected[off] = 1;
    f_expected[off + 2] = 0x1a;
    f_expected[off + 3] = 0;
    f_expected[off + 0xd] = (u8)(n / 2 + 1);
    f_expected[off + 0xc] = f_expected[1];
    return (long long)(intptr_t)f_ptr(off);
}
static void exercise(unsigned value, unsigned mask, unsigned flag, u32 global) {
    state = value; alloc_mask = mask; alloc_count = 0; counter = flag;
    f_seed(value + flag + mask);
    f_both8(0, (u8)flag); f_both8(10, (u8)value); f_both8(0xc, (u8)flag);
    memcpy(ps1ram + 0xc4c58, &global, 4);
    if (state == 0) {
        f_expected[0xc] = 0;
        f_put32(0x158, 0x02000200); f_put32(0x15c, 0x42100200);
        f_expected[0] |= 2;
    }
    st17__St17_step_type_1A_effect_group_setup((StgRec *)f_ptr(0));
    if (global == 15) f_expected[0xc]++;
    FT_CHECK(f_phase == (state == 0 ? 8u : 0u));
    FT_CHECK(alloc_count == (state == 0 ? 6u : 0u));
    f_check();
    FT_CHECK(memcmp(ps1ram + 0xc4c58, &global, 4) == 0);
}
void functest_st17_St17_step_type_1A_effect_group_setup(void) {
    static const u32 globals[] = {0, 14, 15, 16, 0x1000f, 0xffffffffu};
    u32 saved_global;
    memcpy(&saved_global, ps1ram + 0xc4c58, 4);
    f_save(call);
    for (unsigned mask = 0; mask < 64; mask++) for (unsigned g = 0; g < 6; g++)
        exercise(0, mask, (mask * 7 + g) & 255, globals[g]);
    for (unsigned i = 0; i < 256; i++) for (unsigned g = 0; g < 6; g++)
        exercise(i, i & 63, i, globals[g]);
    f_restore();
    memcpy(ps1ram + 0xc4c58, &saved_global, 4);
}
