/* Equivalence test of `Support_roll_change_weapon` of the SUPPORT overlay (src/ovl/support/support_screen.c, MATCHING since m7-swfix15; the C symbol of the PC build is __real_support__Support_roll_change_weapon): the "Change Weapon" step of Roll's
 * "Special Weapons" menu, a state machine on the byte S = Support_sub_step_2 (unsigned). The expectation comes from the original asm, read instruction by instruction (Support_roll_change_weapon.s of the matching build's
 * split, the jump table jtbl_801D8048 and the code after it):
 *
 *   - S >= 10: nothing. Otherwise the table: 0, 1, 2, 3, 4, 5, 6, 7, 8, 9 below.
 *   - 0: the four words at Support_view_focus_x go to Support_view_start_focus_x (word by word, ascending); Support_view_target_distance = 0xE0; Support_view_or_scroll_frames (halfword) = 0x10; then the reads A = the halfword Support_model_b_pos_x (sign-extended),
 *     B = the word Support_view_distance, C = Support_view_yaw, D = Support_view_pitch, S' = the byte Support_sub_step_2; Support_view_target_focus_x = A - 0x40; the halfword Support_model_b_pos_y -> E, the word Support_view_start_distance = B, the halfword Support_model_b_pos_z -> F;
 *     Support_view_start_yaw = C, Support_view_start_pitch = D, Support_view_target_yaw = C, Support_view_target_pitch = D, Support_sub_step_2 = S' + 1, Support_view_target_focus_y = E - 0x76, Support_view_target_focus_z = F.
 *   - 7: the same as 0 with Support_view_target_distance = 0x100 and Support_view_target_focus_x = A (no -0x40).
 *   - 1 and 8: the halfword Support_view_or_scroll_frames is loaded unsigned, 1 is subtracted, it is stored back (halfword); when the stored halfword is 0 the byte Support_sub_step_2 (read AFTER the store) counts up; then
 *     Support_interpolate_view is called; then the halfword at 0x801EE856 (read AFTER the call) gets +0x24 (step 1) or -0x24 (step 8), stored as a halfword.
 *   - 2: Support_weapon_panel_x (halfword) = -0xD0, Support_weapon_panel_y (halfword) = 8, Support_weapon_list_scale_y = 0x1000, Support_weapon_list_scale_x = 0, Support_weapon_list_scale_z = 0, Support_selected_weapon_scale_x = Support_selected_weapon_scale_y = Support_selected_weapon_scale_z = 0x100, the halfwords Support_selected_weapon_rot_z,
 *     Support_selected_weapon_rot_y, Support_selected_weapon_rot_x = 0; Support_build_weapon_list(); Support_view_or_scroll_frames = 0x10; Support_sub_step_2 (read AFTER the call) counts up.
 *   - 3: Support_weapon_list_scale_x += 0x100 (word); Support_weapon_list_scale_z += 0x100 (word); the halfword Support_weapon_panel_x += 0xD (stored as a halfword); when the stored halfword is not negative: Support_sub_step_2 counts up, then
 *     Moji_start_slot_message(0, 0x801E4000, 0x64), Support_model_b_anim_request (halfword) = 8, Support_list_answer (halfword) = 0; then, in both cases, Support_weapon_list_frame().
 *   - 4: when Cd_is_busy() returns 0: the halfword Support_list_answer (read AFTER the call) equal to 1 stores 6 in Support_sub_step_2, equal to 2 stores 7, else Support_roll_change_weapon_cursor() is called; then, in every case (also when
 *     the CD is busy), Support_weapon_list_frame().
 *   - 6: Support_weapon_list_frame(); when the word D_80098A58 (read AFTER the call) is negative, nothing more; else as step 5. 5: Support_sub_step_2 counts up.
 *   - 9: the WORD Support_state_block = 0x503.
 *
 * Two independent expectations per case: (1) `construct()`, step by step from the description (final image and call kinds); (2) `asm_model()`, the asm's loads and stores in order on a shadow image
 * (the same, and the memory at each call). Neither calls the C. The callees are doubles that record their call (kind, arguments, the windows at the call) and then WRITE: the step byte Support_sub_step_2, the halfword
 * Support_list_answer, the word D_80098A58 and the halfword at 0x801EE856 with values of their own (random per case and call, both signs), so that an early read of any of them is seen; Cd_is_busy returns the
 * case's value. Synthetic data in `ps1ram` at the data symbols' offsets, every byte of the windows a sentinel from a seeded generator. Model-only controls (a wrong bound, constant, width, sign, an early read,
 * a missing or swapped call) are each rejected by the cases. */
#include "functest.h"
#include "fullmem.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "support.h"
#include "wraps.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void __real_support__Support_roll_change_weapon(void);
_Static_assert(FT_SAME_TYPE(__real_support__Support_roll_change_weapon, Support_roll_change_weapon), "the step: Support_step_fn");
_Static_assert(FT_SAME_TYPE(__real_support__Support_roll_change_weapon, Support_step_fn), "Support_step_fn");
_Static_assert(FT_SAME_TYPE(__real_support__Support_roll_change_weapon, Support_build_weapon_list), "the callees are step functions too");

#define O_IDX 0x001DC208u  /* Support_state_block: the state block's first word */
#define O_B 0x001DC20Bu    /* Support_sub_step_2: u8 */
#define O_CNT 0x001DC212u  /* Support_view_or_scroll_frames: s16 */
#define O_V214 0x001DC214u
#define O_V224 0x001DC224u
#define O_V228 0x001DC228u
#define O_V22C 0x001DC22Cu
#define O_C230 0x001DC230u
#define O_T240 0x001DC240u
#define O_T244 0x001DC244u
#define O_T248 0x001DC248u
#define O_T24C 0x001DC24Cu
#define O_T250 0x001DC250u
#define O_T254 0x001DC254u
#define O_T25C 0x001DC25Cu
#define O_T260 0x001DC260u
#define O_T264 0x001DC264u
#define O_H26C 0x001DC26Cu /* s16 */
#define O_H26E 0x001DC26Eu /* s16 */
#define O_W270 0x001DC270u
#define O_W274 0x001DC274u
#define O_W278 0x001DC278u
#define O_W280 0x001DC280u
#define O_W284 0x001DC284u
#define O_W288 0x001DC288u
#define O_H290 0x001DC290u
#define O_H292 0x001DC292u
#define O_H294 0x001DC294u
#define O_H298 0x001DC298u
#define O_H29C 0x001DC29Cu
#define O_E814 0x001EE814u
#define O_E816 0x001EE816u
#define O_E818 0x001EE818u
#define O_E856 0x001EE856u /* the second command buffer's halfword +0x56 */
#define O_A58 0x00098A58u  /* D_80098A58: s32 */

static const struct {
    u32 lo, len;
} WIN[] = {
    {0x001DC200u, 0xB0u}, /* the state block 0x801DC208..0x801DC2AB and what lies around it */
    {0x001EE810u, 0x10u}, /* the halfwords Support_model_b_pos_x, 16, 18 */
    {0x001EE850u, 0x10u}, /* the halfword +0x56 of the second command buffer */
    {0x00098A50u, 0x10u}, /* D_80098A58 */
};
#define NWIN (sizeof(WIN) / sizeof(WIN[0]))
#define SNAPSZ (0xB0 + 0x10 * 3)

static u8 shadow[PS1_RAM_SIZE];
static u8 want[PS1_RAM_SIZE];

static u32 rd16(const u8 *img, u32 off) {
    u16 v;
    memcpy(&v, img + off, 2);
    return v;
}
static u32 rd32(const u8 *img, u32 off) {
    u32 v;
    memcpy(&v, img + off, 4);
    return v;
}
static void wr16(u8 *img, u32 off, u32 v) {
    u16 h = (u16)v;
    memcpy(img + off, &h, 2);
}
static void wr32(u8 *img, u32 off, u32 v) {
    memcpy(img + off, &v, 4);
}

static void copy_win(u8 *dst, const u8 *src) {
    unsigned i;

    for (i = 0; i < NWIN; i++)
        memcpy(dst + WIN[i].lo, src + WIN[i].lo, WIN[i].len);
}
static void snap_win(u8 *dst, const u8 *src) {
    unsigned i;

    for (i = 0; i < NWIN; i++) {
        memcpy(dst, src + WIN[i].lo, WIN[i].len);
        dst += WIN[i].len;
    }
}
/* the first differing address of the windows, or 0 */
static u32 diff_win(const u8 *a, const u8 *b) {
    unsigned i;
    u32 j;

    for (i = 0; i < NWIN; i++)
        for (j = 0; j < WIN[i].len; j++)
            if (a[WIN[i].lo + j] != b[WIN[i].lo + j])
                return WIN[i].lo + j;
    return 0;
}

typedef struct {
    u16 step, cnt, h26c;
    s32 busy;
    u32 tag;
} Case;

static unsigned g_wrong; /* the model-only controls: 0 = the asm */
static const Case *cur;

enum {
    K_TEXT = FTG_5382C, K_MOVE = FTG_SUP_8B68, K_INIT = FTG_SUP_9388, K_DRAW = FTG_SUP_9504, K_REST = FTG_SUP_952C, K_CD = FTG_CDBUSY
};

typedef struct {
    int kind;
    u32 a, b, c;
    u8 snap[SNAPSZ];
} Event;
#define MAXEV 4
static Event got[MAXEV], mod[MAXEV];
static int ngot, nmod;
static int snapshot_on;

static const u16 H298S[] = {0, 1, 2, 3, 0xFFFF, 0x8001, 0x0102, 0x0001};
static const u32 A58S[] = {0xFFFFFFFFu, 0, 1, (1u << 31), 0x7FFFFFFFu, 0x100, 0xFFFFFF00u, 2};

/* what a callee does to the memory after it has recorded its call (also the CD query): new values for the step byte, Support_list_answer, D_80098A58 and the halfword at +0x56 of the second buffer,
 * from the case, the kind and the call's number */
static void effect(u8 *img, int kind, int idx) {
    u32 h = (cur->tag * 2654435761u) ^ ((u32)kind * 0x9E3779B9u) ^ ((u32)(idx + 1) * 0x85EBCA6Bu);

    h ^= h >> 15;
    h *= 2246822519u;
    h ^= h >> 13;
    img[O_B] = (u8)(h >> 3);
    wr16(img, O_H298, H298S[(h >> 8) & 7]);
    wr32(img, O_A58, A58S[(h >> 11) & 7]);
    wr16(img, O_E856, h >> 16);
}

static void model_event(u8 *img, int kind, u32 a, u32 b, u32 c) {
    Event *e = &mod[nmod];

    e->kind = kind;
    e->a = a;
    e->b = b;
    e->c = c;
    if (snapshot_on)
        snap_win(e->snap, img);
    effect(img, kind, nmod);
    nmod++;
}

static long long hook(int kind, long long a, long long b, long long c) {
    Event *e;

    if (ngot >= MAXEV)
        return 0;
    e = &got[ngot];
    e->kind = kind;
    e->a = (u32)a;
    e->b = (u32)b;
    e->c = (u32)c;
    if (snapshot_on)
        snap_win(e->snap, ps1ram);
    effect(ps1ram, kind, ngot);
    ngot++;
    return kind == K_CD ? (long long)cur->busy : 0;
}

static void quad(u8 *img, u32 from) {
    unsigned i;

    for (i = 0; i < 4; i++)
        wr32(img, O_C230 + 4 * i, rd32(img, from + 4 * i));
}

/* the asm on a shadow image */
static void asm_model(u8 *img) {
    u32 step = img[O_B], sel;
    s32 a, b, c, d, e, f;

    nmod = 0;
    sel = step >= (g_wrong == 1 ? 11u : 10u) ? 10 : step;
    if (g_wrong == 1 && sel == 10 && step == 10)
        img[O_B] = (u8)(img[O_B] + 1);
    switch (sel) {
    case 0:
    case 7:
        quad(img, O_V214);
        wr32(img, O_T25C, sel == 0 ? (g_wrong == 2 ? 0xE1 : 0xE0) : (g_wrong == 6 ? 0x101 : 0x100));
        wr16(img, O_CNT, 0x10);
        a = g_wrong == 4 ? (s32)rd16(img, O_E814) : (s32)(s16)rd16(img, O_E814);
        b = (s32)rd32(img, O_V224);
        c = (s32)rd32(img, O_V228);
        d = (s32)rd32(img, O_V22C);
        e = img[O_B];
        wr32(img, O_T24C, (u32)(sel == 0 ? a - (g_wrong == 3 ? 0x3F : 0x40) : (g_wrong == 7 ? a - 0x40 : a)));
        f = (s32)(s16)rd16(img, O_E816);
        wr32(img, O_T240, (u32)b);
        e++;
        wr32(img, O_T244, (u32)c);
        wr32(img, O_T248, (u32)d);
        wr32(img, O_T260, (u32)(g_wrong == 17 ? d : c));
        wr32(img, O_T264, (u32)d);
        img[O_B] = (u8)e;
        wr32(img, O_T250, (u32)(f - (g_wrong == 5 ? 0x75 : 0x76)));
        wr32(img, O_T254, (u32)(s32)(s16)rd16(img, O_E818));
        break;
    case 1:
    case 8:
        a = (s32)rd16(img, O_CNT) - 1;
        if (g_wrong == 9)
            model_event(img, K_MOVE, 0, 0, 0);
        wr16(img, O_CNT, (u32)a);
        if (g_wrong == 8 ? (a & 0xFF) == 0 : (a & 0xFFFF) == 0)
            img[O_B] = (u8)(img[O_B] + 1);
        e = g_wrong == 12 ? (s32)rd16(img, O_E856) : 0;
        if (g_wrong != 9)
            model_event(img, K_MOVE, 0, 0, 0);
        wr16(img, O_E856, (u32)((g_wrong == 12 ? e : (s32)rd16(img, O_E856)) + (sel == 1 ? (g_wrong == 10 ? 0x23 : 0x24) : (g_wrong == 11 ? 0x24 : -0x24))));
        break;
    case 2:
        wr16(img, O_H26C, g_wrong == 14 ? (u32)-0xCF : (u32)-0xD0);
        wr16(img, O_H26E, 8);
        wr32(img, O_W274, 0x1000);
        wr32(img, O_W270, 0);
        wr32(img, O_W278, 0);
        wr32(img, O_W280, 0x100);
        wr32(img, O_W284, 0x100);
        wr32(img, O_W288, 0x100);
        wr16(img, O_H294, 0);
        wr16(img, O_H292, 0);
        if (g_wrong != 15)
            wr16(img, O_H290, 0);
        e = img[O_B];
        if (g_wrong != 13)
            model_event(img, K_INIT, 0, 0, 0);
        wr16(img, O_CNT, 0x10);
        img[O_B] = (u8)((g_wrong == 16 ? e : img[O_B]) + 1);
        break;
    case 3:
        wr32(img, O_W270, rd32(img, O_W270) + (g_wrong == 31 ? 0x101 : 0x100));
        wr32(img, O_W278, rd32(img, O_W278) + (g_wrong == 32 ? 0xFF : 0x100));
        a = (s32)rd16(img, O_H26C) + (g_wrong == 18 ? 0xE : 0xD);
        wr16(img, O_H26C, (u32)a);
        if (g_wrong == 17 ? (s16)a > 0 : (s16)a >= 0) {
            img[O_B] = (u8)(img[O_B] + 1);
            model_event(img, K_TEXT, 0, SUPPORT_TEXT, g_wrong == 19 ? 0x65 : 0x64);
            wr16(img, O_H29C, 8);
            if (g_wrong != 20)
                wr16(img, O_H298, 0);
        }
        if (g_wrong != 21)
            model_event(img, K_DRAW, 0, 0, 0);
        break;
    case 4:
        a = (s32)(s16)rd16(img, O_H298);
        if (g_wrong == 25)
            a = (s32)(s16)rd16(img, O_H298);
        model_event(img, K_CD, 0, 0, 0);
        if (g_wrong != 25)
            a = (s32)(s16)rd16(img, O_H298);
        if (g_wrong == 22 ? cur->busy != 0 : cur->busy == 0) {
            if (a == 1)
                img[O_B] = g_wrong == 23 ? 7 : 6;
            else if (a == 2)
                img[O_B] = g_wrong == 23 ? 6 : 7;
            else
                model_event(img, g_wrong == 24 ? K_DRAW : K_REST, 0, 0, 0);
        }
        model_event(img, K_DRAW, 0, 0, 0);
        break;
    case 6:
        a = (s32)rd32(img, O_A58); /* read before the call: the control 27 uses it */
        model_event(img, K_DRAW, 0, 0, 0);
        if (g_wrong != 27)
            a = (s32)rd32(img, O_A58);
        if (g_wrong == 26 ? a <= 0 : a < 0)
            break;
        /* fall through */
    case 5:
        img[O_B] = (u8)(img[O_B] + (g_wrong == 28 ? 2 : 1));
        break;
    case 9:
        if (g_wrong == 29)
            img[O_IDX] = 3;
        else
            wr32(img, O_IDX, g_wrong == 30 ? 0x504 : 0x503);
        break;
    }
}

/* by construction: the step's writes in the order of the description, the effects applied at each call (the memory at the calls is the model's business) */
static int construct(u8 *img, int *kinds) {
    u32 step = img[O_B];
    int n = 0;
    unsigned i;

    if (step >= 10)
        return 0;
#define CALL(k)                      \
    do {                             \
        kinds[n] = (k);              \
        effect(img, (k), n);         \
        n++;                         \
    } while (0)
    switch (step) {
    case 0:
    case 7: {
        u32 v224 = rd32(img, O_V224), v228 = rd32(img, O_V228), v22c = rd32(img, O_V22C);

        for (i = 0; i < 4; i++)
            wr32(img, O_C230 + 4 * i, rd32(img, O_V214 + 4 * i));
        wr32(img, O_T240, v224);
        wr32(img, O_T244, v228);
        wr32(img, O_T248, v22c);
        wr32(img, O_T260, v228);
        wr32(img, O_T264, v22c);
        wr16(img, O_CNT, 0x10);
        wr32(img, O_T25C, step == 0 ? 0xE0 : 0x100);
        wr32(img, O_T24C, (u32)((s32)(s16)rd16(img, O_E814) - (step == 0 ? 0x40 : 0)));
        wr32(img, O_T250, (u32)((s32)(s16)rd16(img, O_E816) - 0x76));
        wr32(img, O_T254, (u32)(s32)(s16)rd16(img, O_E818));
        img[O_B] = (u8)(step + 1);
        break;
    }
    case 1:
    case 8: {
        u16 cnt = (u16)(rd16(img, O_CNT) - 1);

        wr16(img, O_CNT, cnt);
        if (cnt == 0)
            img[O_B] = (u8)(step + 1);
        CALL(K_MOVE);
        wr16(img, O_E856, rd16(img, O_E856) + (step == 1 ? 0x24 : (u32)-0x24));
        break;
    }
    case 2:
        wr16(img, O_H26C, (u32)-0xD0);
        wr16(img, O_H26E, 8);
        wr32(img, O_W270, 0);
        wr32(img, O_W274, 0x1000);
        wr32(img, O_W278, 0);
        wr32(img, O_W280, 0x100);
        wr32(img, O_W284, 0x100);
        wr32(img, O_W288, 0x100);
        wr16(img, O_H290, 0);
        wr16(img, O_H292, 0);
        wr16(img, O_H294, 0);
        CALL(K_INIT);
        wr16(img, O_CNT, 0x10);
        img[O_B] = (u8)(img[O_B] + 1);
        break;
    case 3: {
        s16 h;

        wr32(img, O_W270, rd32(img, O_W270) + 0x100);
        wr32(img, O_W278, rd32(img, O_W278) + 0x100);
        h = (s16)(rd16(img, O_H26C) + 0xD);
        wr16(img, O_H26C, (u16)h);
        if (h >= 0) {
            img[O_B] = (u8)(step + 1);
            CALL(K_TEXT);
            wr16(img, O_H29C, 8);
            wr16(img, O_H298, 0);
        }
        CALL(K_DRAW);
        break;
    }
    case 4:
        CALL(K_CD);
        if (cur->busy == 0) {
            s16 sel = (s16)rd16(img, O_H298);

            if (sel == 1)
                img[O_B] = 6;
            else if (sel == 2)
                img[O_B] = 7;
            else
                CALL(K_REST);
        }
        CALL(K_DRAW);
        break;
    case 6:
        CALL(K_DRAW);
        if ((s32)rd32(img, O_A58) >= 0)
            img[O_B] = (u8)(img[O_B] + 1);
        break;
    case 5:
        img[O_B] = (u8)(step + 1);
        break;
    case 9:
        wr32(img, O_IDX, 0x503);
        break;
    }
#undef CALL
    return n;
}

static u32 rng_state;
static u32 rnd(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static void fill(const Case *c) {
    unsigned i;
    u32 j;

    rng_state = 0x9E3779B9u ^ (c->tag * 0x85EBCA6Bu) ^ 1u;
    for (i = 0; i < NWIN; i++)
        for (j = 0; j < WIN[i].len; j++)
            ps1ram[WIN[i].lo + j] = (u8)(rnd() >> 11);
    ps1ram[O_B] = (u8)c->step;
    wr16(ps1ram, O_CNT, c->cnt);
    wr16(ps1ram, O_H26C, c->h26c);
}

static int run_case(const Case *c, int controls) {
    u32 bad;
    int ok = 1, k;

    cur = c;
    fill(c);
    copy_win(shadow, ps1ram);
    copy_win(want, ps1ram);
    snapshot_on = 1;
    asm_model(shadow);
    if (!controls) {
        int kinds[MAXEV], nk;

        nk = construct(want, kinds);
        if (diff_win(shadow, want) != 0) {
            fprintf(stderr, "support Support_roll_change_weapon: case %u (step %u): construct() and asm_model() differ at 0x%X\n", c->tag, c->step, diff_win(shadow, want));
            FT_CHECK(0);
        }
        if (nk != nmod)
            FT_CHECK(0);
        for (k = 0; k < nk && k < nmod; k++)
            if (mod[k].kind != kinds[k]) {
                fprintf(stderr, "support Support_roll_change_weapon: case %u: construct() and asm_model() call different functions\n", c->tag);
                FT_CHECK(0);
            }
    }

    ngot = 0;
    ft_gen_hook = hook;
    __real_support__Support_roll_change_weapon();
    ft_gen_hook = NULL;

    bad = diff_win(ps1ram, shadow);
    if (bad != 0 || ngot != nmod)
        ok = 0;
    for (k = 0; ok && k < nmod; k++)
        if (got[k].kind != mod[k].kind || got[k].a != mod[k].a || got[k].b != mod[k].b || got[k].c != mod[k].c || memcmp(got[k].snap, mod[k].snap, SNAPSZ) != 0)
            ok = 0;
    if (!ok && !controls)
        fprintf(stderr, "support Support_roll_change_weapon: case %u (step %u cnt 0x%X h26c 0x%X busy %d): 0x%X: got 0x%02X want 0x%02X, calls %d want %d\n", c->tag, c->step, c->cnt, c->h26c, c->busy, bad,
                ps1ram[bad], shadow[bad], ngot, nmod);
    return ok;
}

#define MAXCASE 20000
static Case cases[MAXCASE];
static unsigned ncase;

static const u16 CNTS[] = {0, 1, 2, 0x100, 0x101, 0x8001, 0xFFFF};
static const u16 H26CS[] = {0xFF33, 0xFFF3, 0xFFF2, 0xFFF4, 0x7FF5, 0x7FF4, 0, 0xFFFF, 0x8000, 0xFF30};
static const s32 BUSYS[] = {0, 1, -1, 0x100, 0, 2};
#define N(a) ((unsigned)(sizeof(a) / sizeof(a[0])))

static void add(u16 step, u16 cnt, u16 h26c, s32 busy) {
    Case *c = &cases[ncase];

    c->step = step;
    c->cnt = cnt;
    c->h26c = h26c;
    c->busy = busy;
    c->tag = ++ncase;
}

void functest_support_Support_roll_change_weapon(void) {
    unsigned i, s, k, w, bad = 0, per[11] = {0};
    static FmImg saved, restored;

    (void)fm_copy; (void)fm_pattern; (void)fm_cmp; (void)fm_far_controls;
    fm_save(&saved);

    /* every step byte with the counter, the scroll halfword and the CD's answer rotating through their edge values */
    for (s = 0; s < 256; s++)
        for (i = 0; i < N(CNTS); i++)
            for (k = 0; k < N(H26CS); k++)
                add((u16)s, CNTS[i], H26CS[k], BUSYS[(s + i + k) % N(BUSYS)]);
    /* the steps that depend on the CD's answer and the effects' branches: both answers against every edge of the scroll halfword; several tags give the effect's values */
    for (w = 0; w < 24; w++)
        for (s = 3; s <= 6; s++)
            for (k = 0; k < N(H26CS); k++)
                add((u16)s, 1, H26CS[k], BUSYS[w % N(BUSYS)]);
    FT_CHECK(ncase <= MAXCASE);


    for (w = 1; w <= 32; w++) {
        unsigned rejected = 0;

        for (i = 0; i < ncase && !rejected; i++) {
            g_wrong = w;
            if (!run_case(&cases[i], 1))
                rejected++;
            g_wrong = 0;
        }
        if (rejected == 0)
            fprintf(stderr, "support Support_roll_change_weapon: the wrong model %u is not rejected\n", w);
        FT_CHECK(rejected > 0);
    }

    /* the collateral-store control: a stray store inside a window after the call must be seen by the comparison */
    cur = &cases[1];
    fill(&cases[1]);
    copy_win(shadow, ps1ram);
    snapshot_on = 0;
    asm_model(shadow);
    ngot = 0;
    ft_gen_hook = hook;
    __real_support__Support_roll_change_weapon();
    ft_gen_hook = NULL;
    FT_CHECK(diff_win(ps1ram, shadow) == 0);
    ps1ram[0x1DC260] ^= 0x10;
    FT_CHECK(diff_win(ps1ram, shadow) != 0);

    for (i = 0; i < ncase; i++) {
        u32 st = cases[i].step;

        per[st >= 10 ? 10 : st]++;
        if (!run_case(&cases[i], 0))
            bad++;
    }
    FT_CHECK(bad == 0);
    for (i = 0; i < 11; i++)
        FT_CHECK(per[i] >= 35);
    fm_load(&saved);
    fm_save(&restored);
    FT_CHECK(fm_equal(&saved, &restored));
    if (getenv("FT_COUNTS") != NULL)
        fprintf(stderr, "support Support_roll_change_weapon: %u cases\n", ncase);
}
