/* DATA-OK: synthetic fixture. Model transcribed from B6C..C8C: read word +10;
 * if zero, mode(1), clear BBCC0, set bit 1 through +2C, clear it through +30,
 * five byte counter stores, effect(40,80), and two six-argument spawn calls.
 * Mode changes pointers and +10; alias placements expose the global-store order.
 * The model compares complete RAM and call-entry record/object/counter snapshots. */
#include "functest.h"
#include "wraps.h"
#include "ovl/stgrec.h"
#include "memmap.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>

void st02__Stg_scene_pair_spawn(StgHdlRec *);
void __real_st02__St02_request_stage_2_entry(s8);
u8 *__real_st02__Stg_particle_emitter_spawn_warmed(u16 *, u8, u8, s16, u32, u8);
#define REC 0x1E0000u
#define A 0x1F0000u
#define B 0x1F1000u
#define FLAG 0xBBCC0u
#define COUNTERS 0x10A5E4u
typedef struct { u32 kind, args[5]; s16 pos[3]; u8 rec[0x40], flags[3], counters[0x11]; } Call;
typedef struct { unsigned n; Call c[4]; } Log;
static u8 saved[PS1_RAM_SIZE], initial[PS1_RAM_SIZE], image[PS1_RAM_SIZE];
static u8 scratch[PS1_SCRATCH_SIZE];
static Log actual, expected;
static u32 obj_a, obj_b;
static int active, script;
static u32 rd32(const u8 *p) { u32 v; memcpy(&v, p, 4); return v; }
static void wr32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static void record(Log *l, const u8 *ram, u32 kind, u32 a, u32 b, u32 c, u32 d, u32 e, const s16 *pos) {
    if (l->n < 4) {
        Call *x = &l->c[l->n];
        x->kind = kind; x->args[0] = a; x->args[1] = b; x->args[2] = c; x->args[3] = d; x->args[4] = e;
        if (pos) memcpy(x->pos, pos, sizeof x->pos);
        memcpy(x->rec, ram + REC, sizeof x->rec);
        x->flags[0] = ram[obj_a]; x->flags[1] = ram[obj_b]; x->flags[2] = ram[FLAG];
        memcpy(x->counters, ram + COUNTERS, sizeof x->counters);
    }
    ++l->n;
}
static void mode_effect(u8 *ram) {
    if (script) {
        wr32(ram + REC + 0x10, 1);
        wr32(ram + REC + 0x2C, PS1_KSEG0_BASE + obj_a);
        wr32(ram + REC + 0x30, PS1_KSEG0_BASE + obj_b);
    }
}
void st02__St02_request_stage_2_entry(s8 mode) {
    if (!active) { __real_st02__St02_request_stage_2_entry(mode); return; }
    record(&actual, ps1ram, 1, (u32)(s32)mode, 0, 0, 0, 0, NULL);
    mode_effect(ps1ram);
}
u8 *st02__Stg_particle_emitter_spawn_warmed(u16 *pos, u8 a, u8 b, s16 n, u32 w, u8 flag) {
    if (!active) return __real_st02__Stg_particle_emitter_spawn_warmed(pos, a, b, n, w, flag);
    record(&actual, ps1ram, 3, a, b, (u32)(s32)n, w, flag, (s16 *)pos);
    ps1ram[REC + 0x3C] ^= 0x5A;
    return ps1ram + A;
}
static long long hook(int kind, long long a, long long b, long long c) {
    (void)c;
    record(&actual, ps1ram, kind == FTG_EE90 ? 2 : 99, (u32)a, (u32)b, 0, 0, 0, NULL);
    ps1ram[REC + 0x3D] ^= 0xA5;
    return 0;
}
static void model(unsigned flaw) {
    static const s16 positions[2][3] = {{-0x7DA, -0x17, 0x82A}, {-0x7BC, -0x64, 0x88E}};
    u32 a, b; unsigned i;
    if (rd32(image + REC + 0x10) != 0) return;
    record(&expected, image, 1, 1, 0, 0, 0, 0, NULL); mode_effect(image);
    image[FLAG] = 0;
    a = rd32(image + REC + 0x2C) & 0x1FFFFFu;
    image[a] |= flaw == 1 ? 1 : 2;
    b = rd32(image + REC + 0x30) & 0x1FFFFFu;
    image[b] &= 0xFD;
    image[COUNTERS] = 1; image[COUNTERS + 12] = 0x20;
    image[COUNTERS + 8] = 0x20; image[COUNTERS + 4] = 0x20; image[COUNTERS + 16] = 2;
    record(&expected, image, 2, 0x40, 0x80, 0, 0, 0, NULL); image[REC + 0x3D] ^= 0xA5;
    for (i = 0; i < 2; ++i) {
        record(&expected, image, 3, 0x18, 0, 0x1E, flaw == 2 ? 0xFFFFFFFEu : 0xFFFFFFFDu, 1, positions[i]);
        image[REC + 0x3C] ^= 0x5A;
    }
}
void functest_st02_Stg_scene_pair_spawn(void) {
    static const u32 states[] = {0, 1, (1u << 31), 0xFFFFFFFFu};
    unsigned state, place, flags, flaw, kills[3] = {0};
    FtGenHook *old_hook = ft_gen_hook;
    memcpy(saved, ps1ram, sizeof saved); memcpy(scratch, g_scratch, sizeof scratch);
    active = 1; ft_gen_hook = hook;
    for (state = 0; state < 4; ++state) for (place = 0; place < 4; ++place)
    for (flags = 0; flags < 4; ++flags) for (script = 0; script < 2; ++script) {
        obj_a = place == 1 || place == 3 ? FLAG : A;
        obj_b = place == 2 || place == 3 ? obj_a : B;
        memset(ps1ram, 0x6D, PS1_RAM_SIZE);
        wr32(ps1ram + REC + 0x10, states[state]);
        wr32(ps1ram + REC + 0x2C, PS1_KSEG0_BASE + (script ? A : obj_a));
        wr32(ps1ram + REC + 0x30, PS1_KSEG0_BASE + (script ? B : obj_b));
        ps1ram[obj_a] = (u8)(flags * 0x55); ps1ram[obj_b] = (u8)(0xFF - flags * 0x55);
        memcpy(initial, ps1ram, sizeof initial); memcpy(image, initial, sizeof image);
        memset(&actual, 0, sizeof actual); memset(&expected, 0, sizeof expected); model(0);
        st02__Stg_scene_pair_spawn((StgHdlRec *)(ps1ram + REC));
        FT_CHECK(actual.n == (states[state] == 0 ? 4u : 0u));
        FT_CHECK(memcmp(&actual, &expected, sizeof actual) == 0);
        FT_CHECK(memcmp(ps1ram, image, sizeof image) == 0);
        FT_CHECK(memcmp(g_scratch, scratch, sizeof scratch) == 0);
        for (flaw = 1; flaw <= 2; ++flaw) {
            memcpy(image, initial, sizeof image); memset(&expected, 0, sizeof expected); model(flaw);
            if (memcmp(&actual, &expected, sizeof actual) || memcmp(ps1ram, image, sizeof image)) ++kills[flaw];
        }
    }
    FT_CHECK(kills[1] && kills[2]);
    active = 0; ft_gen_hook = old_hook;
    memcpy(ps1ram, saved, sizeof saved); memcpy(g_scratch, scratch, sizeof scratch);
}
