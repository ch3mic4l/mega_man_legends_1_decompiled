/* DATA-OK: synthetic PS1-layout records, no game data.
 * st05 St05_step_scene_actor_turn_after_animation (228 B asm, MATCHING; m7-stgapply70 r1): a handler of St05_scene_actor_mode_handlers (obj a0, block a1). lbu D_800C4C4F == 3:
 * lbu +9 + 1, sb; lbu D_800C4C4F + 1, sb. Then lbu +9 == 0: St05_init_halfword_table_pair(block, 3); lbu +8 (after the call) indexes St05_scene_actor_anim_ids (lbu)
 * for Actor_anim_select_yaw_pose(obj, it, 0). Else lb +0xA7 == -1: lbu +8, lhu +0x56; sb 0 +9; sh +0x56 + 0x80; sb +8 + 1; then (either way)
 * Actor_anim_tick_b(obj). Last Shadow_queue_actor(obj, 0x30, 0x200, 0).
 * Every callee goes through ft_gen_hook (FTG_ST05_200DC, FTG_22A8, FTG_2488, FTG_C8CC): the hook checks the arguments and the window,
 * the table and the scene byte at each call, then changes them, so each reload after a call shows. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>

#define REC 0x140000u
#define WIN 0x240
#define SUB 0x200u          /* the block's offset in the window (obj at 0) */
#define O_TBL 0x131BBCu     /* St05_scene_actor_anim_ids: the animation byte per f08 */
#define O_SCENE 0xC4C4Fu    /* D_800C4C4F */
#define NCALL 6
typedef struct { u8 win[WIN], tbl[0x100], scene; } Img;
static Img expected;
static struct { int kind; long long a, b, c; Img image; } calls[NCALL];
static unsigned count, cursor, mode;
static u8 *active;
static unsigned g16(const u8 *p) { u16 v; memcpy(&v, p, 2); return v; }
static void p16(u8 *p, unsigned v) { u16 h = (u16)v; memcpy(p, &h, 2); }
static void grab(Img *m) { memcpy(m->win, active, WIN); memcpy(m->tbl, ps1ram + O_TBL, 0x100); m->scene = ps1ram[O_SCENE]; }
static void put(const Img *m) { memcpy(active, m->win, WIN); memcpy(ps1ram + O_TBL, m->tbl, 0x100); ps1ram[O_SCENE] = m->scene; }
static long long hp(unsigned off) { return (long long)(intptr_t)(active + off); }
/* a call's side effects (PS1-layout: obj +8, +9, +0x56, +0xA7, block +0x16, the scene byte) */
static void effects(Img *m, unsigned n) {
    if (mode == 0) return;
    m->win[9] ^= (u8)(n + 1); /* PS1-layout */
    m->win[SUB + 0x16] += 3; /* PS1-layout */
    m->scene ^= 1;
    if (mode == 2) {
        m->win[8] += 0x41; /* PS1-layout */
        m->win[0xA7] ^= 0xFF; /* PS1-layout */
        p16(m->win + 0x56, g16(m->win + 0x56) + 0x111); /* PS1-layout */
    }
}
static void emit(int kind, long long a, long long b, long long c) {
    FT_CHECK(count < NCALL);
    if (count >= NCALL) return;
    calls[count].kind = kind; calls[count].a = a; calls[count].b = b; calls[count].c = c;
    calls[count].image = expected;
    effects(&expected, count++);
}
static long long hook(int kind, long long a, long long b, long long c) {
    Img now;
    FT_CHECK(cursor < count);
    if (cursor >= count) return 0;
    FT_CHECK(kind == calls[cursor].kind && a == calls[cursor].a && b == calls[cursor].b && c == calls[cursor].c);
    grab(&now);
    FT_CHECK(memcmp(&now, &calls[cursor].image, sizeof now) == 0);
    effects(&now, cursor++);
    put(&now);
    return 0;
}
static void tail(void) { emit(FTG_C8CC, hp(0), 0x30, 0x200); }
void st05__St05_step_scene_actor_turn_after_animation(u8 *obj, u8 *block);
/* the asm, in its order (PS1-layout offsets as above) */
static void model(void) {
    u8 *e = expected.win;
    if (expected.scene == 3) {
        e[9] = (u8)(e[9] + 1); /* PS1-layout */
        expected.scene = (u8)(expected.scene + 1);
    }
    if (e[9] == 0) { /* PS1-layout */
        emit(FTG_ST05_200DC, hp(SUB), 3, 0);
        emit(FTG_22A8, hp(0), expected.tbl[e[8]], 0); /* PS1-layout */
    } else {
        if ((s8)e[0xA7] == -1) { /* PS1-layout */
            /* PS1-layout: obj +8 and +0x56 */
            unsigned f08 = e[8], f56 = g16(e + 0x56);
            e[9] = 0; /* PS1-layout */
            p16(e + 0x56, f56 + 0x80); /* PS1-layout */
            e[8] = (u8)(f08 + 1); /* PS1-layout */
        }
        emit(FTG_2488, hp(0), 0, 0);
    }
    tail();
}
void functest_st05_St05_step_scene_actor_turn_after_animation(void) {
    static const u8 f09s[] = {0, 1, 0xFF, 0xFE};
    static const u8 f08s[] = {0, 5, 0x80, 0xFF};
    static const u8 scenes[] = {3, 2, 4, 0, 0x83};
    static const u8 a7s[] = {0xFF, 0, 0x7F, 0xFE};
    static const u16 f56s[] = {0xFFC0, 0x7F80, 0, 0xFFFF};
    Img saved;
    FtGenHook *oldhook = ft_gen_hook;
    unsigned a, b, s, r, n;
    active = ps1ram + REC;
    grab(&saved);
    ft_gen_hook = hook;
    for (a = 0; a < 4; a++) for (b = 0; b < 4; b++) for (s = 0; s < 5; s++) for (r = 0; r < 4; r++) for (mode = 0; mode < 3; mode++) {
        for (n = 0; n < WIN; n++) expected.win[n] = (u8)(n * 31 + a * 7 + b * 13 + s * 3 + r * 5 + mode);
        for (n = 0; n < 0x100; n++) expected.tbl[n] = (u8)(n * 7 + s * 29 + b + r);
        expected.scene = scenes[s];
        expected.win[9] = f09s[a]; expected.win[8] = f08s[b]; expected.win[0xA7] = a7s[r]; /* PS1-layout */
        p16(expected.win + 0x56, f56s[(a + r) % 4]); /* PS1-layout */
        put(&expected);
        count = cursor = 0;
        model();
        st05__St05_step_scene_actor_turn_after_animation(active, active + SUB);
        { Img now; grab(&now); FT_CHECK(cursor == count && memcmp(&now, &expected, sizeof now) == 0); }
    }
    ft_gen_hook = oldhook;
    put(&saved);
}
