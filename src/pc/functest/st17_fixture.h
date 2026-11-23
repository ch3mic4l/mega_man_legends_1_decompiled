/* DATA-OK: synthetic fixtures, no game data. Shared guarded RAM window for
 * st17 asm-derived tests. Every call checks the entire window before the
 * double changes anything; final comparisons include untouched guard bytes. */
#ifndef FT_ST17_FIXTURE_H
#define FT_ST17_FIXTURE_H
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "objhdr.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>

#define F_BASE 0x140000u
#define F_SIZE 0x3000u
#define F_BLK 0x1000u
#define F_TAB 0x1800u
#define F_DESC 0x1c00u
#define F_CHILD 0x2000u
static u8 f_expected[F_SIZE], f_saved[F_SIZE], f_scratch[PS1_SCRATCH_SIZE];
static FtGenHook *f_oldgen, *f_oldreset, *f_oldalloc;
static unsigned f_phase;
static inline u8 *f_ptr(unsigned off) { return ps1ram + F_BASE + off; }
static inline void f_put16(unsigned off, u16 value) { memcpy(f_expected + off, &value, 2); }
static inline void f_put32(unsigned off, u32 value) { memcpy(f_expected + off, &value, 4); }
static inline u16 f_get16(unsigned off) { u16 v; memcpy(&v, f_expected + off, 2); return v; }
static inline void f_both8(unsigned off, u8 value) { f_expected[off] = *f_ptr(off) = value; }
static inline void f_both16(unsigned off, u16 value) { f_put16(off, value); memcpy(f_ptr(off), &value, 2); }
static inline void f_both32(unsigned off, u32 value) { f_put32(off, value); memcpy(f_ptr(off), &value, 4); }
static inline void f_save(FtGenHook *hook) {
    memcpy(f_saved, f_ptr(0), F_SIZE);
    memcpy(f_scratch, g_scratch, sizeof f_scratch);
    f_oldgen = ft_gen_hook;
    f_oldreset = ft_hook_st06_Stg_step_actor_motion_snapshot;
    f_oldalloc = ft_hook_debris;
    ft_gen_hook = hook;
    ft_hook_st06_Stg_step_actor_motion_snapshot = hook;
    ft_hook_debris = hook;
}
static inline void f_seed(unsigned seed) {
    for (unsigned i = 0; i < F_SIZE; i++) f_expected[i] = (u8)(i * 37u + (i >> 8) + seed);
    memcpy(f_ptr(0), f_expected, F_SIZE);
    f_phase = 0;
}
static inline void f_check(void) {
    FT_CHECK(memcmp(f_ptr(0), f_expected, F_SIZE) == 0);
    FT_CHECK(memcmp(g_scratch, f_scratch, sizeof f_scratch) == 0);
}
static inline void f_args(long long a, long long b, long long c, unsigned off, long long eb, long long ec) {
    FT_CHECK((u8 *)(intptr_t)a == f_ptr(off) && b == eb && c == ec);
    f_check();
}
static inline void f_copy_motion(void) {
    memcpy(f_expected + 0x2c, f_expected + 0x14, 8);
    memcpy(f_expected + 0x34, f_expected + 0x1c, 16);
    memcpy(f_expected + 0x5c, f_expected + 0x54, 8);
}
static inline void f_restore(void) {
    ft_gen_hook = f_oldgen;
    ft_hook_st06_Stg_step_actor_motion_snapshot = f_oldreset;
    ft_hook_debris = f_oldalloc;
    memcpy(f_ptr(0), f_saved, F_SIZE);
    memcpy(g_scratch, f_scratch, sizeof f_scratch);
}
#endif
