/* DATA-OK: invented guarded records. Independent byte model of st0e's
 * 80100D88 and 80100EE8: branch, state reload, scene reload and call order. */
#include "functest.h"
#include "wraps.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include "ps1ptr.h"
#include <stdint.h>
#include <string.h>
void st0e__Stg_title_controller_phase_2_cue_row_1(StgRec *);
void st0e__Stg_title_controller_phase_4_start_row_5(StgRec *);
extern s32 D_800C4C58;
#define REC 0x160010u
#define WIN 0x5C4u
static u8 image[WIN];
static unsigned count, seen;
static u8 anim_state, cursor_state;
static s32 scene, anim_scene;
typedef struct { int kind, row; u8 bytes[WIN]; s32 scene; } Event;
static Event events[2];
static void event(int kind, int row) {
    Event *e = &events[count++];
    e->kind = kind; e->row = row; e->scene = scene;
    memcpy(e->bytes, image, WIN);
    if (kind == FTG_22A8) {
        image[16 + 0xA] = anim_state;
        scene = anim_scene;
    } else {
        image[16 + 0x500] ^= (u8)(row + 0x51);
        image[16 + 0xA] = cursor_state;
    }
}
static long long hook(int kind, long long a, long long b, long long c) {
    Event *e;
    FT_CHECK(seen < count);
    if (seen >= count) return 0;
    e = &events[seen++];
    FT_CHECK(kind == e->kind);
    FT_CHECK(memcmp(ps1ram + REC - 16, e->bytes, WIN) == 0);
    FT_CHECK(D_800C4C58 == e->scene);
    if (kind == FTG_22A8) {
        FT_CHECK(a == (long long)(uintptr_t)(ps1ram + REC));
        FT_CHECK(b == e->row && c == 0);
        ps1ram[REC + 0xA] = anim_state;
        D_800C4C58 = anim_scene;
    } else {
        FT_CHECK(a == (s32)(PS1_KSEG0_BASE + REC));
        FT_CHECK(b == (long long)(uintptr_t)(ps1ram + REC + 0x500));
        FT_CHECK(c == e->row);
        ps1ram[REC + 0x500] ^= (u8)(e->row + 0x51);
        ps1ram[REC + 0xA] = cursor_state;
    }
    return 0;
}
static void model(unsigned phase) {
    u8 *r = image + 16;
    /* PS1-layout: byte offsets 0xA (state), 0x500 (script). */
    if (r[0xA] == 0) {
        event(FTG_22A8, phase == 2 ? 0x10 : 0x12);
        if (phase == 4) event(FTG_ST0E_1090, 5);
        r[0xA]++; /* PS1-layout: state byte at 0xA. */
    }
    if (phase == 2 && scene == 0x4B) event(FTG_ST0E_1090, 1);
}
static void run(unsigned phase) {
    static const s32 scenes[] = {-1, 0, 0x4A, 0x4B, 0x4C};
    static const u8 states[] = {0, 1, 127, 255};
    u8 saved[WIN], initial[WIN], want[WIN];
    s32 saved_scene = D_800C4C58, want_scene;
    FtGenHook *saved_hook = ft_gen_hook;
    int saved_gate = ft_st0e_init_wrap;
    unsigned s, v, n, k, q, i;
    memcpy(saved, ps1ram + REC - 16, WIN);
    ft_gen_hook = hook; ft_st0e_init_wrap = 1;
    for (s = 0; s < 4; s++) for (v = 0; v < 5; v++)
    for (n = 0; n < 5; n++) for (k = 0; k < 4; k++) for (q = 0; q < 4; q++) {
        for (i = 0; i < WIN; i++) initial[i] = (u8)(i * 37 + s + v + n);
        initial[16 + 0xA] = states[s];
        anim_state = states[k]; cursor_state = states[q]; anim_scene = scenes[n];
        memcpy(image, initial, WIN); scene = scenes[v]; count = 0;
        model(phase); memcpy(want, image, WIN); want_scene = scene;
        memcpy(ps1ram + REC - 16, initial, WIN); D_800C4C58 = scenes[v]; seen = 0;
        if (phase == 2) st0e__Stg_title_controller_phase_2_cue_row_1((StgRec *)(ps1ram + REC));
        else st0e__Stg_title_controller_phase_4_start_row_5((StgRec *)(ps1ram + REC));
        FT_CHECK(seen == count);
        FT_CHECK(memcmp(ps1ram + REC - 16, want, WIN) == 0);
        FT_CHECK(D_800C4C58 == want_scene);
    }
    memcpy(ps1ram + REC - 16, saved, WIN); D_800C4C58 = saved_scene;
    ft_gen_hook = saved_hook; ft_st0e_init_wrap = saved_gate;
}
static long long sentinel(int kind, long long a, long long b, long long c) {
    FT_CHECK(0); (void)kind; (void)a; (void)b; (void)c; return 0;
}
static void isolated(unsigned phase) {
    static u8 saved_ram[PS1_RAM_SIZE];
    u8 saved_scratch[PS1_SCRATCH_SIZE];
    FtGenHook *prior_hook = ft_gen_hook;
    int prior_gate = ft_st0e_init_wrap;
    s32 prior_scene = D_800C4C58;
    memcpy(saved_ram, ps1ram, sizeof(saved_ram));
    memcpy(saved_scratch, g_scratch, sizeof(saved_scratch));
    ft_gen_hook = sentinel; ft_st0e_init_wrap = 37;
    run(phase);
    /* These assertions observe run's cleanup from its caller. Omitting a
     * restore in run leaves a difference here, including a non-NULL hook. */
    FT_CHECK(memcmp(saved_ram, ps1ram, sizeof(saved_ram)) == 0);
    FT_CHECK(memcmp(saved_scratch, g_scratch, sizeof(saved_scratch)) == 0);
    FT_CHECK(D_800C4C58 == prior_scene);
    FT_CHECK(ft_gen_hook == sentinel);
    FT_CHECK(ft_st0e_init_wrap == 37);
    ft_gen_hook = prior_hook; ft_st0e_init_wrap = prior_gate;
}
void functest_st0e_Stg_title_controller_phase_2_cue_row_1(void) { isolated(2); }
void functest_st0e_Stg_title_controller_phase_4_start_row_5(void) { isolated(4); }
