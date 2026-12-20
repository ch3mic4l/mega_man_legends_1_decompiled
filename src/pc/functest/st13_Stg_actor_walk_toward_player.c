/* DATA-OK: synthetic fixtures. Family 857 (256 B, MATCHING, two copies: st13 Stg_actor_walk_toward_player, st1a Stg_actor_walk_toward_player; the st1a
 * body changed in m7-stgunblock5 r1's formlint repair: `kind` u8 -> u32 and the (s16)/(u16) casts on the f56 store
 * dropped). The model is written from the st13 asm with the record's asm offsets (PS1-layout), never from the C:
 *   d = Bearing_step_yaw(r+0x14, Player_work_pos, lh +0x56, 0x40); sh (lhu +0x56 + d) & 0xFFF at +0x56 (a reload after the call).
 *   lw +0x4F0 != 0 and lbu +0x06 & 0x80: rand() & 1 ? A(r) : (B(r), Actor_move_by_heading(r, lh +0x44, lh +0x46, lh +0x48));
 *   return. Else Actor_anim_tick_b(r); Actor_move_by_heading(r, lh +0x44, lh +0x46, lh +0x48); k = lbu +0xA4 (a reload);
 *   k == 5 or k == 0x13: Sound_queue_command_at(0x1B7, r+0x14).
 * A and B are the copies' own overlay routines (st13 Stg_actor_start_spark_attack / Stg_actor_return_to_chase, st1a Stg_actor_start_spark_attack /
 * Stg_actor_return_to_chase), recording doubles (FTG_D). Every call rewrites +0x44..+0x49 and +0xA4, so the later reads must
 * reload them; +0x56 is left alone (the C reads it and calls Bearing_step_yaw in one expression, and the real callee
 * never writes the record), so the stored angle stays observable. */
#include "functest.h"
#include "wraps.h"
#include "ovl/stgrec.h"
#include "playerpos.h"
#include "runtime.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

void st13__Stg_actor_walk_toward_player(StgRec *);
void st1a__Stg_actor_walk_toward_player(StgRec *);

#define WK_REC 0x150000u
#define WK_LEN 0x520u
enum { WK_TURN = 1, WK_MOVE, WK_SOUND };
typedef struct {
    int kind;
    long long a, b, c, d;
} WkCall;
static WkCall wk_want[8], wk_got[8], *wk_log;
static unsigned wk_n_want, wk_n_got, *wk_n;
static u8 *wk_ram;
static unsigned wk_case;
static int wk_a_kind, wk_b_kind;

static void w16(u8 *p, u32 v) { u16 x = (u16)v; memcpy(p, &x, 2); }
static u32 r16(const u8 *p) { u16 x; memcpy(&x, p, 2); return x; }
static s32 s16at(const u8 *p) { return (s16)r16(p); }
static u32 r32(const u8 *p) { u32 x; memcpy(&x, p, 4); return x; }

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
    /* PS1-layout: the record's asm offsets +0x44, +0x46, +0x48 and +0xA4 */
    w16(r + 0x44, 0x8100u + wk_case * 3 + k);
    w16(r + 0x46, 0x0200u + wk_case + k * 7);
    w16(r + 0x48, 0xF000u - wk_case - k);
    r[0xA4] = (u8)((wk_case + k) % 4 == 0 ? 5 : (wk_case + k) % 4 == 1 ? 0x13 : (wk_case * 5 + k) & 0xFF);
    return k;
}

static long long rec_off(const void *p) { return (long long)((const u8 *)p - wk_ram); }

static s32 wk_turn(SVECTOR *a, SVECTOR *b, s16 base, s32 lim) {
    static const s32 res[] = {0, 0x123, -0x456, 0x7FFF, -0x8000, 0x10001, -1, 0xFFF};
    unsigned k = wk_record(WK_TURN, rec_off(a), (u8 *)b == (u8 *)Player_work_pos, base, lim);
    return res[(wk_case + k) % 8];
}

static void wk_move(u8 *rec, s32 a, s32 b, s32 c) { wk_record(WK_MOVE, rec_off(rec), a, b, c); }

static void wk_sound(s16 id, void *pos) { wk_record(WK_SOUND, id, rec_off(pos), 0, 0); }

static long long wk_gen(int kind, long long a, long long b, long long c) {
    unsigned k;
    (void)b; (void)c;
    if (kind == FTG_RAND) {
        k = wk_record(kind, 0, 0, 0, 0);
        return (long long)(wk_case / 2 + k) * 0x9E37u;
    }
    FT_CHECK(kind == FTG_2488 || kind == wk_a_kind || kind == wk_b_kind);
    wk_record(kind, rec_off((void *)(intptr_t)a), 0, 0, 0);
    return 0;
}

static void model(void) {
    u8 *r = wk_ram + WK_REC;
    s32 d = wk_turn((SVECTOR *)(r + 0x14 /* PS1-layout */), (SVECTOR *)Player_work_pos, (s16)s16at(r + 0x56 /* PS1-layout */), 0x40);
    w16(r + 0x56 /* PS1-layout */, (r16(r + 0x56 /* PS1-layout */) + (u32)d) & 0xFFF);
    if (r32(r + 0x4F0 /* PS1-layout */) != 0 && (r[0x06] /* PS1-layout */ & 0x80)) {
        if (wk_gen(FTG_RAND, 0, 0, 0) & 1) {
            wk_gen(wk_a_kind, (long long)(intptr_t)r, 0, 0);
            return;
        }
        wk_gen(wk_b_kind, (long long)(intptr_t)r, 0, 0);
        wk_move(r, s16at(r + 0x44 /* PS1-layout */), s16at(r + 0x46 /* PS1-layout */), s16at(r + 0x48 /* PS1-layout */));
        return;
    }
    wk_gen(FTG_2488, (long long)(intptr_t)r, 0, 0);
    wk_move(r, s16at(r + 0x44 /* PS1-layout */), s16at(r + 0x46 /* PS1-layout */), s16at(r + 0x48 /* PS1-layout */));
    if (r[0xA4] /* PS1-layout */ == 5 || r[0xA4] /* PS1-layout */ == 0x13) wk_sound(0x1B7, r + 0x14 /* PS1-layout */);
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
        /* the word +0x4F0 zero or not (each byte lane), f06 mask 0x80 set or clear */
        memset(r + 0x4F0 /* PS1-layout */, 0, 4);
        if (wk_case % 5) r[0x4F0 + (wk_case % 5) - 1] /* PS1-layout */ = (u8)(1 << (wk_case % 8));
        r[0x06] /* PS1-layout */ = (u8)((wk_case / 5) % 2 ? 0x80 | wk_case : 0x7F & wk_case);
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

void functest_st13_Stg_actor_walk_toward_player(void) {
    FtTurn *old_turn = ft_hook_Bearing_step_yaw;
    FtMove *old_move = ft_hook_Actor_move_by_heading;
    FtSound *old_sound = ft_hook_Sound_queue_command_at;
    FtGenHook *old_gen = ft_gen_hook;
    ft_hook_Bearing_step_yaw = wk_turn;
    ft_hook_Actor_move_by_heading = wk_move;
    ft_hook_Sound_queue_command_at = wk_sound;
    ft_gen_hook = wk_gen;
    wk_a_kind = FTG_ST13_1C4C;
    wk_b_kind = FTG_ST13_1BD8;
    run(st13__Stg_actor_walk_toward_player);
    wk_a_kind = FTG_ST1A_7820;
    wk_b_kind = FTG_ST1A_77AC;
    run(st1a__Stg_actor_walk_toward_player);
    ft_hook_Bearing_step_yaw = old_turn;
    ft_hook_Actor_move_by_heading = old_move;
    ft_hook_Sound_queue_command_at = old_sound;
    ft_gen_hook = old_gen;
}
