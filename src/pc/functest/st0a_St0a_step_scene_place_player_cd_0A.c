/* DATA-OK: synthetic records only. m7-d16sweep6 r1: the word clears of +0xC (f0C..f0F, STG_SET_BYTE_QUAD) in the step 0 of
 * two st0a scene handlers in woods_scenes_and_hopper.c, each followed by the step 1 wait (Actor_end_check returns 0 here, so the player is
 * not touched):
 * - St0a_step_scene_place_player_cd_0A, f05 0: Camera_init_scene_motion(0, 0, 0); D_800BC7F0[0] = &St0a_cd_0A_scene_camera_commands, the word +0xA4 = &St0a_cd_0A_scene_cues; the clear;
 *   Pool_apply_flags(0xA, 0x80); Scene_spawn_record(St0a_cd_0A_scene_spawn_records), Scene_spawn_record(St0a_cd_0A_scene_spawn_records + 0x14); f05++; step 1:
 *   Actor_end_check(player); then Camera_step_scene_script(), Scene_step_script_record().
 * - St0a_step_scene_place_player_cd_09, f05 0: Pool_apply_flags(0x5E, 0x80); Camera_init_scene_motion(0, 0, 0); D_800BC7F0[0] = &St0a_cd_09_scene_camera_commands, +0xA4 =
 *   &St0a_cd_09_scene_cues; the clear; D_800AD146 = 0x7F, St0a_woods_scene_height = -0x259, St0a_woods_scene_height_step = 8; state = 0x80, f0B = 0; f05++;
 *   step 1: Actor_end_check(player); then Camera_step_scene_script(), Scene_step_script_record().
 * The test runs the callees through the generic hook (ft_st1a_wrap on, for the three main routines), checks their
 * arguments and order, checks the four cleared bytes at the first call after the clear (Pool_apply_flags / Actor_end_check)
 * and the whole record window and the globals after the call against a model. The four bytes start non-zero.
 * Negative controls: models that clear only f0C/f0D, or that clear +0x10 too (past the four), must each differ from the
 * C's image (each counted). Saved and put back: the record window, the player window and the five globals. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>

void st0a__St0a_step_scene_place_player_cd_0A(StgRec *);
void st0a__St0a_step_scene_place_player_cd_09(StgRec *);
extern u32 D_800BC7F0[];
extern s16 D_800AD146;
extern s16 St0a_woods_scene_height;
extern s16 St0a_woods_scene_height_step;
extern u8 St0a_cd_0A_scene_spawn_records[];
extern u8 St0a_cd_0A_scene_camera_commands[];
extern u8 St0a_cd_0A_scene_cues[];
extern u8 St0a_cd_09_scene_camera_commands[];
extern u8 St0a_cd_09_scene_cues[];

#define Q_REC 0x140000u
#define Q_PL 0xB51B0u
#define Q_WIN 0xB0u
#define Q_PLWIN 0x460u

static u8 q_want[Q_WIN];
static long long q_seq[12][3];
static int q_kind[12];
static unsigned q_n, q_clear_seen, q_clear_at;

static long long q_hook(int kind, long long a, long long b, long long c) {
    if (q_n < 12) { q_kind[q_n] = kind; q_seq[q_n][0] = a; q_seq[q_n][1] = b; q_seq[q_n][2] = c; }
    q_n++;
    if ((unsigned)kind == q_clear_at) {
        /* the first call after the clear: the four bytes are zero, the bytes around them as before */
        const u8 *r = ps1ram + Q_REC;
        if (r[0xC] == 0 && r[0xD] == 0 && r[0xE] == 0 && r[0xF] == 0 && r[0x10] == q_want[0x10] && r[0xB] == q_want[0xB] ? 1 : 0) { /* PS1-layout */
            q_clear_seen++;
        }
    }
    return 0; /* Actor_end_check: no grab */
}

static void wr32(u8 *p, unsigned o, u32 v) { memcpy(p + o, &v, 4); }

typedef struct {
    u8 rec[Q_WIN], pl[Q_PLWIN];
    u32 bc7f0;
    s16 ad146, b5fc, b600;
    FtGenHook *gen;
    int st1a;
} QSave;
static void q_begin(QSave *s) {
    memcpy(s->rec, ps1ram + Q_REC, Q_WIN); memcpy(s->pl, ps1ram + Q_PL, Q_PLWIN);
    s->bc7f0 = D_800BC7F0[0]; s->ad146 = D_800AD146; s->b5fc = St0a_woods_scene_height; s->b600 = St0a_woods_scene_height_step;
    s->gen = ft_gen_hook; s->st1a = ft_st1a_wrap;
    ft_gen_hook = q_hook; ft_st1a_wrap = 1;
}
static void q_end(const QSave *s) {
    ft_gen_hook = s->gen; ft_st1a_wrap = s->st1a;
    memcpy(ps1ram + Q_REC, s->rec, Q_WIN); memcpy(ps1ram + Q_PL, s->pl, Q_PLWIN);
    D_800BC7F0[0] = s->bc7f0; D_800AD146 = s->ad146; St0a_woods_scene_height = s->b5fc; St0a_woods_scene_height_step = s->b600;
}
static void q_seed(unsigned seed) {
    u8 *r = ps1ram + Q_REC;
    unsigned i;
    for (i = 0; i < Q_WIN; i++) {
        r[i] = (u8)(i * 37 + seed * 11 + 3) | 0x10; /* never 0: a cleared byte shows */
    }
    r[5] = 0; /* PS1-layout: f05, the step */
}
static void q_check_image(const u8 *before, unsigned *lo, unsigned *spill) {
    u8 alt[Q_WIN];
    FT_CHECK(memcmp(ps1ram + Q_REC, q_want, Q_WIN) == 0);
    memcpy(alt, q_want, Q_WIN); alt[0xE] = before[0xE]; alt[0xF] = before[0xF]; /* PS1-layout: f0C/f0D only */
    FT_CHECK(memcmp(ps1ram + Q_REC, alt, Q_WIN) != 0); (*lo)++;
    memcpy(alt, q_want, Q_WIN); alt[0x10] = 0; /* a clear past f0F */
    FT_CHECK(memcmp(ps1ram + Q_REC, alt, Q_WIN) != 0); (*spill)++;
}

void functest_st0a_St0a_step_scene_place_player_cd_0A(void) {
    QSave sv;
    u8 before[Q_WIN], plb[Q_PLWIN];
    unsigned seed, lo = 0, spill = 0;
    q_begin(&sv);
    for (seed = 0; seed < 64; seed++) {
        static const int kinds[] = {FTG_E6C0, FTG_EE90, FTG_EAE8, FTG_EAE8, FTG_42238, FTG_EC0C, FTG_F070};
        unsigned i;
        q_seed(seed);
        memcpy(before, ps1ram + Q_REC, Q_WIN); memcpy(plb, ps1ram + Q_PL, Q_PLWIN);
        memcpy(q_want, before, Q_WIN);
        wr32(q_want, 0xA4, PS1_A(St0a_cd_0A_scene_cues));
        q_want[0xC] = q_want[0xD] = q_want[0xE] = q_want[0xF] = 0;
        q_want[5] = 1;
        D_800BC7F0[0] = 0x13572468;
        q_n = q_clear_seen = 0; q_clear_at = FTG_EE90;
        st0a__St0a_step_scene_place_player_cd_0A((StgRec *)(ps1ram + Q_REC));
        FT_CHECK(q_n == 7 && q_clear_seen == 1);
        for (i = 0; i < 7 && i < q_n; i++) {
            FT_CHECK(q_kind[i] == kinds[i]);
        }
        FT_CHECK(q_seq[0][0] == 0 && q_seq[0][1] == 0 && q_seq[0][2] == 0);
        FT_CHECK(q_seq[1][0] == 0xA && q_seq[1][1] == 0x80);
        FT_CHECK((u8 *)(intptr_t)q_seq[2][0] == St0a_cd_0A_scene_spawn_records && (u8 *)(intptr_t)q_seq[3][0] == St0a_cd_0A_scene_spawn_records + 0x14);
        FT_CHECK((u8 *)(intptr_t)q_seq[4][0] == ps1ram + Q_PL);
        FT_CHECK(D_800BC7F0[0] == PS1_A(St0a_cd_0A_scene_camera_commands));
        FT_CHECK(memcmp(ps1ram + Q_PL, plb, Q_PLWIN) == 0);
        q_check_image(before, &lo, &spill);
    }
    FT_CHECK(lo > 0 && spill > 0);
    q_end(&sv);
}

void functest_st0a_St0a_step_scene_place_player_cd_09(void) {
    QSave sv;
    u8 before[Q_WIN], plb[Q_PLWIN];
    unsigned seed, lo = 0, spill = 0;
    q_begin(&sv);
    for (seed = 0; seed < 64; seed++) {
        static const int kinds[] = {FTG_EE90, FTG_E6C0, FTG_42238, FTG_EC0C, FTG_F070};
        unsigned i;
        q_seed(seed);
        memcpy(before, ps1ram + Q_REC, Q_WIN); memcpy(plb, ps1ram + Q_PL, Q_PLWIN);
        memcpy(q_want, before, Q_WIN);
        wr32(q_want, 0xA4, PS1_A(St0a_cd_09_scene_cues));
        q_want[0xC] = q_want[0xD] = q_want[0xE] = q_want[0xF] = 0;
        q_want[0xA] = 0x80; q_want[0xB] = 0; /* PS1-layout: state, f0B */
        q_want[5] = 1;
        D_800BC7F0[0] = 0x13572468; D_800AD146 = 0; St0a_woods_scene_height = 0; St0a_woods_scene_height_step = 0;
        q_n = q_clear_seen = 0; q_clear_at = FTG_42238;
        /* q_hook compares +0xB at the check with the model's: f0B is already 0 there */
        st0a__St0a_step_scene_place_player_cd_09((StgRec *)(ps1ram + Q_REC));
        FT_CHECK(q_n == 5 && q_clear_seen == 1);
        for (i = 0; i < 5 && i < q_n; i++) {
            FT_CHECK(q_kind[i] == kinds[i]);
        }
        FT_CHECK(q_seq[0][0] == 0x5E && q_seq[0][1] == 0x80);
        FT_CHECK(q_seq[1][0] == 0 && q_seq[1][1] == 0 && q_seq[1][2] == 0);
        FT_CHECK((u8 *)(intptr_t)q_seq[2][0] == ps1ram + Q_PL);
        FT_CHECK(D_800BC7F0[0] == PS1_A(St0a_cd_09_scene_camera_commands));
        FT_CHECK(D_800AD146 == 0x7F && St0a_woods_scene_height == -0x259 && St0a_woods_scene_height_step == 8);
        FT_CHECK(memcmp(ps1ram + Q_PL, plb, Q_PLWIN) == 0);
        q_check_image(before, &lo, &spill);
    }
    FT_CHECK(lo > 0 && spill > 0);
    q_end(&sv);
}
