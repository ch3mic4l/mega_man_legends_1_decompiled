/* DATA-OK: synthetic PS1-layout record and flag values, no game data.
 * st05 St05_step_timed_trial_opening (308 B asm, MATCHING; m7-stgapply68 r1): lbu +9 (f09) picks the case. 0: D854(0x10), DA8C(0x7E0),
 * St05_free_pool_kinds_0E_18_19_21() (its own TU's pool walk, run for real with no live slot), then lbu +9 (after the calls) + 1, sb +9.
 * 1: when 42238(Player_work) is nonzero, the same f09 step. 2: when lh Fade_timer and lbu D_80098788 are 0: sh 0x50 to
 * D_800AD146, A008(0x1D, 1, 0), 53A08(0, 0x2F), the same f09 step. 3: when lw D_80098A58 & 0x08000000 is 0: lbu +8,
 * sb 0 to +0xE and +9, sb f08 + 1 to +8. Any other f09: nothing. Callees rewrite the record, so each reload shows. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "plwork.h"
#include <stdint.h>
#include <string.h>

void st05__St05_step_timed_trial_opening(StgRec *);
extern u8 D_80098788;
extern s16 Fade_timer;
extern s16 D_800AD146;
extern u32 D_80098A58;
#define O_USED 0x000989CCu /* Pool_classE0_in_use, the 0x50-byte pool's in-use word, as a ps1ram offset (stg_spawn_pass.c) */
#define REC 0x140000u
#define WIN 0x100
static u8 *active, expected[WIN];
static struct { int kind; long long a, b, c; s16 fade; u8 image[WIN]; } calls[4];
static unsigned count, cursor, mode;
static s32 ret;
static s16 fade;
static void effects(u8 *p, unsigned n) {
    unsigned i;
    if (mode == 0) return;
    for (i = 0; i < WIN; i++) p[i] ^= (u8)(i * 29 + mode * 53 + n * 97); /* a different change per call */
}
static void emit(int kind, long long a, long long b, long long c) {
    FT_CHECK(count < 4);
    if (count >= 4) return;
    calls[count].kind = kind; calls[count].a = a; calls[count].b = b; calls[count].c = c; calls[count].fade = fade;
    memcpy(calls[count].image, expected, WIN);
    effects(expected, count++);
}
static long long call(int kind, long long a, long long b, long long c) {
    FT_CHECK(cursor < count);
    if (cursor >= count) return 0;
    FT_CHECK(kind == calls[cursor].kind && a == calls[cursor].a && b == calls[cursor].b && c == calls[cursor].c);
    FT_CHECK(D_800AD146 == calls[cursor].fade && memcmp(active, calls[cursor].image, WIN) == 0);
    effects(active, cursor++);
    return kind == FTG_42238 ? ret : 0;
}
void functest_st05_St05_step_timed_trial_opening(void) {
    static const s32 rets[] = {0, 1, -1, 0x100};
    static const s16 waits[] = {0, 1, -1};
    static const u8 msgs[] = {0, 1, 0x80};
    static const u32 flags[] = {0, 0x08000000, 0xF7FFFFFFu, 0xFFFFFFFFu};
    u8 saved[WIN], old788 = D_80098788;
    s16 olda72 = Fade_timer, old146 = D_800AD146;
    u32 olda58 = D_80098A58;
    u8 oldbits[4];
    FtGenHook *oldhook = ft_gen_hook;
    int oldwrap = ft_st05_collision_wrap;
    unsigned state, v, w, i;
    active = ps1ram + REC;
    memcpy(saved, active, WIN);
    memcpy(oldbits, ps1ram + O_USED, 4);
    memset(ps1ram + O_USED, 0, 4); /* no live slot: St05_free_pool_kinds_0E_18_19_21 frees nothing */
    ft_gen_hook = call; ft_st05_collision_wrap = 1;
    for (state = 0; state < 256; state++) for (v = 0; v < 4; v++) for (w = 0; w < 3; w++) for (mode = 0; mode < 3; mode++) {
        u8 *e = expected;
        for (i = 0; i < WIN; i++) e[i] = (u8)(i * 41 + state * 7 + v * 11 + w * 5 + mode);
        e[9] = (u8)state; /* PS1-layout */
        memcpy(active, e, WIN); count = cursor = 0;
        ret = rets[v]; Fade_timer = waits[w]; D_80098788 = msgs[(w + v) % 3]; D_80098A58 = flags[v];
        D_800AD146 = fade = (s16)(0x1234 + state);
        if (state == 0) {
            emit(FTG_1D854, 0x10, 0, 0); emit(FTG_DA8C, 0x7E0, 0, 0);
            e[9] = (u8)(e[9] + 1); /* PS1-layout */
        } else if (state == 1) {
            emit(FTG_42238, (long long)(intptr_t)Player_work, 0, 0);
            if (ret != 0) e[9] = (u8)(e[9] + 1); /* PS1-layout */
        } else if (state == 2) {
            if (Fade_timer == 0 && D_80098788 == 0) {
                fade = 0x50;
                emit(FTG_A008, 0x1D, 1, 0); emit(FTG_53A08, 0, 0x2F, 0);
                e[9] = (u8)(e[9] + 1); /* PS1-layout */
            }
        } else if (state == 3) {
            if (!(D_80098A58 & 0x08000000)) {
                e[0xE] = 0; /* PS1-layout */
                e[9] = 0; /* PS1-layout */
                e[8] = (u8)(e[8] + 1); /* PS1-layout */
            }
        }
        st05__St05_step_timed_trial_opening((StgRec *)active);
        FT_CHECK(cursor == count && D_800AD146 == fade && memcmp(active, expected, WIN) == 0);
    }
    ft_gen_hook = oldhook; ft_st05_collision_wrap = oldwrap;
    D_80098788 = old788; Fade_timer = olda72; D_800AD146 = old146; D_80098A58 = olda58; memcpy(ps1ram + O_USED, oldbits, 4);
    memcpy(active, saved, WIN);
}
