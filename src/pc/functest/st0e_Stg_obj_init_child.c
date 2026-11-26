/* DATA-OK: synthetic records only. Model from B89C..B9CC: three ordered
 * calls, stage tested twice, optional child, exact byte/halfword/word stores.
 * Callee writes and complete guarded windows expose misplaced stores. */
#include "ftcov.h"
#include "ovl/stgrec.h"
#include "memmap.h"
#include <stdatomic.h>
void st0e__Stg_obj_init_child(StgRec *);
#define OBJ 0x140010u
#define CHILD 0x148010u
#define WIN 0x400u
#define STAGE 0xC1B60u
static u8 expected_obj[WIN], expected_child[WIN];
static unsigned step, initial_stage, later_stage, allocated;
static void check_windows(void) {
    atomic_signal_fence(memory_order_seq_cst);
    FT_CHECK(memcmp(ps1ram + OBJ - 16, expected_obj, WIN) == 0);
    FT_CHECK(memcmp(ps1ram + CHILD - 16, expected_child, WIN) == 0);
}
static void word(unsigned off, u32 value) { ftc_put32(expected_obj, 16 + off, value); }
static long long call(int kind, long long a, long long b, long long c) {
    check_windows();
    FT_CHECK(a == ftc_p(OBJ) && c == 0);
    if (step == 0) {
        FT_CHECK(kind == FTG_F9C4);
        FT_CHECK(b == ftc_p(OBJ + (initial_stage == 14 ? 3 : 12)));
        /* The original reloads Game_stage after this call; the saved pointer
         * must still designate f2C even when the callee changes its value. */
        ps1ram[STAGE] = later_stage;
        ftc_put32(ps1ram + OBJ, 0x2C, 0xDEADBEEF);
        word(0x2C, 0x1000);
        word(0x40, 0x2E808080);
        expected_obj[16 + 8] = 1;
        expected_obj[16 + 9] = 0;
        expected_obj[16 + 10] = 0;
    } else {
        FT_CHECK(step == 2 && kind == FTG_ST0E_B9D0 && b == 0);
        /* Last callee effects must survive the return unchanged. */
        ps1ram[OBJ + 8] = expected_obj[16 + 8] = 0xA7;
        ps1ram[CHILD + 0x3E] = expected_child[16 + 0x3E] = 0xB5;
    }
    step++;
    return 0;
}
static u8 *allocate(void) {
    unsigned i;
    check_windows(); FT_CHECK(step == 1); step++;
    if (!allocated) return NULL;
    expected_child[16] = 1;
    expected_child[16 + 2] = 0x16;
    expected_child[16 + 3] = 0;
    for (i = 8; i <= 15; i++) if (i != 11) expected_child[16 + i] = 0;
    ftc_put16(expected_child, 16 + 0x38, later_stage == 14 ? 0x4FE : -0x100);
    ftc_put16(expected_child, 16 + 0x3A, later_stage == 14 ? -0x256 : -0xDC);
    ftc_put16(expected_child, 16 + 0x3C, later_stage == 14 ? 0xB00 : 0x300);
    word(0x48, PS1_KSEG0_BASE | CHILD);
    return ps1ram + CHILD;
}
void functest_st0e_Stg_obj_init_child(void) {
    u8 saved_obj[WIN], saved_child[WIN], saved_stage = ps1ram[STAGE];
    FtGenHook *saved_hook = ft_gen_hook;
    FtAlloc *saved_alloc = ft_hook_Pool_take_classE0_object;
    int saved_wrap = ft_st0e_init_wrap;
    unsigned seed, i;
    memcpy(saved_obj, ps1ram + OBJ - 16, WIN);
    memcpy(saved_child, ps1ram + CHILD - 16, WIN);
    ft_gen_hook = call; ft_hook_Pool_take_classE0_object = allocate; ft_st0e_init_wrap = 1;
    for (seed = 0; seed < 256; seed++) {
        initial_stage = seed & 1 ? 14 : (seed & 16 ? 0xFF : 0);
        later_stage = seed & 2 ? 14 : (seed & 32 ? 0x80 : 4);
        allocated = seed & 4;
        ftc_fill(expected_obj, WIN, seed); ftc_fill(expected_child, WIN, seed ^ 0x97);
        memcpy(ps1ram + OBJ - 16, expected_obj, WIN);
        memcpy(ps1ram + CHILD - 16, expected_child, WIN);
        ps1ram[STAGE] = initial_stage;
        word(0x18, 0x1000);
        for (i = 0x1C; i <= 0x34; i += 4) word(i, i == 0x20 || i == 0x28 ? 0x1000 : 0);
        expected_obj[16] |= 6;
        step = 0;
        atomic_signal_fence(memory_order_seq_cst);
        st0e__Stg_obj_init_child((StgRec *)(ps1ram + OBJ));
        FT_CHECK(step == 3); check_windows();
    }
    ft_gen_hook = saved_hook; ft_hook_Pool_take_classE0_object = saved_alloc; ft_st0e_init_wrap = saved_wrap;
    memcpy(ps1ram + OBJ - 16, saved_obj, WIN); memcpy(ps1ram + CHILD - 16, saved_child, WIN); ps1ram[STAGE] = saved_stage;
    atomic_signal_fence(memory_order_seq_cst);
    FT_CHECK(memcmp(ps1ram + OBJ - 16, saved_obj, WIN) == 0);
    FT_CHECK(memcmp(ps1ram + CHILD - 16, saved_child, WIN) == 0 && ps1ram[STAGE] == saved_stage);
    FT_CHECK(ft_gen_hook == saved_hook && ft_hook_Pool_take_classE0_object == saved_alloc && ft_st0e_init_wrap == saved_wrap);
}
