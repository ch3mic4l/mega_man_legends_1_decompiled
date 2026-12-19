/* DATA-OK: synthetic record, player and camera values only. m7-mainname24fix r1: state 5 of st0c Stg_stage_start_step (was func_801019A8), whose
 * camera copy da18005890 rewrote (`savedFix.x >> 16` for the three s32 temporaries; byte-identical by make check).
 * ASM (state 5): jal Stg_run_row_handler(rec); jal Stg_cue_player_run(&Player_work); s1 = &D_800C356C; if lb 0(s1) == -1:
 * lh Player_work+0x42A, +0x42E, +0x432 (the upper halves of savedFix x/y/z), lhu +0x442 (savedRot.y), then sh to
 * D_800C3560, D_800C3562, D_800C3564, D_800C356A in that order; then jal Camera_step_scene_script, jal Scene_step_script_record, and the
 * fixed-camera block only when f04 == 5 and Fade_timer and D_80098788 are 0 (kept off here by one of the two).
 * The two st0c callees go through ft_hook_st0c_camera, the two main ones through ft_gen_hook (ft_st1a_wrap): their order
 * and arguments are checked. The player step's double writes savedFix/savedRot, so the copy must read them after it;
 * at Camera_step_scene_script the camera words must already hold the copy. Every mode other than -1 (0, 1, 2, 0x7F, -2, -128) must
 * leave the four camera words as they were. Negative controls: the models of a `>> 15` body, a lower-half (`(s16)x`)
 * body and a body that drops the D_800C3564 store must each differ from the C's result in every case. Saved and put
 * back: the record window, Player_work, the camera globals and the two gate globals. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "plwork.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>

void st0c__Stg_stage_start_step(StgHdlRec *);
extern u8 Player_work[];
extern s16 D_800C3560;
extern s16 D_800C3562;
extern s16 D_800C3564;
extern s16 D_800C356A;
extern s8 D_800C356C;
extern s16 Fade_timer;
extern u8 D_80098788;

#define CC_REC 0x150000u
#define CC_WIN 0x100u

typedef struct { s32 x, y, z; u16 roty; } CcCase;

/* Negative, fractional, sign-boundary and zero-upper values; each makes the >> 15 and lower-half models differ. */
static const CcCase cc_cases[] = {
    {(s32)0xFFFF8001, -0x7FFF8001, 0x12345678, 0x8000},
    {(s32)0xFFFE0000, 0x0000FFFF, 0x7FFFFFFF, 0xFFFF},
    {(s32)0xC0004000, (s32)0xFFFFFFFF, -0x7FFF0001, 0x1234},
    {0x00018000, (s32)0xF3A2C5D1, 0x00007FFF, 0x0001},
    {-0x7FFFFFFF - 1, 0x01234567, (s32)0xFEDCBA98, 0x7FFF},
};
static const s8 cc_modes[] = {-1, 0, 1, 2, 0x7F, -2, -128};

static const CcCase *cc_cur;
static unsigned cc_calls;
static int cc_copy; /* this run's mode is -1 */
static s16 cc_want[4];  /* what the four camera words must hold after the copy */
static s16 cc_sent[4];  /* the sentinels the words hold before it */

static void cc_cam(s16 *out) { out[0] = D_800C3560; out[1] = D_800C3562; out[2] = D_800C3564; out[3] = D_800C356A; }

static long long cc_hook(int kind, long long a, long long b, long long c) {
    unsigned n = cc_calls++;
    s16 cam[4];
    PL_WORK *pl = (PL_WORK *)Player_work;
    cc_cam(cam);
    if (n == 0) {
        FT_CHECK(kind == FTG_ST0C_1968 && (u8 *)(intptr_t)a == ps1ram + CC_REC && b == 0 && c == 0);
        FT_CHECK(memcmp(cam, cc_sent, sizeof cam) == 0);
    } else if (n == 1) {
        FT_CHECK(kind == FTG_ST0C_14BC && (u8 *)(intptr_t)a == Player_work && b == 0 && c == 0);
        FT_CHECK(memcmp(cam, cc_sent, sizeof cam) == 0);
        /* the player step writes the saved position and yaw: the copy reads them after this call */
        pl->savedFix.x = cc_cur->x; pl->savedFix.y = cc_cur->y; pl->savedFix.z = cc_cur->z;
        pl->savedRot.y = (s16)cc_cur->roty;
    } else if (n == 2) {
        FT_CHECK(kind == FTG_EC0C && a == 0 && b == 0 && c == 0);
        FT_CHECK(memcmp(cam, cc_copy ? cc_want : cc_sent, sizeof cam) == 0);
    } else if (n == 3) {
        FT_CHECK(kind == FTG_F070 && a == 0 && b == 0 && c == 0);
    } else {
        FT_CHECK(0);
    }
    return 0;
}

void functest_st0c_Stg_stage_start_step(void) {
    u8 saved[CC_WIN], savepl[sizeof(PL_WORK)], want[CC_WIN];
    s16 savecam[4], cam[4], ctl[4];
    s32 xyz[3];
    s8 savemode = D_800C356C;
    s16 savea72 = Fade_timer;
    u8 save788 = D_80098788;
    FtGenHook *oldgen = ft_gen_hook, *oldcam = ft_hook_st0c_camera;
    int oldst1a = ft_st1a_wrap;
    unsigned ci, mi, i, runs = 0, copies = 0, shift15 = 0, low = 0, nozstore = 0;

    memcpy(saved, ps1ram + CC_REC, CC_WIN); memcpy(savepl, Player_work, sizeof savepl); cc_cam(savecam);
    ft_gen_hook = cc_hook; ft_hook_st0c_camera = cc_hook; ft_st1a_wrap = 1;
    for (ci = 0; ci < sizeof cc_cases / sizeof cc_cases[0]; ci++) {
        for (mi = 0; mi < sizeof cc_modes; mi++) {
            const CcCase *k = &cc_cases[ci];
            for (i = 0; i < CC_WIN; i++) ps1ram[CC_REC + i] = (u8)(i * 29 + ci * 13 + mi * 5 + 1);
            ps1ram[CC_REC + 4] = 5; /* PS1-layout: StgRec f04, the state */
            for (i = 0; i < sizeof(PL_WORK); i++) Player_work[i] = (u8)(i * 41 + ci * 3 + mi + 7); /* PS1-layout: the whole player image */
            cc_cur = k;
            cc_copy = cc_modes[mi] == -1;
            cc_sent[0] = (s16)(0x5A00 + ci); cc_sent[1] = (s16)(0xA5A0 + mi); cc_sent[2] = 0x3C3C; cc_sent[3] = (s16)0xC3C3;
            D_800C3560 = cc_sent[0]; D_800C3562 = cc_sent[1]; D_800C3564 = cc_sent[2]; D_800C356A = cc_sent[3];
            D_800C356C = cc_modes[mi];
            /* keep the fixed-camera block off, alternately through each gate */
            if ((ci + mi) & 1) { Fade_timer = 1; D_80098788 = 0; } else { Fade_timer = 0; D_80098788 = 1; }
            /* the asm's model: sh of lh +0x42A/+0x42E/+0x432 and lhu +0x442 (the upper halves; the yaw as is) */
            cc_want[0] = (s16)((u32)k->x >> 16); cc_want[1] = (s16)((u32)k->y >> 16); cc_want[2] = (s16)((u32)k->z >> 16);
            cc_want[3] = (s16)k->roty;
            memcpy(want, ps1ram + CC_REC, CC_WIN);
            cc_calls = 0;
            st0c__Stg_stage_start_step((StgHdlRec *)(ps1ram + CC_REC));
            FT_CHECK(cc_calls == 4);
            cc_cam(cam);
            FT_CHECK(memcmp(cam, cc_copy ? cc_want : cc_sent, sizeof cam) == 0);
            FT_CHECK(cam[0] == (cc_copy ? cc_want[0] : cc_sent[0])); /* one by one as well, signed values included */
            FT_CHECK(cam[1] == (cc_copy ? cc_want[1] : cc_sent[1]));
            FT_CHECK(cam[2] == (cc_copy ? cc_want[2] : cc_sent[2]));
            FT_CHECK(cam[3] == (cc_copy ? cc_want[3] : cc_sent[3]));
            FT_CHECK(D_800C356C == cc_modes[mi]); /* the mode is only read */
            FT_CHECK(memcmp(ps1ram + CC_REC, want, CC_WIN) == 0); /* the record (f04 stays 5, f00 not cleared) */
            runs++;
            if (!cc_copy) continue;
            copies++;
            /* negative controls: a wrong shift, the lower halves, and a dropped z store */
            xyz[0] = k->x; xyz[1] = k->y; xyz[2] = k->z; /* the members are separate scalars: index a real array */
            for (i = 0; i < 3; i++) ctl[i] = (s16)(xyz[i] >> 15);
            ctl[3] = (s16)k->roty;
            if (memcmp(cam, ctl, sizeof ctl) != 0) shift15++;
            for (i = 0; i < 3; i++) ctl[i] = (s16)(xyz[i] & 0xFFFF);
            if (memcmp(cam, ctl, sizeof ctl) != 0) low++;
            memcpy(ctl, cc_want, sizeof ctl); ctl[2] = cc_sent[2];
            if (memcmp(cam, ctl, sizeof ctl) != 0) nozstore++;
        }
    }
    FT_CHECK(runs == sizeof cc_cases / sizeof cc_cases[0] * sizeof cc_modes);
    FT_CHECK(copies == sizeof cc_cases / sizeof cc_cases[0]);
    FT_CHECK(shift15 == copies && low == copies && nozstore == copies);
    ft_gen_hook = oldgen; ft_hook_st0c_camera = oldcam; ft_st1a_wrap = oldst1a;
    memcpy(ps1ram + CC_REC, saved, CC_WIN); memcpy(Player_work, savepl, sizeof savepl);
    D_800C3560 = savecam[0]; D_800C3562 = savecam[1]; D_800C3564 = savecam[2]; D_800C356A = savecam[3];
    D_800C356C = savemode; Fade_timer = savea72; D_80098788 = save788;
}
