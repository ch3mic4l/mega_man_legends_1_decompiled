/* DATA-OK: synthetic PS1-layout record, no game data.
 * st05 St05_step_phase_object_modes (576 B asm, MATCHING; m7-stgapply70 r1): the phase object's per-frame handler. s = the sub-block (a1), rec = a0.
 * lhu s & 2: St05_apply_hit_damage(rec, s). St05_tick_timer_and_test_walk_bounds(rec, s). lhu s (reloaded) & 0x200 clear: St05_step_turn_angle_ramp, St05_turn_tilt_or_sway,
 * St05_ease_height_to_selected_level (rec, s). lbu +0xAC (after the calls): 0: lhu s & 4 -> sb 1 +0xAC; lhu s & 0x400 -> sb 2 +0xAC. 1: lb +0xA7 == -1:
 * (lhu s & 4 ? sb 1 +0xAC, sb 0xFF +0xAD : sb 0 +0xAC); then lhu s & 0x400 -> sb 2 +0xAC. 2: lb +0xA7 == -1 -> sb 3 +0xAC.
 * Then jalr St05_phase_object_mode_handlers[lbu +9](rec, s). a0 = lhu s, ONE load: a0 & 1: lbu +9 (reloaded): 0 and 2: sb (a0 & 0x200 ? 3 : 1) +9;
 * 1: sb (a0 & 0x200 ? 3 : 2) +9; 3: sb 2 +8, sb 0 +9; every value: sh 0 +0xA, then lhu s & 0xFFFE, sh.
 * The five helpers are same-file doubles (FUNCTEST_OVL_DOUBLES, ft_hook_st05_phase_obj); the phase table's four entries are this test's
 * recorders. Each call rewrites the flags, +0xAC, +0xA7, +9 and other bytes (a different change per call), so every reload shows. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "r4.h"
#include "ps1ptr.h"
#include <stdint.h>
#include <string.h>

void st05__St05_step_phase_object_modes(u8 *rec, u8 *sub);
#define REC 0x140000u
#define SUB 0x200u          /* the sub-block's offset in the window */
#define WIN 0x300
#define O_TAB 0x00131900u   /* St05_phase_object_mode_handlers: the phase table, four entries */
#define K_PHASE 100         /* + the table entry */
#define NCALL 8
static u8 *active, expected[WIN];
static struct { int kind; u8 image[WIN]; } calls[NCALL];
static unsigned count, cursor, mode, salt;
static const u16 flipbits[8] = {0x0002, 0x0200, 0x0004, 0x0400, 0x0001, 0x0204, 0x0401, 0x0600};
static u16 get16(const u8 *p) { u16 v; memcpy(&v, p, 2); return v; }
static void put16(u8 *p, u16 v) { memcpy(p, &v, 2); }
/* PS1-layout: the record offsets are the asm's (+8, +9, +0xA, +0xA7, +0xAC, +0xAD); the sub-block's flag halfword is at SUB. */
static void effects(u8 *p, int kind, unsigned n) {
    if (mode == 0) return;
    put16(p + SUB, get16(p + SUB) ^ flipbits[(n + mode * 3 + salt) % 8]);
    p[0xAC] = (u8)((p[0xAC] + n + mode) % 5); /* PS1-layout */
    p[0xA7] = (n + mode + salt) % 3 == 0 ? 0xFF : (u8)(p[0xA7] + 1); /* PS1-layout */
    p[9] = kind >= K_PHASE && kind < K_PHASE + 4 ? (u8)((n + mode + salt) % 6) : (u8)((p[9] + mode) & 3); /* PS1-layout */
    p[8] ^= (u8)(n + 1); p[0xA] ^= (u8)(0x11 * (n + 1)); p[0xB] ^= (u8)mode; p[0xAD] ^= 0x5A; /* PS1-layout */
}
static void emit(int kind) {
    FT_CHECK(count < NCALL);
    if (count >= NCALL) return;
    calls[count].kind = kind;
    memcpy(calls[count].image, expected, WIN);
    effects(expected, kind, count++);
}
static void take(int kind, u8 *rec, u8 *sub) {
    FT_CHECK(cursor < count);
    if (cursor >= count) return;
    FT_CHECK(rec == active && sub == active + SUB && kind == calls[cursor].kind);
    FT_CHECK(memcmp(active, calls[cursor].image, WIN) == 0);
    effects(active, kind, cursor++);
}
static long long helper(int kind, long long a, long long b, long long c) {
    (void)a;
    take(kind, (u8 *)(intptr_t)b, (u8 *)(intptr_t)c);
    return 0;
}
static void ph0(u8 *r, u16 *s) { take(K_PHASE + 0, r, (u8 *)s); }
static void ph1(u8 *r, u16 *s) { take(K_PHASE + 1, r, (u8 *)s); }
static void ph2(u8 *r, u16 *s) { take(K_PHASE + 2, r, (u8 *)s); }
static void ph3(u8 *r, u16 *s) { take(K_PHASE + 3, r, (u8 *)s); }
/* a private R4 table: the phase table's entry k holds the address of recorder k */
static const Ps1FnEntry r4_e[4] = {
    {PS1_KSEG0_BASE + 0x11000u, (void (*)(void))ph0}, {PS1_KSEG0_BASE + 0x11100u, (void (*)(void))ph1},
    {PS1_KSEG0_BASE + 0x11200u, (void (*)(void))ph2}, {PS1_KSEG0_BASE + 0x11300u, (void (*)(void))ph3},
};
static const char *const r4_n[4] = {"ph0", "ph1", "ph2", "ph3"};
static const Ps1FnTable r4_t = {r4_e, r4_n, 4, NULL, 0};
static void (*ph_fn(unsigned k))(u8 *, u16 *) { return k == 0 ? ph0 : k == 1 ? ph1 : k == 2 ? ph2 : ph3; }
/* the asm, in its order (PS1-layout offsets as above) */
static void model(u8 *e) {
    u8 *sb = e + SUB;
    u32 v1, a0;
    if (get16(sb) & 2) emit(FTG_ST05_93C8);
    emit(FTG_ST05_948C);
    if (!(get16(sb) & 0x200)) {
        emit(FTG_ST05_9718); emit(FTG_ST05_9A90); emit(FTG_ST05_9BE0);
    }
    v1 = e[0xAC]; /* PS1-layout */
    if (v1 == 1) {
        if ((s8)e[0xA7] == -1) { /* PS1-layout */
            if (get16(sb) & 4) { e[0xAC] = 1; e[0xAD] = 0xFF; } else e[0xAC] = 0; /* PS1-layout */
        }
        if (get16(sb) & 0x400) e[0xAC] = 2; /* PS1-layout */
    } else if (v1 == 0) {
        if (get16(sb) & 4) e[0xAC] = 1; /* PS1-layout */
        if (get16(sb) & 0x400) e[0xAC] = 2; /* PS1-layout */
    } else if (v1 == 2) {
        if ((s8)e[0xA7] == -1) e[0xAC] = 3; /* PS1-layout */
    }
    emit(K_PHASE + e[9]); /* PS1-layout */
    a0 = get16(sb);
    if (a0 & 1) {
        v1 = e[9]; /* PS1-layout */
        if (v1 == 0 || v1 == 2) e[9] = (a0 & 0x200) ? 3 : 1; /* PS1-layout */
        else if (v1 == 1) e[9] = (a0 & 0x200) ? 3 : 2; /* PS1-layout */
        else if (v1 == 3) { e[8] = 2; e[9] = 0; } /* PS1-layout */
        put16(e + 0xA, 0); /* PS1-layout */
        put16(sb, get16(sb) & 0xFFFE);
    }
}
void functest_st05_St05_step_phase_object_modes(void) {
    static const u8 acs[] = {0, 1, 2, 3, 7};
    static const u8 a7s[] = {0xFF, 0x00, 0x80};
    static const u16 bits[5] = {0x0001, 0x0002, 0x0004, 0x0200, 0x0400};
    u8 saved[WIN], old_tab[16];
    FtGenHook *oldhook = ft_hook_st05_phase_obj;
    unsigned f, a, b, p, i, k;
    active = ps1ram + REC;
    memcpy(saved, active, WIN);
    memcpy(old_tab, ps1ram + O_TAB, sizeof(old_tab));
    pc_r4_install(&r4_t);
    for (k = 0; k < 4; k++) { u32 w = PS1_FN_ADDR(ph_fn(k)); memcpy(ps1ram + O_TAB + 4 * k, &w, 4); }
    ft_hook_st05_phase_obj = helper;
    for (f = 0; f < 32; f++) for (a = 0; a < 5; a++) for (b = 0; b < 3; b++) for (p = 0; p < 4; p++)
        for (mode = 0; mode < 3; mode++) {
            u16 fl = (f & 3) == 3 ? 0x8000 : 0; /* a high bit nothing tests, on some rows */
            salt = f * 7 + a * 3 + b + p;
            for (i = 0; i < WIN; i++) expected[i] = (u8)(i * 43 + f * 7 + a * 11 + b * 13 + p * 3 + mode);
            for (i = 0; i < 5; i++) if (f & (1u << i)) fl |= bits[i];
            put16(expected + SUB, fl);
            expected[0xAC] = acs[a]; expected[0xA7] = a7s[b]; expected[9] = (u8)p; /* PS1-layout */
            memcpy(active, expected, WIN); count = cursor = 0;
            model(expected);
            st05__St05_step_phase_object_modes(active, active + SUB);
            FT_CHECK(cursor == count && memcmp(active, expected, WIN) == 0);
        }
    ft_hook_st05_phase_obj = oldhook;
    pc_r4_install(NULL);
    memcpy(ps1ram + O_TAB, old_tab, sizeof(old_tab));
    memcpy(active, saved, WIN);
}
