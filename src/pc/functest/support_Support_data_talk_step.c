/* Equivalence test of `Support_data_talk_step` of the SUPPORT overlay (src/ovl/support/support_screen.c, MATCHING since m7-swfix15; the C symbol of the PC build is support__Support_data_talk_step): the "Talk to Data" step of the support
 * car menu, a state machine on the step byte S = Support_step (unsigned). The expectation comes from the original asm, read instruction by instruction (Support_data_talk_step.s of the matching build's
 * split, the jump table jtbl_801D8100 and the code after it):
 *
 *   - S >= 12: nothing (the table is not entered). Otherwise the table: 0, 1 = 10, 2, 3, 4, 9, 11 below; 5, 6, 7, 8 do nothing.
 *   - 0: the four words at Support_view_focus_x go to Support_view_start_focus_x (word by word, ascending); then the reads A = the word Support_view_distance, B = Support_view_yaw, C = Support_view_pitch, D = the halfword Support_model_a_pos_x
 *     (sign-extended); Support_view_target_focus_y = -0x96, Support_view_target_distance = 0x100, Support_view_target_yaw = -0x150, Support_view_target_pitch = -0x20, the halfword D_801DC212 = 0x10; then the reads S' = the byte Support_step and
 *     E = the halfword Support_model_a_pos_z (sign-extended); Support_view_start_distance = A, Support_view_start_yaw = B, Support_view_start_pitch = C, Support_view_target_focus_x = D, Support_view_target_focus_z = E, Support_step = S' + 1.
 *   - 1 and 10: the halfword D_801DC212 is loaded unsigned, 1 is subtracted, it is stored back (halfword); if the stored halfword is 0 the byte Support_step (read AFTER the store) counts up;
 *     then Support_interpolate_view is called.
 *   - 2: Moji_start_slot_message(0, 0x801E4000, 0x8F); then the byte Support_step (read AFTER the call) counts up.
 *   - 3: when the word D_80098A58 is not negative, Support_step = 4 if its low byte is 1, 9 if the low byte is 3, else 2.
 *   - 4: Support_data_save_step().
 *   - 9: the quad copy as in step 0; the reads A = Support_view_distance, B = Support_view_yaw; Support_view_target_focus_x = 0x40, Support_view_target_focus_y = -0x96, Support_view_target_distance = 0x180, Support_view_target_pitch = 0x80, D_801DC212 = 0x10; the reads
 *     S' = Support_step, C = Support_view_pitch; Support_view_target_focus_z = 0, Support_view_target_yaw = 0, Support_view_start_distance = A, Support_view_start_yaw = B, Support_view_start_pitch = C, Support_step = S' + 1.
 *   - 11: the WORD Support_state_block = 1.
 *   - then, for every step (also S >= 12): Support_draw_frame().
 *
 * Two independent expectations per case: (1) `construct()`, step by step from the description (final image and call kinds); (2) `asm_model()`, the asm's loads and stores in order on a shadow image
 * (the same, and the memory at each call). Neither calls the C. The four callees are doubles that record their call (kind, arguments, the windows at the call) and then WRITE the step byte Support_step
 * with a value of their own (random per case and call), so that an early read of it is seen. Synthetic data in `ps1ram` at the data symbols' offsets, every byte of the windows a sentinel from a seeded
 * generator. Model-only controls (a wrong bound or constant, a wrong width or sign, an early read, a wrong callee) are each rejected by the cases. */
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

void support__Support_data_talk_step(void);
_Static_assert(FT_SAME_TYPE(support__Support_data_talk_step, Support_data_talk_step), "the step: Support_step_fn");
_Static_assert(FT_SAME_TYPE(support__Support_data_talk_step, Support_step_fn), "Support_step_fn");
void support__Support_data_save_step(void);
_Static_assert(FT_SAME_TYPE(support__Support_data_save_step, Support_data_save_step), "the callee double: Support_step_fn");

#define O_IDX 0x001DC208u  /* Support_state_block: the state block's first word (index byte, step byte) */
#define O_STEP 0x001DC209u /* Support_step: u8 */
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
#define O_E014 0x001EE014u
#define O_E018 0x001EE018u
#define O_A58 0x00098A58u /* D_80098A58: s32 */

static const struct {
    u32 lo, len;
} WIN[] = {
    {0x001DC200u, 0xB0u}, /* the state block 0x801DC208..0x801DC2AB and what lies around it */
    {0x001EE010u, 0x10u}, /* the halfwords Support_model_a_pos_x, 18 */
    {0x00098A50u, 0x10u}, /* D_80098A58 */
};
#define NWIN (sizeof(WIN) / sizeof(WIN[0]))
#define SNAPSZ (0xB0 + 0x10 * 2)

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
    u16 step, cnt;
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

/* what a callee does to the memory after it has recorded its call: a new value for the step byte, from the case, the kind and the call's number */
static void effect(u8 *img, int kind, int idx) {
    u32 h = (cur->tag * 2654435761u) ^ ((u32)kind * 0x9E3779B9u) ^ ((u32)(idx + 1) * 0x85EBCA6Bu);

    h ^= h >> 15;
    h *= 2246822519u;
    h ^= h >> 13;
    img[O_STEP] = (u8)(h >> 3);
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

    nmod = 0;
    sel = step >= 12 ? 12 : step;
    if (g_wrong == 1 && step >= 12)
        sel = step & 0xF; /* a table that is entered for larger values */
    if (g_wrong == 25 && sel == 10)
        sel = 8;
    switch (sel) {
    case 0:
        quad(img, O_V214);
        a = (s32)rd32(img, O_V224);
        b = (s32)rd32(img, O_V228);
        c = (s32)rd32(img, O_V22C);
        d = g_wrong == 14 ? (s32)rd16(img, O_E014) : (s32)(s16)rd16(img, O_E014);
        wr32(img, O_T250, (u32)-0x96);
        wr32(img, O_T25C, g_wrong == 10 ? 0x101 : 0x100);
        wr32(img, O_T260, g_wrong == 11 ? (u32)-0x14F : (u32)-0x150);
        wr32(img, O_T264, (u32)-0x20);
        wr16(img, O_CNT, 0x10);
        e = img[O_STEP];
        f = g_wrong == 12 ? (s32)rd16(img, O_E018) : (s32)(s16)rd16(img, O_E018);
        wr32(img, O_T240, (u32)a);
        wr32(img, O_T244, (u32)b);
        wr32(img, O_T248, (u32)(g_wrong == 13 ? b : c));
        wr32(img, O_T24C, (u32)d);
        wr32(img, O_T254, (u32)f);
        e++;
        img[O_STEP] = (u8)e;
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
        model_event(img, FTG_5382C, g_wrong == 8 ? 1 : 0, SUPPORT_TEXT, g_wrong == 9 ? 0x8E : 0x8F);
        img[O_STEP] = (u8)((g_wrong == 7 ? e : img[O_STEP]) + 1);
        break;
    case 3:
        a = (s32)rd32(img, O_A58);
        if (g_wrong == 4 ? a > 0 : g_wrong == 19 ? 1 : a >= 0) {
            u32 low = (u32)a & (g_wrong == 3 ? 0xFFFFu : 0xFFu);

            img[O_STEP] = low == 1 ? 4 : low == (g_wrong == 5 ? 4u : 3u) ? 9 : (g_wrong == 6 ? 3 : 2);
        }
        break;
    case 4:
        model_event(img, g_wrong == 24 ? FTG_SUP_8B68 : FTG_SUP_BBE0, 0, 0, 0);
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
    default: /* 5, 6, 7, 8 and S >= 12: nothing */
        if (g_wrong == 2 && sel >= 5 && sel <= 8)
            img[O_STEP] = (u8)(img[O_STEP] + 1);
        break;
    }
    if (g_wrong != 22)
        model_event(img, FTG_SUP_8490, 0, 0, 0);
    if (g_wrong == 23 && step == 6)
        model_event(img, FTG_SUP_8490, 0, 0, 0);
}

/* by construction: the step's writes as a table; its call kinds in order (the memory at the calls is the model's business) */
static int construct(u8 *img, int *kinds) {
    u32 step = img[O_STEP];
    int n = 0;
    unsigned i;

    switch (step) {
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
        if (step == 0) {
            wr32(img, O_T24C, (u32)(s32)(s16)rd16(img, O_E014));
            wr32(img, O_T250, (u32)-0x96);
            wr32(img, O_T254, (u32)(s32)(s16)rd16(img, O_E018));
            wr32(img, O_T25C, 0x100);
            wr32(img, O_T260, (u32)-0x150);
            wr32(img, O_T264, (u32)-0x20);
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
        break; /* the step byte is the callee's plus 1, below */
    case 3: {
        s32 v = (s32)rd32(img, O_A58);

        if (v >= 0)
            img[O_STEP] = (v & 0xFF) == 1 ? 4 : (v & 0xFF) == 3 ? 9 : 2;
        break;
    }
    case 4:
        kinds[n++] = FTG_SUP_BBE0;
        break;
    case 11:
        wr32(img, O_IDX, 1);
        break;
    default:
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
    wr32(ps1ram, O_A58, c->a58);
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

        /* the callees' effects are applied by the construction too, in the order of the calls: each writes the step byte; the step that reads the step byte after its call adds 1 to it */
        nk = construct(want, kinds);
        for (k = 0; k < nk; k++)
            effect(want, kinds[k], k);
        if (c->step == 2)
            want[O_STEP] = (u8)(want[O_STEP] + 1);
        effect(want, FTG_SUP_8490, nk);
        nk++;
        if (diff_win(shadow, want) != 0) {
            fprintf(stderr, "support Support_data_talk_step: case %u: construct() and asm_model() differ at 0x%X\n", c->tag, diff_win(shadow, want));
            FT_CHECK(0);
        }
        FT_CHECK(nk == nmod);
        for (k = 0; k < nk - 1; k++)
            if (mod[k].kind != kinds[k]) {
                fprintf(stderr, "support Support_data_talk_step: case %u: construct() and asm_model() call different functions\n", c->tag);
                FT_CHECK(0);
            }
        FT_CHECK(mod[nk - 1].kind == FTG_SUP_8490);
    }

    ngot = 0;
    ft_gen_hook = hook;
    support__Support_data_talk_step();
    ft_gen_hook = NULL;

    bad = diff_win(ps1ram, shadow);
    if (bad != 0 || ngot != nmod)
        ok = 0;
    for (k = 0; ok && k < nmod; k++)
        if (got[k].kind != mod[k].kind || got[k].a != mod[k].a || got[k].b != mod[k].b || got[k].c != mod[k].c || memcmp(got[k].snap, mod[k].snap, SNAPSZ) != 0)
            ok = 0;
    if (!ok && !controls)
        fprintf(stderr, "support Support_data_talk_step: case %u (step %u cnt 0x%X a58 0x%X): 0x%X: got 0x%02X want 0x%02X, calls %d want %d\n", c->tag, c->step, c->cnt, c->a58, bad, ps1ram[bad], shadow[bad],
                ngot, nmod);
    return ok;
}

#define MAXCASE 20000
static Case cases[MAXCASE];
static unsigned ncase;

static const u16 CNTS[] = {0, 1, 2, 0x100, 0x101, 0x8001, 0xFFFF};
static const u32 A58S[] = {0xFFFFFFFFu, 0, 1, 2, 3, 4, 5, 9, 0xFC, 0x100, 0x101, 0x103, 0x7FFFFFFFu, (1u << 31), 0xFFFFFFFCu, 0x1FB, (1u << 31) | 1u, (1u << 31) | 3u};
#define N(a) ((unsigned)(sizeof(a) / sizeof(a[0])))

static void add(u16 step, u16 cnt, u32 a58) {
    Case *c = &cases[ncase];

    c->step = step;
    c->cnt = cnt;
    c->a58 = a58;
    c->tag = ++ncase;
}

void functest_support_Support_data_talk_step(void) {
    unsigned i, s, w, bad = 0, per[13] = {0};
    static FmImg saved, restored;

    (void)fm_copy; (void)fm_pattern; (void)fm_cmp; (void)fm_far_controls;
    fm_save(&saved);

    /* every step byte with the counter and the text state rotating through their edge values */
    for (s = 0; s < 256; s++)
        for (i = 0; i < N(CNTS); i++)
            for (w = 0; w < 5; w++)
                add((u16)s, CNTS[i], A58S[(w + s + i) % N(A58S)]);
    /* the step that reads the text state: all of its values */
    for (i = 0; i < N(A58S); i++)
        add(3, 1, A58S[i]);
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
            fprintf(stderr, "support Support_data_talk_step: the wrong model %u is not rejected\n", w);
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
    support__Support_data_talk_step();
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
        fprintf(stderr, "support Support_data_talk_step: %u cases\n", ncase);
}
