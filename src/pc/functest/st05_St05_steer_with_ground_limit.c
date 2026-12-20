/* DATA-OK: synthetic fixture; offsets, constants and call order transcribed from the PS1 asm (st05 St05_steer_with_ground_limit.s, 376 B).
 * The steering step, by the state byte +0xA: 0 stores state 1, f44 = 0xC0, f66 = 0x18, fAC = 9 and runs state 1; other states skip
 * to the sound test. State 1: Bearing_step_yaw(player + 0x14 (Player_work), rec + 0x14, (s16)f56, 0x18); f56 re-read, + r, & 0xFFF;
 * Actor_move_by_heading(rec, (s16)f44 read after the turn, 0, 0); c = Contact_move_actor(rec); h = Record_height_probe(rec); pos.y (+0x16) = h and
 * the word +0x20 = h << 16. When c & 0xF00, or (s16)pos.y - (s16)+0x2E >= 0x11: the 8 bytes +0x2C.. go to +0x14.., the four
 * words +0x34.. to +0x1C.., and f56 += 0x800 (& 0xFFF). Then the halfword +0x34A (sub f2/cnt) & 0x1FF == 0 sets f09 = 1 and
 * the halfword +0xA (state, f0B) = 0. Last, for every state, the byte fA4 == 0 or 8 plays Sound_queue_command_at(0xD7, rec + 0x14).
 * The doubles log their arguments and change f56, f44, pos, +0x2E, the sub halfword and fA4, so every re-read is observable. */
#include "functest.h"
#include "wraps.h"
#include "ovl/stgrec.h"
#include "memmap.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>

void st05__St05_steer_with_ground_limit(StgRec *rec);

#define REC 0x1E0000u
#define WIN 0x400u
#define PLPOS 0xB51C4u /* Player_work + 0x14 */
typedef struct { u32 kind, a, b, c, d; } Ev;
typedef struct { unsigned n; Ev e[8]; } Log;
static u8 win_init[WIN], win_model[WIN], saved[PS1_RAM_SIZE];
static Log actual, expected;
static s32 turn_ret, coll_ret, ground_ret;
static s16 pos2y;
static u16 subhalf;
static u8 frame;

static void put(Log *l, u32 kind, u32 a, u32 b, u32 c, u32 d) {
    if (l->n < 8) { Ev *e = &l->e[l->n]; e->kind = kind; e->a = a; e->b = b; e->c = c; e->d = d; }
    ++l->n;
}
static void w16(u8 *base, u32 o, u16 v) { memcpy(base + o, &v, 2); }
static u16 r16(const u8 *base, u32 o) { u16 v; memcpy(&v, base + o, 2); return v; }
static void w32(u8 *base, u32 o, u32 v) { memcpy(base + o, &v, 4); }
static s32 turn_double(SVECTOR *a, SVECTOR *b, s16 base, s32 lim) {
    put(&actual, 1, (u32)((u8 *)a - ps1ram), (u32)((u8 *)b - ps1ram), (u32)(s32)base, (u32)lim);
    ps1ram[REC + 0x56] += 0x11; ps1ram[REC + 0x44] += 3; /* PS1-layout: f56 and f44 change under the call */
    return turn_ret;
}
static void move_double(u8 *rec, s32 a, s32 b, s32 c) {
    put(&actual, 2, (u32)(rec - ps1ram), (u32)a, (u32)b, (u32)c);
    ps1ram[REC + 0x14] ^= 0x77; ps1ram[REC + 0x1C] ^= 0x31; /* PS1-layout */
}
static void sound_double(s16 id, void *pos) { put(&actual, 5, (u32)(s32)id, (u32)((u8 *)pos - ps1ram), 0, 0); }
static long long gen(int kind, long long a, long long b, long long c) {
    (void)b; (void)c;
    if (kind == FTG_B414) {
        put(&actual, 3, (u32)((u8 *)(intptr_t)a - ps1ram), 0, 0, 0);
        w16(ps1ram, REC + 0x2E, (u16)pos2y);
        return coll_ret;
    }
    if (kind == FTG_8E6C) {
        put(&actual, 4, (u32)((u8 *)(intptr_t)a - ps1ram), 0, 0, 0);
        w16(ps1ram, REC + 0x34A, subhalf); ps1ram[REC + 0xA4] = frame;
        return ground_ret;
    }
    put(&actual, 99, (u32)kind, 0, 0, 0);
    return 0;
}

#define M8(o) win_model[(o)]
/* The asm. flaw 1: the wall test on c & 0xFF; flaw 2: no f56 re-read after the turn. */
static void model(unsigned flaw) {
    u8 st = M8(0xA);
    if (st == 0) { M8(0xA) = 1; w16(win_model, 0x44, 0xC0); w16(win_model, 0x66, 0x18); M8(0xAC) = 9; st = 1; }
    if (st == 1) {
        u16 f56 = r16(win_model, 0x56);
        u32 i, words[4];
        put(&expected, 1, PLPOS, REC + 0x14, (u32)(s32)(s16)f56, 0x18);
        M8(0x56) += 0x11; M8(0x44) += 3;
        if (flaw != 2) f56 = r16(win_model, 0x56);
        w16(win_model, 0x56, (u16)((f56 + (u32)turn_ret) & 0xFFF));
        put(&expected, 2, REC, (u32)(s32)(s16)r16(win_model, 0x44), 0, 0);
        M8(0x14) ^= 0x77; M8(0x1C) ^= 0x31;
        put(&expected, 3, REC, 0, 0, 0);
        w16(win_model, 0x2E, (u16)pos2y);
        put(&expected, 4, REC, 0, 0, 0);
        w16(win_model, 0x34A, subhalf); M8(0xA4) = frame;
        w16(win_model, 0x16, (u16)ground_ret);
        w32(win_model, 0x20, (u32)ground_ret << 16);
        if ((coll_ret & (flaw == 1 ? 0xFF : 0xF00)) != 0
            || (s32)(s16)r16(win_model, 0x16) - (s32)(s16)r16(win_model, 0x2E) >= 0x11) {
            memmove(win_model + 0x14, win_model + 0x2C, 8);
            for (i = 0; i < 4; ++i) memcpy(&words[i], win_model + 0x34 + 4 * i, 4);
            for (i = 0; i < 4; ++i) memcpy(win_model + 0x1C + 4 * i, &words[i], 4);
            w16(win_model, 0x56, (u16)((r16(win_model, 0x56) + 0x800) & 0xFFF));
        }
        if ((r16(win_model, 0x34A) & 0x1FF) == 0) { M8(0x9) = 1; w16(win_model, 0xA, 0); }
    }
    if (M8(0xA4) == 0 || M8(0xA4) == 8) put(&expected, 5, 0xD7, REC + 0x14, 0, 0);
}
void functest_st05_St05_steer_with_ground_limit(void) {
    static const s32 colls[] = {0, 0x100, 0x7000F0FF, 0xF00};
    static const s32 grounds[] = {0x40, -0x7FF0, 0x12345};
    static const u16 subs[] = {0, 0x100, 0x200, 0x1FF, 0xFE00};
    static const u8 frames[] = {0, 8, 1, 0x88};
    unsigned st, c, g, d, s, f, flaw, kills[3] = {0}, cases = 0;
    FtGenHook *old_gen = ft_gen_hook;
    memcpy(saved, ps1ram, sizeof saved);
    ft_hook_Bearing_step_yaw = turn_double; ft_hook_Actor_move_by_heading = move_double; ft_hook_Sound_queue_command_at = sound_double;
    ft_gen_hook = gen;
    for (st = 0; st < 3; ++st) for (c = 0; c < 4; ++c) for (g = 0; g < 3; ++g)
    for (d = 0; d < 2; ++d) for (s = 0; s < 5; ++s) for (f = 0; f < 4; ++f) {
        unsigned i;
        for (i = 0; i < WIN; ++i) win_init[i] = (u8)(0x29 + i * 11);
        win_init[0xA] = (u8)st;
        coll_ret = colls[c]; ground_ret = grounds[g]; turn_ret = (s32)(g * 0x3FF) - 1;
        pos2y = (s16)((s16)grounds[g] - (d ? 0x11 : 0x10)); /* the rise test on its edge */
        subhalf = subs[s]; frame = frames[f];
        w16(win_init, 0x34A, (u16)(subs[(s + 1) % 5] ^ 1)); win_init[0xA4] = frames[(f + 2) & 3];
        memcpy(ps1ram + REC, win_init, WIN);
        memset(&actual, 0, sizeof actual); memset(&expected, 0, sizeof expected);
        memcpy(win_model, win_init, WIN); model(0);
        st05__St05_steer_with_ground_limit((StgRec *)(ps1ram + REC));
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
    FT_CHECK(cases == 1440 && kills[1] > 0 && kills[2] > 0);
    ft_hook_Bearing_step_yaw = NULL; ft_hook_Actor_move_by_heading = NULL; ft_hook_Sound_queue_command_at = NULL; ft_gen_hook = old_gen;
    FT_CHECK(memcmp(ps1ram, saved, REC) == 0 && memcmp(ps1ram + REC + WIN, saved + REC + WIN, PS1_RAM_SIZE - REC - WIN) == 0);
    memcpy(ps1ram, saved, sizeof saved);
}
