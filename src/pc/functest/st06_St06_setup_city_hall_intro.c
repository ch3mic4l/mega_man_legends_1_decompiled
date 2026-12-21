/* DATA-OK: synthetic records only. m7-d16sweep6 r1: the word clears of +0xC (f0C..f0F, STG_SET_BYTE_QUAD) in the set-up
 * step of three scene handlers, each run once from that step:
 * - st06 St06_setup_city_hall_intro, f05 0: Camera_init_scene_motion(0, 0, 0); D_800BC7F0[0] = &St06_city_hall_intro_camera_commands, +0xA4 = &St06_city_hall_intro_scene_cues; the clear;
 *   state = 0; f05++; falls into step 1: Actor_end_check(player) (0 here: the player is not touched); Camera_step_scene_script(),
 *   Scene_step_script_record().
 * - st06 St06_setup_scene_with_cd_loads, f05 0: Camera_init_scene_motion(0, 0, 0); state = 0x80; the clear; D_800BC7F0[0] = &St06_cd_load_scene_camera_commands, +0xA4 =
 *   &St06_cd_load_scene_cues; Scene_spawn_record(St06_cd_load_scene_spawn_record); D_800BBA90[0] = St06_cd_load_scene_layer0_init[0], the halfwords D_800BBAB0/D_800BBAB2 =
 *   St06_cd_load_scene_layer0_init +2/+4; f05++; Scene_check_skip_request() (0 here), Camera_step_scene_script(), Scene_step_script_record().
 * - st0e St0e_setup_cutscene, f05 1 with D_80098788 0: the player's byte 0 &= 0xFC; Pool_apply_flags(0x56, 5),
 *   Pool_apply_flags(0x28, 0x80), Camera_init_scene_motion(0, 0, 0); state = 2; the clear; D_800BC7F0[0] = &St0e_cutscene_camera_commands, +0xA4 =
 *   &St0e_cutscene_handler_rows; Scene_spawn_record(St0e_cutscene_spawn_records), Scene_spawn_record(St0e_cutscene_spawn_records + 0x14); Camera_step_scene_script(), Scene_step_script_record(); f05++;
 *   Scene_check_skip_request() (0 here).
 * The callees run through the generic hook (ft_st1a_wrap on); the test checks their order and arguments, the four
 * cleared bytes at the first call after the clear (their neighbours +0xB and +0x10 unchanged), and the record window,
 * the player bytes and the globals afterwards against a model. The four bytes start non-zero. Negative controls: models
 * that clear only f0C/f0D, or that clear +0x10 too, must each differ from the C's image (each counted). Saved and put
 * back: the record window, the player window and the globals written. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>

void st06__St06_setup_city_hall_intro(StgRec *);
void st06__St06_setup_scene_with_cd_loads(StgRec *);
void st0e__St0e_setup_cutscene(StgRec *);
extern u32 D_800BC7F0[];
extern u8 D_80098788;
extern u8 D_800BBA90[];
extern u8 D_800BBAB0[];
extern u8 D_800BBAB2[];
extern u8 St06_city_hall_intro_camera_commands[];
extern u8 St06_city_hall_intro_scene_cues[];
extern u8 St06_cd_load_scene_spawn_record[];
extern u8 St06_cd_load_scene_camera_commands[];
extern u8 St06_cd_load_scene_cues[];
extern u8 St06_cd_load_scene_layer0_init[];
extern u8 St0e_cutscene_spawn_records[];
extern u8 St0e_cutscene_camera_commands[];
extern u32 St0e_cutscene_handler_rows[];

#define W_REC 0x140000u
#define W_PL 0xB51B0u
#define W_WIN 0xB0u
#define W_PLWIN 0x20u

static u8 w_want[W_WIN];
static int w_kind[16];
static long long w_arg[16][3];
static unsigned w_n, w_seen, w_at;

static long long w_hook(int kind, long long a, long long b, long long c) {
    if (w_n < 16) { w_kind[w_n] = kind; w_arg[w_n][0] = a; w_arg[w_n][1] = b; w_arg[w_n][2] = c; }
    if (w_n == w_at) {
        const u8 *r = ps1ram + W_REC;
        if (r[0xC] == 0 && r[0xD] == 0 && r[0xE] == 0 && r[0xF] == 0 && r[0xB] == w_want[0xB] && r[0x10] == w_want[0x10]) w_seen++; /* PS1-layout */
    }
    w_n++;
    return 0;
}

typedef struct {
    u8 rec[W_WIN], pl[W_PLWIN], ba90, bab0[2], bab2[2], b788;
    u32 bc7f0;
    FtGenHook *gen;
    int st1a;
} WSave;
static void w_begin(WSave *s) {
    memcpy(s->rec, ps1ram + W_REC, W_WIN); memcpy(s->pl, ps1ram + W_PL, W_PLWIN);
    s->ba90 = D_800BBA90[0]; memcpy(s->bab0, D_800BBAB0, 2); memcpy(s->bab2, D_800BBAB2, 2); s->b788 = D_80098788;
    s->bc7f0 = D_800BC7F0[0]; s->gen = ft_gen_hook; s->st1a = ft_st1a_wrap;
    ft_gen_hook = w_hook; ft_st1a_wrap = 1;
}
static void w_end(const WSave *s) {
    ft_gen_hook = s->gen; ft_st1a_wrap = s->st1a;
    memcpy(ps1ram + W_REC, s->rec, W_WIN); memcpy(ps1ram + W_PL, s->pl, W_PLWIN);
    D_800BBA90[0] = s->ba90; memcpy(D_800BBAB0, s->bab0, 2); memcpy(D_800BBAB2, s->bab2, 2); D_80098788 = s->b788;
    D_800BC7F0[0] = s->bc7f0;
}
static void w_seed(unsigned seed, u8 step, u8 *before, u8 *plb) {
    unsigned i;
    for (i = 0; i < W_WIN; i++) ps1ram[W_REC + i] = (u8)(i * 37 + seed * 11 + 3) | 0x10; /* never 0 */
    for (i = 0; i < W_PLWIN; i++) ps1ram[W_PL + i] = (u8)(i * 29 + seed * 13 + 1) | 0x20;
    ps1ram[W_REC + 5] = step; /* PS1-layout: f05 */
    D_800BC7F0[0] = 0x13572468u + seed;
    memcpy(before, ps1ram + W_REC, W_WIN); memcpy(plb, ps1ram + W_PL, W_PLWIN);
    memcpy(w_want, before, W_WIN);
    w_want[0xC] = w_want[0xD] = w_want[0xE] = w_want[0xF] = 0;
    w_want[5] = (u8)(step + 1);
    w_n = w_seen = 0;
}
static void w_wr32(unsigned o, u32 v) { memcpy(w_want + o, &v, 4); }
static void w_image(const u8 *before, unsigned *lo, unsigned *spill) {
    u8 alt[W_WIN];
    FT_CHECK(memcmp(ps1ram + W_REC, w_want, W_WIN) == 0);
    memcpy(alt, w_want, W_WIN); alt[0xE] = before[0xE]; alt[0xF] = before[0xF]; /* PS1-layout: f0C/f0D only */
    FT_CHECK(memcmp(ps1ram + W_REC, alt, W_WIN) != 0); (*lo)++;
    memcpy(alt, w_want, W_WIN); alt[0x10] = 0; /* a clear past f0F */
    FT_CHECK(memcmp(ps1ram + W_REC, alt, W_WIN) != 0); (*spill)++;
}

void functest_st06_St06_setup_city_hall_intro(void) {
    static const int kinds[] = {FTG_E6C0, FTG_42238, FTG_EC0C, FTG_F070};
    WSave sv;
    u8 before[W_WIN], plb[W_PLWIN];
    unsigned seed, i, lo = 0, spill = 0;
    w_begin(&sv);
    for (seed = 0; seed < 64; seed++) {
        w_seed(seed, 0, before, plb);
        w_wr32(0xA4, PS1_A(St06_city_hall_intro_scene_cues));
        w_want[0xA] = 0; /* PS1-layout: state */
        w_at = 1; /* Actor_end_check */
        st06__St06_setup_city_hall_intro((StgRec *)(ps1ram + W_REC));
        FT_CHECK(w_n == 4 && w_seen == 1);
        for (i = 0; i < 4 && i < w_n; i++) FT_CHECK(w_kind[i] == kinds[i]);
        FT_CHECK(w_arg[0][0] == 0 && w_arg[0][1] == 0 && w_arg[0][2] == 0);
        FT_CHECK((u8 *)(intptr_t)w_arg[1][0] == ps1ram + W_PL);
        FT_CHECK(D_800BC7F0[0] == PS1_A(St06_city_hall_intro_camera_commands));
        FT_CHECK(memcmp(ps1ram + W_PL, plb, W_PLWIN) == 0);
        w_image(before, &lo, &spill);
    }
    FT_CHECK(lo > 0 && spill > 0);
    w_end(&sv);
}

void functest_st06_St06_setup_scene_with_cd_loads(void) {
    static const int kinds[] = {FTG_E6C0, FTG_EAE8, FTG_DE84, FTG_EC0C, FTG_F070};
    WSave sv;
    u8 before[W_WIN], plb[W_PLWIN];
    unsigned seed, i, lo = 0, spill = 0;
    w_begin(&sv);
    for (seed = 0; seed < 64; seed++) {
        w_seed(seed, 0, before, plb);
        w_wr32(0xA4, PS1_A(St06_cd_load_scene_cues));
        w_want[0xA] = 0x80; /* PS1-layout: state */
        D_800BBA90[0] = 0; memset(D_800BBAB0, 0, 2); memset(D_800BBAB2, 0, 2);
        w_at = 1; /* Scene_spawn_record */
        st06__St06_setup_scene_with_cd_loads((StgRec *)(ps1ram + W_REC));
        FT_CHECK(w_n == 5 && w_seen == 1);
        for (i = 0; i < 5 && i < w_n; i++) FT_CHECK(w_kind[i] == kinds[i]);
        FT_CHECK(w_arg[0][0] == 0 && w_arg[0][1] == 0 && w_arg[0][2] == 0);
        FT_CHECK((u8 *)(intptr_t)w_arg[1][0] == St06_cd_load_scene_spawn_record);
        FT_CHECK(D_800BC7F0[0] == PS1_A(St06_cd_load_scene_camera_commands));
        FT_CHECK(D_800BBA90[0] == St06_cd_load_scene_layer0_init[0] && memcmp(D_800BBAB0, St06_cd_load_scene_layer0_init + 2, 2) == 0 && memcmp(D_800BBAB2, St06_cd_load_scene_layer0_init + 4, 2) == 0);
        FT_CHECK(memcmp(ps1ram + W_PL, plb, W_PLWIN) == 0);
        w_image(before, &lo, &spill);
    }
    FT_CHECK(lo > 0 && spill > 0);
    w_end(&sv);
}

void functest_st0e_St0e_setup_cutscene(void) {
    static const int kinds[] = {FTG_EE90, FTG_EE90, FTG_E6C0, FTG_EAE8, FTG_EAE8, FTG_EC0C, FTG_F070, FTG_DE84};
    WSave sv;
    u8 before[W_WIN], plb[W_PLWIN];
    unsigned seed, i, lo = 0, spill = 0;
    w_begin(&sv);
    for (seed = 0; seed < 64; seed++) {
        w_seed(seed, 1, before, plb);
        D_80098788 = 0;
        w_wr32(0xA4, PS1_A(St0e_cutscene_handler_rows));
        w_want[0xA] = 2; /* PS1-layout: state */
        w_at = 3; /* the first Scene_spawn_record */
        st0e__St0e_setup_cutscene((StgRec *)(ps1ram + W_REC));
        FT_CHECK(w_n == 8 && w_seen == 1);
        for (i = 0; i < 8 && i < w_n; i++) FT_CHECK(w_kind[i] == kinds[i]);
        FT_CHECK(w_arg[0][0] == 0x56 && w_arg[0][1] == 5 && w_arg[1][0] == 0x28 && w_arg[1][1] == 0x80);
        FT_CHECK(w_arg[2][0] == 0 && w_arg[2][1] == 0 && w_arg[2][2] == 0);
        FT_CHECK((u8 *)(intptr_t)w_arg[3][0] == St0e_cutscene_spawn_records && (u8 *)(intptr_t)w_arg[4][0] == St0e_cutscene_spawn_records + 0x14);
        FT_CHECK(D_800BC7F0[0] == PS1_A(St0e_cutscene_camera_commands));
        plb[0] &= 0xFC;
        FT_CHECK(memcmp(ps1ram + W_PL, plb, W_PLWIN) == 0);
        w_image(before, &lo, &spill);
    }
    FT_CHECK(lo > 0 && spill > 0);
    w_end(&sv);
}
