/* DATA-OK: synthetic fixture; offsets, constants and call order transcribed from the PS1 asm (st03 Stg_forest_script_walk_on_cue.s, 360 B).
 * The scripted walk on scene flag 0x609, by the state byte +0xA: 0 stores state + 1 and falls into 1; 1 calls Sce_flag_test(0x609)
 * and, when nonzero, Sce_flag_clear(0x609), re-reads the state after it and stores fAC = 2, state + 1 and the halfword +0x34C
 * (sub +4) = 0x5A; 2 calls Bearing_step_yaw(rec + 0x14, St03_forest_script_walk_target, (s16)f56, 0x50), re-reads f56 and stores (f56 + r) & 0xFFF,
 * calls Actor_move_by_heading(rec, 0x140, 0, 0) and Contact_move_actor(rec), then reads the s16 pos.x (+0x14) and pos.z (+0x18) and the s16
 * words St03_forest_script_walk_target / D_801170A8: when dx*dx + dz*dz (32-bit, signed compare, slti) < 0x800 it calls Sce_flag_set(0x607) and
 * stores the re-read state + 1; then, when the signed byte fA6 is 1, Sound_queue_command(0x10B, 0, 0). Other states do nothing.
 * The doubles log their arguments and change the state byte, f56, the position and fA6, so every re-read is observable. */
#include "functest.h"
#include "wraps.h"
#include "ovl/stgrec.h"
#include "memmap.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>

void st03__Stg_forest_script_walk_on_cue(StgRec *rec);

#define REC 0x1E0000u
#define WIN 0x400u
#define TGT 0x1170A4u /* St03_forest_script_walk_target (D_801170A8 is its +4) */
typedef struct { u32 kind, a, b, c, d; } Ev;
typedef struct { unsigned n; Ev e[8]; } Log;
static u8 win_init[WIN], win_model[WIN], saved[PS1_RAM_SIZE];
static Log actual, expected;
static s32 flag_ret, turn_ret;
static s16 move_x, step_z;
static u8 step_a6;

static void put(Log *l, u32 kind, u32 a, u32 b, u32 c, u32 d) {
    if (l->n < 8) { Ev *e = &l->e[l->n]; e->kind = kind; e->a = a; e->b = b; e->c = c; e->d = d; }
    ++l->n;
}
static void w16(u8 *base, u32 o, s16 v) { memcpy(base + o, &v, 2); }
static s16 r16(const u8 *base, u32 o) { s16 v; memcpy(&v, base + o, 2); return v; }
static s32 flag_double(u32 n) { put(&actual, 1, n, 0, 0, 0); return flag_ret; }
static s32 turn_double(SVECTOR *a, SVECTOR *b, s16 base, s32 lim) {
    put(&actual, 5, (u32)((u8 *)a - ps1ram), (u32)((u8 *)b - ps1ram), (u32)(s32)base, (u32)lim);
    ps1ram[REC + 0x56] += 0x11; /* PS1-layout: f56 changes under the call */
    return turn_ret;
}
static void move_double(u8 *rec, s32 a, s32 b, s32 c) {
    put(&actual, 6, (u32)(rec - ps1ram), (u32)a, (u32)b, (u32)c);
    w16(ps1ram, REC + 0x14, move_x);
}
static long long gen(int kind, long long a, long long b, long long c) {
    if (kind == FTG_DCD0) { put(&actual, 2, (u32)a, 0, 0, 0); ps1ram[REC + 0xA] += 0x20; }
    else if (kind == FTG_DA8C) { put(&actual, 3, (u32)a, 0, 0, 0); ps1ram[REC + 0xA] += 0x40; }
    else if (kind == FTG_B414) {
        put(&actual, 7, (u32)((u8 *)(intptr_t)a - ps1ram), 0, 0, 0);
        w16(ps1ram, REC + 0x18, step_z); ps1ram[REC + 0xA6] = step_a6;
    } else if (kind == FTG_A008) put(&actual, 8, (u32)a, (u32)b, (u32)c, 0);
    else put(&actual, 99, (u32)kind, 0, 0, 0);
    return 0;
}

#define M8(o) win_model[(o)]
/* The asm. flaw 1: an unsigned distance compare; flaw 2: f56 not re-read after Bearing_step_yaw. */
static void model(unsigned flaw) {
    u8 st = M8(0xA);
    s32 dx, dz;
    u16 f56;
    if (st == 0) { M8(0xA) = 1; st = 1; }
    if (st == 1) {
        put(&expected, 1, 0x609, 0, 0, 0);
        if (flag_ret == 0) return;
        put(&expected, 2, 0x609, 0, 0, 0);
        M8(0xA) += 0x20;
        M8(0xAC) = 2; M8(0xA) = (u8)(M8(0xA) + 1); w16(win_model, 0x34C, 0x5A);
        return;
    }
    if (st != 2) return;
    f56 = (u16)r16(win_model, 0x56);
    put(&expected, 5, REC + 0x14, TGT, (u32)(s32)(s16)f56, 0x50);
    M8(0x56) += 0x11;
    if (flaw != 2) f56 = (u16)r16(win_model, 0x56);
    w16(win_model, 0x56, (s16)((f56 + (u32)turn_ret) & 0xFFF));
    put(&expected, 6, REC, 0x140, 0, 0);
    w16(win_model, 0x14, move_x);
    put(&expected, 7, REC, 0, 0, 0);
    w16(win_model, 0x18, step_z); M8(0xA6) = step_a6;
    dx = r16(win_model, 0x14) - r16(ps1ram, TGT);
    dz = r16(win_model, 0x18) - r16(ps1ram, TGT + 4);
    if (flaw == 1 ? (u32)dx * (u32)dx + (u32)dz * (u32)dz < 0x800u
                  : (s32)((u32)dx * (u32)dx + (u32)dz * (u32)dz) < 0x800) {
        put(&expected, 3, 0x607, 0, 0, 0);
        M8(0xA) += 0x40;
        M8(0xA) = (u8)(M8(0xA) + 1);
    }
    if ((s8)M8(0xA6) == 1) put(&expected, 8, 0x10B, 0, 0, 0);
}
void functest_st03_Stg_forest_script_walk_on_cue(void) {
    /* (pos.x, pos.z, St03_forest_script_walk_target, D_801170A8): inside, on the 0x800 edge, just inside, and an overflowing square (negative: inside) */
    static const s16 geo[][4] = {{0x100, -0x40, 0x100, -0x40}, {0x120, 0x20, 0x100, 0}, {0x11F, 0x20, 0x100, 0},
                                 {0x7FFF, 0, -0x8000, 0}, {0x400, 0x400, 0, 0}};
    static const u8 a6s[] = {1, 0, 0x81, 2};
    static const s32 turns[] = {0, 0x7FF, -3};
    unsigned st, fl, g, a, t, flaw, kills[3] = {0}, cases = 0;
    FtGenHook *old_gen = ft_gen_hook;
    memcpy(saved, ps1ram, sizeof saved);
    ft_hook_Sce_flag_test = flag_double; ft_hook_Bearing_step_yaw = turn_double; ft_hook_Actor_move_by_heading = move_double;
    ft_gen_hook = gen;
    for (st = 0; st < 5; ++st) for (fl = 0; fl < 2; ++fl) for (g = 0; g < 5; ++g)
    for (a = 0; a < 4; ++a) for (t = 0; t < 3; ++t) {
        unsigned i;
        for (i = 0; i < WIN; ++i) win_init[i] = (u8)(0x3D + i * 5);
        win_init[0xA] = (u8)(st == 4 ? 0xFF : st);
        win_init[0xA6] = a6s[(a + 1) & 3]; /* changed by Contact_move_actor's double */
        w16(win_init, 0x14, (s16)(geo[g][0] ^ 0x5555)); /* replaced by Actor_move_by_heading's double */
        w16(win_init, 0x18, (s16)(geo[g][1] ^ 0x2222)); /* replaced by Contact_move_actor's double */
        move_x = geo[g][0]; step_z = geo[g][1]; step_a6 = a6s[a];
        w16(ps1ram, TGT, geo[g][2]); w16(ps1ram, TGT + 2, 0x1357); w16(ps1ram, TGT + 4, geo[g][3]);
        flag_ret = fl ? -1 : 0; turn_ret = turns[t];
        memcpy(ps1ram + REC, win_init, WIN);
        memset(&actual, 0, sizeof actual); memset(&expected, 0, sizeof expected);
        memcpy(win_model, win_init, WIN); model(0);
        st03__Stg_forest_script_walk_on_cue((StgRec *)(ps1ram + REC));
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
    FT_CHECK(cases == 600 && kills[1] > 0 && kills[2] > 0);
    ft_hook_Sce_flag_test = NULL; ft_hook_Bearing_step_yaw = NULL; ft_hook_Actor_move_by_heading = NULL; ft_gen_hook = old_gen;
    memcpy(ps1ram + TGT, saved + TGT, 6);
    FT_CHECK(memcmp(ps1ram, saved, REC) == 0 && memcmp(ps1ram + REC + WIN, saved + REC + WIN, PS1_RAM_SIZE - REC - WIN) == 0);
    memcpy(ps1ram, saved, sizeof saved);
}
