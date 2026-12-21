/* Equivalence test of `Support_roll_talk_step` of the SUPPORT overlay (src/ovl/support/support_screen.c, MATCHING since m7-swfix15; the C symbol of the PC build is support__Support_roll_talk_step): the screen's third step, a
 * state machine on the step byte S = Support_step (unsigned). The expectation comes from the original asm, read instruction by instruction (Support_roll_talk_step.s of the matching build's split,
 * the jump table jtbl_801D8000 and the code after it):
 *
 *   - S >= 12: the default, S + 1 is stored in Support_step. Otherwise the table: 8 = the default, 0, 1 = 10, 2, 3, 4, 5, 6, 7, 9, 11 below.
 *   - 0: the four words at Support_view_focus_x go to Support_view_start_focus_x (word by word, ascending); Support_view_target_distance = 0x100; D_801DC212 (halfword) = 0x10; then the reads A = the halfword Support_model_b_pos_x,
 *     B = the word Support_view_distance, C = Support_view_yaw, D = Support_view_pitch, S' = the byte Support_step; Support_view_target_focus_x = A; the halfword Support_model_b_pos_y -> E, the word Support_view_start_distance = B, the halfword Support_model_b_pos_z -> F;
 *     Support_view_start_yaw = C, Support_view_start_pitch = D, Support_view_target_yaw = C, Support_view_target_pitch = D, Support_step = S' + 1, Support_view_target_focus_y = E - 0x76, Support_view_target_focus_z = F (the halfwords sign-extended).
 *   - 1 and 10: the halfword D_801DC212 is loaded unsigned, 1 is subtracted, it is stored back (halfword); if the stored halfword is 0 the byte Support_step (read AFTER the store) counts up;
 *     then Support_interpolate_view is called.
 *   - 2: Moji_start_slot_message(0, 0x801E4000, 5); then Support_model_b_anim_request (halfword) = 8 and the byte Support_step (read AFTER the call) counts up.
 *   - 3: when the word D_80098A58 is not negative, Support_step = its low byte + 4.
 *   - 4: Support_roll_menu_talk(). 5: Support_roll_weapons_menu(). 6: Support_roll_item_menu().
 *   - 7: when the unsigned halfword Game_stage is 0xB13, Support_step += 2, else Support_roll_car_menu().
 *   - 9: the quad copy as in step 0; the reads B = Support_view_distance, C = Support_view_yaw, S' = Support_step, D = Support_view_pitch; Support_view_target_focus_x = 0x40, Support_view_target_focus_y = -0x96, Support_view_target_distance = 0x180, Support_view_target_pitch = 0x80,
 *     D_801DC212 = 0x10, Support_view_target_focus_z = 0, Support_view_target_yaw = 0, Support_view_start_distance = B, Support_view_start_yaw = C, Support_view_start_pitch = D, Support_step = S' + 1.
 *   - 11: the WORD Support_state_block = 1.
 *   - then, for every step: when the halfword Support_screen_result (read AFTER the callee) is not negative, Support_draw_frame().
 *
 * Two independent expectations per case: (1) `construct()`, step by step from the description (final image and call kinds); (2) `asm_model()`, the asm's loads and stores in order on a shadow image
 * (the same, and the memory at each call). Neither calls the C. The seven callees are doubles that record their call (kind, arguments, the windows at the call) and then WRITE: the step byte Support_step and the
 * halfword Support_screen_result with values of their own (random per case and call, both signs), so that an early read of either is seen. Synthetic data in `ps1ram` at the data symbols' offsets, every byte of the windows a
 * sentinel from a seeded generator. Model-only controls (a wrong bound or constant, a wrong width or sign, an early read, a wrong callee) are each rejected by the cases. */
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

void support__Support_roll_talk_step(void);
_Static_assert(FT_SAME_TYPE(support__Support_roll_talk_step, Support_roll_talk_step), "the step: Support_step_fn");
_Static_assert(FT_SAME_TYPE(support__Support_roll_talk_step, Support_step_fn), "Support_step_fn");

#define O_IDX 0x001DC208u  /* Support_state_block: the state block's first word (index byte, step byte) */
#define O_STEP 0x001DC209u /* Support_step: u8 */
#define O_GATE 0x001DC210u /* Support_screen_result: s16 */
#define O_CNT 0x001DC212u  /* D_801DC212: u16 */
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
#define O_H29C 0x001DC29Cu
#define O_E814 0x001EE814u
#define O_E816 0x001EE816u
#define O_E818 0x001EE818u
#define O_A58 0x00098A58u   /* D_80098A58: s32 */
#define O_STAGE 0x000C1B60u /* Game_stage: u16 */

static const struct {
    u32 lo, len;
} WIN[] = {
    {0x001DC200u, 0xB0u}, /* the state block 0x801DC208..0x801DC2AB and what lies around it */
    {0x001EE810u, 0x10u}, /* the halfwords Support_model_b_pos_x, 16, 18 */
    {0x00098A50u, 0x10u}, /* D_80098A58 */
    {0x000C1B58u, 0x10u}, /* Game_stage */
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
    u16 step, cnt, gate, stage;
    u32 a58, tag;
} Case;

static unsigned g_wrong; /* the model-only controls: 0 = the asm */
static const Case *cur;

typedef struct {
    int kind;
    u32 a, b, c;
    u8 snap[SNAPSZ];
} Event;
#define MAXEV 4
static Event got[MAXEV], mod[MAXEV];
static int ngot, nmod;
static int snapshot_on;

/* what a callee does to the memory after it has recorded its call: new values for the step byte and for Support_screen_result, from the case, the kind and the call's number */
static void effect(u8 *img, int kind, int idx) {
    u32 h = (cur->tag * 2654435761u) ^ ((u32)kind * 0x9E3779B9u) ^ ((u32)(idx + 1) * 0x85EBCA6Bu);

    h ^= h >> 15;
    h *= 2246822519u;
    h ^= h >> 13;
    img[O_STEP] = (u8)(h >> 3);
    wr16(img, O_GATE, h >> 16);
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
    return 0;
}

static void quad(u8 *img, u32 from) {
    unsigned i;

    for (i = 0; i < 4; i++)
        wr32(img, O_C230 + 4 * i, rd32(img, from + 4 * i));
}

/* the asm on a shadow image */
static void asm_model(u8 *img) {
    u32 step = img[O_STEP], sel;
    s32 a, b, c, d, e, f;
    s32 early = (s16)rd16(img, O_GATE);

    nmod = 0;
    sel = step >= (g_wrong == 1 ? 13u : 12u) ? 8 : step;
    if (g_wrong == 25 && sel == 10)
        sel = 8;
    switch (sel) {
    case 0:
        quad(img, O_V214);
        wr32(img, O_T25C, g_wrong == 10 ? 0x101 : 0x100);
        wr16(img, O_CNT, 0x10);
        a = g_wrong == 14 ? (s32)rd16(img, O_E814) : (s32)(s16)rd16(img, O_E814);
        b = (s32)rd32(img, O_V224);
        c = (s32)rd32(img, O_V228);
        d = (s32)rd32(img, O_V22C);
        e = img[O_STEP];
        wr32(img, O_T24C, (u32)(g_wrong == 12 ? (s32)(s16)rd16(img, O_E816) : a));
        f = (s32)(s16)rd16(img, O_E816);
        wr32(img, O_T240, (u32)b);
        e++;
        wr32(img, O_T244, (u32)c);
        wr32(img, O_T248, (u32)d);
        wr32(img, O_T260, (u32)(g_wrong == 13 ? d : c));
        wr32(img, O_T264, (u32)d);
        img[O_STEP] = (u8)e;
        wr32(img, O_T250, (u32)(f - (g_wrong == 11 ? 0x75 : 0x76)));
        wr32(img, O_T254, (u32)(s16)rd16(img, O_E818));
        break;
    case 1:
    case 10:
        a = (s32)rd16(img, O_CNT) - 1;
        if (g_wrong == 20)
            model_event(img, FTG_SUP_8B68, 0, 0, 0);
        wr16(img, O_CNT, (u32)a);
        if (g_wrong == 18 ? (a & 0xFF) == 0 : (a & 0xFFFF) == 0)
            img[O_STEP] = (u8)(img[O_STEP] + 1);
        if (g_wrong != 20)
            model_event(img, FTG_SUP_8B68, 0, 0, 0);
        break;
    case 2:
        e = img[O_STEP];
        model_event(img, FTG_5382C, g_wrong == 8 ? 1 : 0, SUPPORT_TEXT, g_wrong == 9 ? 6 : 5);
        wr16(img, O_H29C, 8);
        img[O_STEP] = (u8)((g_wrong == 7 ? e : img[O_STEP]) + 1);
        break;
    case 3:
        a = (s32)rd32(img, O_A58);
        if (g_wrong == 4 ? a > 0 : g_wrong == 19 ? 1 : a >= 0)
            img[O_STEP] = (u8)(a + (g_wrong == 3 ? 5 : 4));
        break;
    case 4:
        model_event(img, g_wrong == 24 ? FTG_SUP_8E84 : FTG_SUP_8DC0, 0, 0, 0);
        break;
    case 5:
        model_event(img, FTG_SUP_8E84, 0, 0, 0);
        break;
    case 6:
        model_event(img, FTG_SUP_B1E0, 0, 0, 0);
        break;
    case 7:
        if (rd16(img, O_STAGE) == (g_wrong == 5 ? 0xB12u : 0xB13u))
            img[O_STEP] = (u8)(img[O_STEP] + (g_wrong == 6 ? 1 : 2));
        else
            model_event(img, FTG_SUP_B5B8, 0, 0, 0);
        break;
    case 8:
        if (g_wrong != 2)
            img[O_STEP] = (u8)(img[O_STEP] + 1);
        break;
    case 9:
        quad(img, g_wrong == 26 ? O_V224 : O_V214);
        if (g_wrong == 17)
            wr32(img, O_C230 + 12, 0x5A5A5A5Au);
        a = (s32)rd32(img, O_V224);
        b = (s32)rd32(img, O_V228);
        wr32(img, O_T24C, g_wrong == 15 ? 0x41 : 0x40);
        wr32(img, O_T250, (u32)-0x96);
        wr32(img, O_T25C, 0x180);
        wr32(img, O_T264, g_wrong == 16 ? 0x81 : 0x80);
        wr16(img, O_CNT, 0x10);
        e = img[O_STEP];
        c = (s32)rd32(img, O_V22C);
        wr32(img, O_T254, 0);
        wr32(img, O_T260, 0);
        e++;
        wr32(img, O_T240, (u32)a);
        wr32(img, O_T244, (u32)b);
        wr32(img, O_T248, (u32)c);
        img[O_STEP] = (u8)e;
        break;
    case 11:
        if (g_wrong == 21)
            img[O_IDX] = 1;
        else
            wr32(img, O_IDX, 1);
        break;
    }
    if (g_wrong == 23 ? early >= 0 : g_wrong == 22 ? (s16)rd16(img, O_GATE) > 0 : (s16)rd16(img, O_GATE) >= 0)
        model_event(img, FTG_SUP_8490, 0, 0, 0);
}

/* by construction: the step's writes as a table; its call kinds in order (the memory at the calls is the model's business) */
static int construct(u8 *img, int *kinds) {
    u32 step = img[O_STEP];
    int n = 0;
    u32 sel = step >= 12 ? 8 : step;
    unsigned i;

    switch (sel) {
    case 0:
    case 9: {
        u32 v224 = rd32(img, O_V224), v228 = rd32(img, O_V228), v22c = rd32(img, O_V22C);

        for (i = 0; i < 4; i++)
            wr32(img, O_C230 + 4 * i, rd32(img, O_V214 + 4 * i));
        wr32(img, O_T240, v224);
        wr32(img, O_T244, v228);
        wr32(img, O_T248, v22c);
        wr16(img, O_CNT, 0x10);
        img[O_STEP] = (u8)(step + 1);
        if (sel == 0) {
            wr32(img, O_T25C, 0x100);
            wr32(img, O_T24C, (u32)(s32)(s16)rd16(img, O_E814));
            wr32(img, O_T250, (u32)((s32)(s16)rd16(img, O_E816) - 0x76));
            wr32(img, O_T254, (u32)(s32)(s16)rd16(img, O_E818));
            wr32(img, O_T260, v228);
            wr32(img, O_T264, v22c);
        } else {
            wr32(img, O_T24C, 0x40);
            wr32(img, O_T250, (u32)-0x96);
            wr32(img, O_T25C, 0x180);
            wr32(img, O_T264, 0x80);
            wr32(img, O_T254, 0);
            wr32(img, O_T260, 0);
        }
        break;
    }
    case 1:
    case 10: {
        u16 cnt = (u16)(rd16(img, O_CNT) - 1);

        wr16(img, O_CNT, cnt);
        if (cnt == 0)
            img[O_STEP] = (u8)(step + 1);
        kinds[n++] = FTG_SUP_8B68;
        break;
    }
    case 2:
        kinds[n++] = FTG_5382C;
        wr16(img, O_H29C, 8);
        break; /* the step byte is the callee's plus 1, below */
    case 3: {
        s32 v = (s32)rd32(img, O_A58);

        if (v >= 0)
            img[O_STEP] = (u8)(v + 4);
        break;
    }
    case 4:
        kinds[n++] = FTG_SUP_8DC0;
        break;
    case 5:
        kinds[n++] = FTG_SUP_8E84;
        break;
    case 6:
        kinds[n++] = FTG_SUP_B1E0;
        break;
    case 7:
        if (rd16(img, O_STAGE) == 0xB13)
            img[O_STEP] = (u8)(step + 2);
        else
            kinds[n++] = FTG_SUP_B5B8;
        break;
    case 8:
        img[O_STEP] = (u8)(step + 1);
        break;
    case 11:
        wr32(img, O_IDX, 1);
        break;
    }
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
    ps1ram[O_STEP] = (u8)c->step;
    wr16(ps1ram, O_CNT, c->cnt);
    wr16(ps1ram, O_GATE, c->gate);
    wr32(ps1ram, O_A58, c->a58);
    wr16(ps1ram, O_STAGE, c->stage);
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

        /* the callees' effects are applied by the construction too, in the order of the calls: each writes the step byte and the gate; the step that reads the step byte after its call adds 1 to it */
        nk = construct(want, kinds);
        for (k = 0; k < nk; k++)
            effect(want, kinds[k], k);
        if (c->step == 2)
            want[O_STEP] = (u8)(want[O_STEP] + 1);
        if ((s16)rd16(want, O_GATE) >= 0)
            effect(want, FTG_SUP_8490, nk);
        if (diff_win(shadow, want) != 0) {
            fprintf(stderr, "support Support_roll_talk_step: case %u: construct() and asm_model() differ at 0x%X\n", c->tag, diff_win(shadow, want));
            FT_CHECK(0);
        }
        for (k = 0; k < nk; k++)
            if (mod[k].kind != kinds[k]) {
                fprintf(stderr, "support Support_roll_talk_step: case %u: construct() and asm_model() call different functions\n", c->tag);
                FT_CHECK(0);
            }
    }

    ngot = 0;
    ft_gen_hook = hook;
    support__Support_roll_talk_step();
    ft_gen_hook = NULL;

    bad = diff_win(ps1ram, shadow);
    if (bad != 0 || ngot != nmod)
        ok = 0;
    for (k = 0; ok && k < nmod; k++)
        if (got[k].kind != mod[k].kind || got[k].a != mod[k].a || got[k].b != mod[k].b || got[k].c != mod[k].c || memcmp(got[k].snap, mod[k].snap, SNAPSZ) != 0)
            ok = 0;
    if (!ok && !controls)
        fprintf(stderr, "support Support_roll_talk_step: case %u (step %u cnt 0x%X gate 0x%X stage 0x%X a58 0x%X): 0x%X: got 0x%02X want 0x%02X, calls %d want %d\n", c->tag, c->step, c->cnt, c->gate, c->stage,
                c->a58, bad, ps1ram[bad], shadow[bad], ngot, nmod);
    return ok;
}

#define MAXCASE 20000
static Case cases[MAXCASE];
static unsigned ncase;

static const u16 CNTS[] = {0, 1, 2, 0x100, 0x101, 0x8001, 0xFFFF};
static const u16 GATES[] = {0xFFFF, 0, 0x7FFF, 0x8000, 1};
static const u32 A58S[] = {0xFFFFFFFFu, 0, 1, 2, 5, 0xFC, 0x100, 0x7FFFFFFFu, (1u << 31), 0xFFFFFFFCu, 0x1FB};
static const u16 STAGES[] = {0xB13, 0xB12, 0xB14, 0x1B13, 0xFFFF, 0, 0x0B13u | 0x4000u};
#define N(a) ((unsigned)(sizeof(a) / sizeof(a[0])))

static void add(u16 step, u16 cnt, u16 gate, u32 a58, u16 stage) {
    Case *c = &cases[ncase];

    c->step = step;
    c->cnt = cnt;
    c->gate = gate;
    c->a58 = a58;
    c->stage = stage;
    c->tag = ++ncase;
}

void functest_support_Support_roll_talk_step(void) {
    unsigned i, s, k, w, bad = 0, per[13] = {0};
    static FmImg saved, restored;

    (void)fm_copy; (void)fm_pattern; (void)fm_cmp; (void)fm_far_controls;
    fm_save(&saved);

    /* every step byte with the counter, the gate, the text state and the stage word rotating through their edge values */
    for (s = 0; s < 256; s++)
        for (i = 0; i < N(CNTS); i++)
            for (k = 0; k < N(GATES); k++)
                add((u16)s, CNTS[i], GATES[k], A58S[(s + i + k) % N(A58S)], STAGES[(s * 3 + i + k) % N(STAGES)]);
    /* the two steps that read the text state and the stage word: all of their values against each other */
    for (s = 3; s <= 7; s += 4)
        for (i = 0; i < N(A58S); i++)
            for (k = 0; k < N(STAGES); k++)
                for (w = 0; w < N(GATES); w++)
                    add((u16)s, 1, GATES[w], A58S[i], STAGES[k]);
    FT_CHECK(ncase <= MAXCASE);


    for (w = 1; w <= 26; w++) {
        unsigned rejected = 0;

        for (i = 0; i < ncase && !rejected; i++) {
            g_wrong = w;
            if (!run_case(&cases[i], 1))
                rejected++;
            g_wrong = 0;
        }
        if (rejected == 0)
            fprintf(stderr, "support Support_roll_talk_step: the wrong model %u is not rejected\n", w);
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
    support__Support_roll_talk_step();
    ft_gen_hook = NULL;
    FT_CHECK(diff_win(ps1ram, shadow) == 0);
    ps1ram[0x1DC260] ^= 0x10;
    FT_CHECK(diff_win(ps1ram, shadow) != 0);

    for (i = 0; i < ncase; i++) {
        u32 st = cases[i].step;

        per[st >= 12 ? 12 : st]++;
        if (!run_case(&cases[i], 0))
            bad++;
    }
    FT_CHECK(bad == 0);
    for (i = 0; i < 13; i++)
        FT_CHECK(per[i] >= 35);
    fm_load(&saved);
    fm_save(&restored);
    FT_CHECK(fm_equal(&saved, &restored));
    if (getenv("FT_COUNTS") != NULL)
        fprintf(stderr, "support Support_roll_talk_step: %u cases\n", ncase);
}
