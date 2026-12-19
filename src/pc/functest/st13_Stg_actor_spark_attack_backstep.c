/* DATA-OK: synthetic fixtures. Family 897 (216 B, MATCHING, two copies: st13 Stg_actor_spark_attack_backstep, st1a Stg_actor_spark_attack_backstep; the st1a
 * body changed in m7-stgunblock5 r1's formlint repair: the (s16)/(u16) casts on the f56 store and the (u8) cast on the
 * state increment dropped). The model is written from the st13 asm with the record's asm offsets (PS1-layout), never
 * from the C:
 *   d = Bearing_step_yaw(r+0x14, Player_work_pos, lh +0x56, 0x80); sh (lhu +0x56 + d) & 0xFFF at +0x56. lb +0xA7 != 0:
 *   Actor_anim_select_yaw_pose(r, 5, 0); sb lbu +0x0A + 1 (a reload after the call) at +0x0A; return. Else three tests of lbu
 *   +0xA4: == 3: sh -0x600 at +0x44; == 9: sh -0x400 at +0x44; == 0xB: sh 0 at +0x44; then Actor_anim_tick_b(r) and
 *   Actor_move_by_heading(r, lh +0x44, lh +0x46, lh +0x48). Every call but the turn rewrites +0x0A and +0x44..+0x49, so the
 *   later reads must reload them; +0x56 is left alone (the C reads it and calls Bearing_step_yaw in one expression, and
 *   the real callee never writes the record). */
#include "functest.h"
#include "wraps.h"
#include "ovl/stgrec.h"
#include "playerpos.h"
#include "runtime.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

void st13__Stg_actor_spark_attack_backstep(StgRec *);
void st1a__Stg_actor_spark_attack_backstep(StgRec *);

#define WK_REC 0x150000u
#define WK_LEN 0x520u
enum { WK_TURN = 1, WK_MOVE };
typedef struct {
    int kind;
    long long a, b, c, d;
} WkCall;
static WkCall wk_want[8], wk_got[8], *wk_log;
static unsigned wk_n_want, wk_n_got, *wk_n;
static u8 *wk_ram;
static unsigned wk_case;

static void w16(u8 *p, u32 v) { u16 x = (u16)v; memcpy(p, &x, 2); }
static u32 r16(const u8 *p) { u16 x; memcpy(&x, p, 2); return x; }
static s32 s16at(const u8 *p) { return (s16)r16(p); }

/* records the call and rewrites the fields the function reads after it */
static unsigned wk_record(int kind, long long a, long long b, long long c, long long d) {
    u8 *r = wk_ram + WK_REC;
    unsigned k = *wk_n;
    WkCall *e = &wk_log[k < 8 ? k : 7];
    (*wk_n)++;
    e->kind = kind;
    e->a = a;
    e->b = b;
    e->c = c;
    e->d = d;
    /* PS1-layout: the record's asm offsets +0x0A, +0x44, +0x46 and +0x48 */
    w16(r + 0x44, 0x8100u + wk_case * 3 + k);
    w16(r + 0x46, 0x0200u + wk_case + k * 7);
    w16(r + 0x48, 0xF000u - wk_case - k);
    if (kind != WK_TURN) r[0x0A] = (u8)(wk_case * 9 + k * 0x31);
    return k;
}

static long long rec_off(const void *p) { return (long long)((const u8 *)p - wk_ram); }

static s32 wk_turn(SVECTOR *a, SVECTOR *b, s16 base, s32 lim) {
    static const s32 res[] = {0, 0x123, -0x456, 0x7FFF, -0x8000, 0x10001, -1, 0xFFF};
    unsigned k = wk_record(WK_TURN, rec_off(a), (u8 *)b == (u8 *)Player_work_pos, base, lim);
    return res[(wk_case + k) % 8];
}

static void wk_move(u8 *rec, s32 a, s32 b, s32 c) { wk_record(WK_MOVE, rec_off(rec), a, b, c); }

static long long wk_gen(int kind, long long a, long long b, long long c) {
    FT_CHECK(kind == FTG_22A8 || kind == FTG_2488);
    /* logs +0x44 as the call finds it, before the rewrite: the three f44 stores show here */
    wk_record(kind, rec_off((void *)(intptr_t)a), b, c, s16at(wk_ram + WK_REC + 0x44 /* PS1-layout */));
    return 0;
}

static void model(void) {
    u8 *r = wk_ram + WK_REC;
    s32 d = wk_turn((SVECTOR *)(r + 0x14 /* PS1-layout */), (SVECTOR *)Player_work_pos, (s16)s16at(r + 0x56 /* PS1-layout */), 0x80);
    w16(r + 0x56 /* PS1-layout */, (r16(r + 0x56 /* PS1-layout */) + (u32)d) & 0xFFF);
    if (r[0xA7] /* PS1-layout */ != 0) {
        wk_gen(FTG_22A8, (long long)(intptr_t)r, 5, 0);
        r[0x0A] /* PS1-layout */ = (u8)(r[0x0A] /* PS1-layout */ + 1);
        return;
    }
    if (r[0xA4] /* PS1-layout */ == 3) w16(r + 0x44 /* PS1-layout */, (u32)-0x600);
    if (r[0xA4] /* PS1-layout */ == 9) w16(r + 0x44 /* PS1-layout */, (u32)-0x400);
    if (r[0xA4] /* PS1-layout */ == 0xB) w16(r + 0x44 /* PS1-layout */, 0);
    wk_gen(FTG_2488, (long long)(intptr_t)r, 0, 0);
    wk_move(r, s16at(r + 0x44 /* PS1-layout */), s16at(r + 0x46 /* PS1-layout */), s16at(r + 0x48 /* PS1-layout */));
}

static void run(void (*fn)(StgRec *)) {
    u8 *keep = malloc(PS1_RAM_SIZE), *want = malloc(PS1_RAM_SIZE);
    FT_CHECK(keep && want);
    if (!keep || !want) { free(keep); free(want); return; }
    memcpy(keep, ps1ram, PS1_RAM_SIZE);
    for (wk_case = 0; wk_case < 192; wk_case++) {
        unsigned j;
        u8 *r = ps1ram + WK_REC;
        for (j = 0; j < WK_LEN; j++) r[j] = (u8)(j * 67 + wk_case * 23 + 11);
        {
            static const u8 kinds[] = {3, 9, 0xB, 0, 2, 4, 8, 0xA, 0xC, 0x83, 0x89, 0x8B};
            r[0xA7] /* PS1-layout */ = (u8)(wk_case % 3 == 0 ? (wk_case & 4 ? 0x80 : 1) : 0);
            r[0xA4] /* PS1-layout */ = kinds[(wk_case / 3) % 12];
        }
        memcpy(want, ps1ram, PS1_RAM_SIZE);
        memset(wk_want, 0, sizeof wk_want);
        memset(wk_got, 0, sizeof wk_got);
        wk_n_want = wk_n_got = 0;
        wk_ram = want; wk_log = wk_want; wk_n = &wk_n_want;
        model();
        wk_ram = ps1ram; wk_log = wk_got; wk_n = &wk_n_got;
        fn((StgRec *)(ps1ram + WK_REC));
        FT_CHECK(memcmp(ps1ram, want, PS1_RAM_SIZE) == 0);
        FT_CHECK(wk_n_got == wk_n_want);
        FT_CHECK(memcmp(wk_got, wk_want, sizeof wk_got) == 0);
    }
    memcpy(ps1ram, keep, PS1_RAM_SIZE);
    free(keep);
    free(want);
}

void functest_st13_Stg_actor_spark_attack_backstep(void) {
    FtTurn *old_turn = ft_hook_Bearing_step_yaw;
    FtMove *old_move = ft_hook_Actor_move_by_heading;
    FtGenHook *old_gen = ft_gen_hook;
    ft_hook_Bearing_step_yaw = wk_turn;
    ft_hook_Actor_move_by_heading = wk_move;
    ft_gen_hook = wk_gen;
    run(st13__Stg_actor_spark_attack_backstep);
    run(st1a__Stg_actor_spark_attack_backstep);
    ft_hook_Bearing_step_yaw = old_turn;
    ft_hook_Actor_move_by_heading = old_move;
    ft_gen_hook = old_gen;
}
