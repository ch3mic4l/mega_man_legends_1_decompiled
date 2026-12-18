/* DATA-OK: synthetic fixture; offsets, constants and call order transcribed from the PS1 asm (st0e Stg_hit_switch_press.s, 208 B; the
 * same asm as st13 Stg_hit_switch_press and st14 Stg_hit_switch_press, whose tests are copies of this one with the unit renamed).
 * The byte +5 picks a scene flag (0: 0x605, 1: 0x606, 2: 0x604); for those three, Sce_flag_test(flag) == 0 plays
 * Sound_queue_command_at(0x11E, rec + 0x38), then Sce_flag_set(flag) sets it. Any other value calls nothing. Then, always, the word +0x2C
 * (through the address formed at entry) = 0x10, the byte +9 = 2 and the byte +0xB = 0x80.
 * The doubles log their arguments and change bytes of the record, so the call order and the final stores are observable. */
#include "functest.h"
#include "wraps.h"
#include "ovl/stgrec.h"
#include "memmap.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>

void st0e__Stg_hit_switch_press(StgRec *rec);

#define REC 0x1E0000u
#define WIN 0x100u
typedef struct { u32 kind, a, b; } Ev;
typedef struct { unsigned n; Ev e[4]; } Log;
static u8 win_init[WIN], win_model[WIN], saved[PS1_RAM_SIZE];
static Log actual, expected;
static s32 flag_ret;

static void put(Log *l, u32 kind, u32 a, u32 b) {
    if (l->n < 4) { Ev *e = &l->e[l->n]; e->kind = kind; e->a = a; e->b = b; }
    ++l->n;
}
static s32 flag_double(u32 n) { put(&actual, 1, n, 0); ps1ram[REC + 0x2D] ^= 0x11; return flag_ret; }
static void sound_double(s16 id, void *pos) {
    put(&actual, 2, (u32)(s32)id, (u32)((u8 *)pos - ps1ram)); ps1ram[REC + 0x9] ^= 0x22; /* PS1-layout */
}
static long long gen(int kind, long long a, long long b, long long c) {
    (void)b; (void)c;
    if (kind == FTG_DA8C) { put(&actual, 3, (u32)a, 0); ps1ram[REC + 0xB] ^= 0x44; ps1ram[REC + 0x2F] ^= 0x10; }
    else put(&actual, 99, (u32)kind, 0);
    return 0;
}
/* The asm. flaw 1: variant 2 tests flag 0x605; flaw 2: the sound plays when the flag is set. */
static void model(unsigned flaw) {
    static const u32 flags[3] = {0x605, 0x606, 0x604};
    u8 v = win_model[5];
    u32 w = 0x10;
    if (v < 3) {
        u32 fl = (flaw == 1 && v == 2) ? 0x605 : flags[v];
        put(&expected, 1, fl, 0); win_model[0x2D] ^= 0x11;
        if ((flag_ret == 0) != (flaw == 2)) { put(&expected, 2, 0x11E, REC + 0x38); win_model[0x9] ^= 0x22; }
        put(&expected, 3, fl, 0); win_model[0xB] ^= 0x44; win_model[0x2F] ^= 0x10;
    }
    memcpy(win_model + 0x2C, &w, 4);
    win_model[0x9] = 2; win_model[0xB] = 0x80;
}
void functest_st0e_Stg_hit_switch_press(void) {
    static const u8 vs[] = {0, 1, 2, 3, 0x80, 0xFF};
    unsigned v, fl, flaw, kills[3] = {0}, cases = 0;
    FtGenHook *old_gen = ft_gen_hook;
    memcpy(saved, ps1ram, sizeof saved);
    ft_hook_Sce_flag_test = flag_double; ft_hook_Sound_queue_command_at = sound_double; ft_gen_hook = gen;
    for (v = 0; v < 6; ++v) for (fl = 0; fl < 3; ++fl) {
        unsigned i;
        for (i = 0; i < WIN; ++i) win_init[i] = (u8)(0x6B + i * 13);
        win_init[5] = vs[v];
        flag_ret = fl == 0 ? 0 : fl == 1 ? 1 : (s32)(1u << 31);
        memcpy(ps1ram + REC, win_init, WIN);
        memset(&actual, 0, sizeof actual); memset(&expected, 0, sizeof expected);
        memcpy(win_model, win_init, WIN); model(0);
        st0e__Stg_hit_switch_press((StgRec *)(ps1ram + REC));
        FT_CHECK(memcmp(&actual, &expected, sizeof actual) == 0);
        FT_CHECK(memcmp(ps1ram + REC, win_model, WIN) == 0);
        for (flaw = 1; flaw <= 2; ++flaw) {
            Log keep = expected;
            memset(&expected, 0, sizeof expected); memcpy(win_model, win_init, WIN); model(flaw);
            if (memcmp(&actual, &expected, sizeof actual) || memcmp(ps1ram + REC, win_model, WIN)) ++kills[flaw];
            expected = keep;
        }
        ++cases;
    }
    FT_CHECK(cases == 18 && kills[1] > 0 && kills[2] > 0);
    ft_hook_Sce_flag_test = NULL; ft_hook_Sound_queue_command_at = NULL; ft_gen_hook = old_gen;
    FT_CHECK(memcmp(ps1ram, saved, REC) == 0 && memcmp(ps1ram + REC + WIN, saved + REC + WIN, PS1_RAM_SIZE - REC - WIN) == 0);
    memcpy(ps1ram, saved, sizeof saved);
}
