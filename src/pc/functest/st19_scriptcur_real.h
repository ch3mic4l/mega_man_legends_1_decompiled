/* DATA-OK: test fixtures, not game data. Synthetic scripts and table words.
 * Shared by st19_St19_step_group_09_actor_cues.c and st19_St19_step_group_0B_actor_cues.c (m7-incview1fix2): the real-callee mode of the two scene-script
 * step tests. There the generic hook forwards the two cursor initialisers and the stepper to their production bodies
 * (__real_st19__..., not the FTG_D doubles' side effects) and this file models them independently from the asm, on the
 * St19ScriptCur at +0x4E0 by PS1-layout offsets: an initialiser clears the index and the shown byte, sets the byte shown
 * last to -1 and loads the script word from its table; the stepper advances each index unless the next byte is the hold
 * marker 0x7E, wraps it to 0 on the loop marker 0x7F, loads the shown byte and starts the sound (Math_pack_divmod_scaled then
 * Model_rows_copy_with_delta, through ft_hook_anim) only when it differs from the byte shown last. Every raw offset is a PS1-layout
 * access into the test's own complete synthetic RAM. */
#ifndef ST19_SCRIPTCUR_REAL_H
#define ST19_SCRIPTCUR_REAL_H
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "memmap.h"
#include "ovl/st19_scriptcur.h"
#include <string.h>

#define RC_SCR 0x1C0000u   /* the synthetic scripts, 0x40 bytes apart */
#define RC_NSCR 0x20
#define RC_NALOG 64
typedef struct { int kind; u32 a, b, c, d; } RcAnim;
static RcAnim rc_alog[3][RC_NALOG];
static int rc_nalog[3], rc_which, rc_flaw;
static int rc_hold, rc_wrap, rc_adv, rc_snd, rc_quiet, rc_inita, rc_initb; /* model coverage (flaw 0, which 0) */

static u32 rc_w(const u8 *m, u32 o) { u32 v; memcpy(&v, m + o, 4); return v; }
static void rc_sw(u8 *m, u32 o, u32 v) { memcpy(m + o, &v, 4); }
static u32 rc_snd_id(u32 a, u32 b, u32 c, u32 d) { return (a * 0x9E3779B1u) ^ (b << 8) ^ (c << 16) ^ d ^ 0x5A5Au; }
static void rc_log(int kind, u32 a, u32 b, u32 c, u32 d) {
    RcAnim e = {kind, a, b, c, d};
    if (rc_nalog[rc_which] < RC_NALOG) rc_alog[rc_which][rc_nalog[rc_which]] = e;
    rc_nalog[rc_which]++;
}
/* ft_hook_anim of the run: logs Math_pack_divmod_scaled and Model_rows_copy_with_delta and gives a synthetic effect id */
static long long rc_anim(int kind, long long a, long long b, long long c, long long d) {
    rc_log(kind, (u32)a, (u32)b, (u32)c, (u32)d);
    return kind == FTA_D404 ? (long long)(s32)rc_snd_id((u32)a, (u32)b, (u32)c, (u32)d) : 0;
}
/* Scripts of 2..9 shown bytes (repeats on purpose, signed values too), ended by 0x7F (loop) or 0x7E (hold);
 * the two tables point their entries at random scripts. */
static void rc_scripts(u8 *m, u32 (*rnd)(void), u32 taba, u32 na, u32 tabb, u32 nb) {
    u32 s, j, n, prev = 0x10;
    for (s = 0; s < RC_NSCR; s++) {
        n = 2 + rnd() % 8;
        for (j = 0; j < n; j++) {
            u32 v = rnd() % 3 == 0 ? prev : rnd() & 0xFF;
            if (v == 0x7E || v == 0x7F) v ^= 0x40;
            m[RC_SCR + s * 0x40 + j] = (u8)v;
            prev = v;
        }
        m[RC_SCR + s * 0x40 + n] = rnd() % 3 ? 0x7F : 0x7E;
    }
    for (j = 0; j < na; j++) rc_sw(m, taba + j * 4, (u32)PS1_KSEG0_BASE | (RC_SCR + (rnd() % RC_NSCR) * 0x40));
    for (j = 0; j < nb; j++) rc_sw(m, tabb + j * 4, (u32)PS1_KSEG0_BASE | (RC_SCR + (rnd() % RC_NSCR) * 0x40));
}
/* A cursor in the middle of a run (the fixtures whose set-up is already done): scripts, indices inside them. */
static void rc_cursor(u8 *m, u32 sub, u32 (*rnd)(void)) {
    rc_sw(m, sub + 4, (u32)PS1_KSEG0_BASE | (RC_SCR + (rnd() % RC_NSCR) * 0x40));
    rc_sw(m, sub + 8, (u32)PS1_KSEG0_BASE | (RC_SCR + (rnd() % RC_NSCR) * 0x40));
    m[sub + 0xE] = (u8)(rnd() % 2); m[sub + 0x11] = (u8)(rnd() % 2);
}
/* Stg_start_first_script_cursor / Stg_start_first_script_cursor_b (first script) and Stg_start_second_script_cursor / Stg_start_second_script_cursor_b (second) */
static void rc_init(u8 *m, u32 sub, int second, u32 tab, u32 idx) {
    if (!rc_flaw && !rc_which) { if (second) rc_initb++; else rc_inita++; }
    m[sub + (second ? 0x11 : 0xE)] = 0;
    m[sub + (second ? 0xF : 0xC)] = 0;
    m[sub + (second ? 0x10 : 0xD)] = rc_flaw == 4 ? 0 : 0xFF;
    rc_sw(m, sub + (second ? 8 : 4), rc_w(m, tab + idx * 4));
}
/* Stg_step_model_row_script_pair_rows_10_12 / Stg_step_model_row_script_pair_2A_40: one script at a time, the first then the second */
/* k: the two Model_rows_copy_with_delta ids, then Math_pack_divmod_scaled's three constant arguments (they differ between the two steppers) */
static void rc_step1(u8 *m, u32 rec, u32 sub, u32 wo, u32 io, u32 so, u32 lo, u32 id, const u32 *k) {
    s8 idx = (s8)m[sub + io], next;
    u32 base = rc_w(m, sub + wo) & 0x1FFFFFu, d404;
    next = (s8)m[base + (u32)(s32)(idx + 1)];
    if (next != 0x7E || rc_flaw == 1) {
        if (next == 0x7F && rc_flaw != 2) { m[sub + io] = 0; if (!rc_flaw && !rc_which) rc_wrap++; }
        else { m[sub + io] = (u8)(idx + 1); if (!rc_flaw && !rc_which) rc_adv++; }
    } else if (!rc_flaw && !rc_which) rc_hold++;
    m[sub + so] = m[base + (u32)(s32)(s8)m[sub + io]];
    if ((s8)m[sub + so] != (s8)m[sub + lo]) {
        if (!rc_flaw && !rc_which) rc_snd++;
        rc_log(FTA_D404, (u32)(s32)(s8)m[sub + so], k[2], k[3], k[4]);
        d404 = rc_snd_id((u32)(s32)(s8)m[sub + so], k[2], k[3], k[4]);
        rc_log(FTA_D320, rc_w(m, rec + 0x88), id, d404, 0);
    } else if (!rc_flaw && !rc_which) rc_quiet++;
    if (rc_flaw != 3) m[sub + lo] = m[sub + so];
}
static void rc_step(u8 *m, u32 rec, u32 sub, const u32 *k) {
    rc_step1(m, rec, sub, 4, 0xE, 0xC, 0xD, k[0], k);
    rc_step1(m, rec, sub, 8, 0x11, 0xF, 0x10, k[1], k);
}
#endif
