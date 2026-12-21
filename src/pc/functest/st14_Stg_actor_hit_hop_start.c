/* DATA-OK: synthetic fixtures. Family 542 (148 B, MATCHING, three copies: st09 Stg_actor_hit_hop_start, st14 Stg_actor_hit_hop_start, st1a
 * Stg_actor_hit_hop_start; the st14 body changed in m7-stgunblock5 r1's formlint repair: the two (s16) casts on the f56 stores
 * dropped). Each copy calls its own overlay's copy of Stg_actor_airborne_move (family 589: st09 was func_8010E360, st14
 * func_8010C4B4, st1a func_8010E588), which runs for real here. The model is written from the st14 asm with the record's asm offsets
 * (PS1-layout), never from the C:
 *   Sound_queue_command_at(0x197, r+0x14); v = Bearing_turn_quadrant(r+0x14, r+0x370, lh +0x56, 0); sh (v & 0xFFFF0000) ? (v + 0x800) &
 *   0xFFF : v at +0x56; sh 0x80 at +0x44, -0x280 at +0x46, 0x40 at +0x4E; then (589) sb 1 at +0x74,
 *   Actor_move_by_heading(r, lh +0x44, lh +0x46, lh +0x48), sh lhu +0x46 + lhu +0x4E at +0x46.
 * The three callees are recording doubles; the log holds each call's arguments and a hash of the record at the call
 * (the stores before a call show there); the move double rewrites +0x46 and +0x4E, so 589 must reload them. */
#include "functest.h"
#include "wraps.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

void st09__Stg_actor_hit_hop_start(void *);
void st14__Stg_actor_hit_hop_start(void *);
void st1a__Stg_actor_hit_hop_start(void *);

#define HH_REC 0x150000u
#define HH_LEN 0x400u
enum { HH_SOUND = 1, HH_BEAR, HH_MOVE };

typedef struct {
    long long kind, a, b, c, d, h;
} HhCall;
static HhCall hh_want[4], hh_got[4], *hh_log;
static unsigned hh_n_want, hh_n_got, *hh_n;
static u8 *hh_ram;
static unsigned hh_case;

static void w16(u8 *p, u32 v) { u16 x = (u16)v; memcpy(p, &x, 2); }
static u32 r16(const u8 *p) { u16 x; memcpy(&x, p, 2); return x; }
static s32 s16at(const u8 *p) { return (s16)r16(p); }
static long long off(const void *p) { return (long long)((const u8 *)p - hh_ram); }

static u32 hh_hash(void) {
    u32 h = 2166136261u, k;
    for (k = 0; k < HH_LEN; k++) h = (h ^ hh_ram[HH_REC + k]) * 16777619u;
    return h;
}

static void hh_record(int kind, long long a, long long b, long long c, long long d) {
    unsigned k = *hh_n;
    HhCall *e = &hh_log[k < 4 ? k : 3];
    (*hh_n)++;
    e->kind = kind;
    e->a = a;
    e->b = b;
    e->c = c;
    e->d = d;
    e->h = hh_hash();
}

static void hh_sound(s16 id, void *pos) { hh_record(HH_SOUND, id, off(pos), 0, 0); }

static s32 hh_bear(void *pos, u8 *sub, s16 angle, s32 flag) {
    static const s32 res[] = {0, 0x7FF, 0x10000, -1, 0x8000, 0xFFFF, 0x12345, -0x800, 0x0FFF0000, 0x123};
    hh_record(HH_BEAR, off(pos), off(sub), angle, flag);
    return res[hh_case % 10];
}

static void hh_move(u8 *rec, s32 a, s32 b, s32 c) {
    u8 *r = hh_ram + HH_REC;
    hh_record(HH_MOVE, off(rec), a, b, c);
    /* PS1-layout: rewrites +0x46 and +0x4E, which 589 reloads after the call */
    w16(r + 0x46, 0x1234u + hh_case * 0x101u);
    w16(r + 0x4E, 0xF00Du - hh_case * 3u);
}

static void model(void) {
    u8 *r = hh_ram + HH_REC;
    s32 v;
    /* PS1-layout: the record's asm offsets (the header comment lists them) */
    hh_sound(0x197, r + 0x14); /* PS1-layout */
    v = hh_bear(r + 0x14, r + 0x370, (s16)s16at(r + 0x56), 0); /* PS1-layout */
    w16(r + 0x56, (v & 0xFFFF0000) ? ((u32)v + 0x800) & 0xFFF : (u32)v); /* PS1-layout */
    w16(r + 0x44, 0x80); /* PS1-layout */
    w16(r + 0x46, (u32)-0x280); /* PS1-layout */
    w16(r + 0x4E, 0x40); /* PS1-layout */
    r[0x74] = 1; /* PS1-layout */
    hh_move(r, s16at(r + 0x44), s16at(r + 0x46), s16at(r + 0x48)); /* PS1-layout */
    w16(r + 0x46, r16(r + 0x46) + r16(r + 0x4E)); /* PS1-layout */
}

static void run(void (*fn)(void *)) {
    u8 *keep = malloc(PS1_RAM_SIZE), *want = malloc(PS1_RAM_SIZE);
    FT_CHECK(keep && want);
    if (!keep || !want) { free(keep); free(want); return; }
    memcpy(keep, ps1ram, PS1_RAM_SIZE);
    for (hh_case = 0; hh_case < 80; hh_case++) {
        unsigned j;
        for (j = 0; j < HH_LEN; j++) ps1ram[HH_REC + j] = (u8)(j * 67 + hh_case * 23 + 11);
        memcpy(want, ps1ram, PS1_RAM_SIZE);
        memset(hh_want, 0, sizeof hh_want);
        memset(hh_got, 0, sizeof hh_got);
        hh_n_want = hh_n_got = 0;
        hh_ram = want; hh_log = hh_want; hh_n = &hh_n_want;
        model();
        hh_ram = ps1ram; hh_log = hh_got; hh_n = &hh_n_got;
        fn(ps1ram + HH_REC);
        FT_CHECK(memcmp(ps1ram, want, PS1_RAM_SIZE) == 0);
        FT_CHECK(hh_n_got == hh_n_want);
        FT_CHECK(memcmp(hh_got, hh_want, sizeof hh_got) == 0);
    }
    memcpy(ps1ram, keep, PS1_RAM_SIZE);
    free(keep);
    free(want);
}

void functest_st14_Stg_actor_hit_hop_start(void) {
    FtSound *old_sound = ft_hook_Sound_queue_command_at;
    FtBearingTurn *old_bear = ft_hook_Bearing_turn_quadrant;
    FtMove *old_move = ft_hook_Actor_move_by_heading;
    ft_hook_Sound_queue_command_at = hh_sound;
    ft_hook_Bearing_turn_quadrant = hh_bear;
    ft_hook_Actor_move_by_heading = hh_move;
    run(st09__Stg_actor_hit_hop_start);
    run(st14__Stg_actor_hit_hop_start);
    run(st1a__Stg_actor_hit_hop_start);
    ft_hook_Sound_queue_command_at = old_sound;
    ft_hook_Bearing_turn_quadrant = old_bear;
    ft_hook_Actor_move_by_heading = old_move;
}
