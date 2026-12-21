/* Equivalence test of `Support_open_step` of the SUPPORT overlay (src/ovl/support/support_screen.c, MATCHING since m7-swfix15; the C symbol of the PC build is support__Support_open_step): one step of the
 * SUPPORT screen's state block. The expectation comes from the original asm, read instruction by instruction (Support_open_step.s of the matching build's split, and
 * Support_set_player_start.s for the callee that runs for real, since it lives in the same object and cannot be doubled):
 *
 *   - the step byte S = Support_step (unsigned). S == 1: if the byte D_80098788 is 0 the step byte is cleared, the byte Support_state_block gets +1, and Sound_queue_command(0x2B, 1, 0) is
 *     called; if it is not 0 nothing at all happens. Any other S (0, and also 2 and more): S+1 is stored in Support_step, then the words Support_model_a_header_w0 = 0x112003,
 *     Support_view_distance = 0x180, Support_view_pitch = 0x80, Support_view_focus_x = 0x40, Support_view_focus_y = -0x96, Support_view_yaw = 0, Support_view_focus_z = 0, Support_model_a_step = 0, Support_model_a_header_w1 = 0x30000, Support_model_b_step = 0,
 *     Support_model_b_header_w0 = 0x52003, Support_model_b_header_w1 = 0x30000 in that order, then Support_set_player_start(the signed byte Support_player_start_by_stage[the signed byte at Game_stage]) and then Sound_key_off_voices_15_to_23();
 *   - Support_set_player_start(a): g = the halfword at Game_stage; a = 9 when g is 0xB13; a = 9 when g is 0x61B; o = a * 8 (32-bit); with v1..v4 the halfwords at Support_player_start_x + o,
 *     Support_player_start_y + o, Support_player_start_z + o, Support_player_start_yaw + o: Player_work_pos2, Player_work_pos = v1 (halfwords), Player_work_fix2, Player_work_fix = v1 << 16 (words); D_800B51DE, D_800B51C6 = v2, D_800B51E8,
 *     D_800B51D0 = v2 << 16; Player_work_rot2, Player_work_rot = 0 (halfwords); D_800B51E0, D_800B51C8 = v3, D_800B51EC, D_800B51D4 = v3 << 16; D_800B5210, D_800B5208 = 0 (halfwords);
 *     D_800B5225, D_800B5224, D_800B5227, Player_work_carry = 0 (bytes); D_800B520E, D_800B5206 = v4 (halfwords). The v-reads come after the earlier stores of the function (the table
 *     at o reaches Support_view_focus_x..: a case with a = 0x25 / 0x26 reads words the function has just written).
 *
 * Two independent expectations per case: (1) `construct()`, field by field from the description; (2) `asm_model()`, the asm's loads and stores in order on a shadow image.
 * Neither calls the C. The two recording doubles (Sound_queue_command and Sound_key_off_voices_15_to_23, wraps.c) record their calls; the A008 and B314 doubles also snapshot the windows at their call, so
 * the order of the stores and the callee's effects against each call is checked (the step and index writes before the sound request). Synthetic data in `ps1ram` at the data symbols' offsets; every byte of the windows is a
 * sentinel from a seeded generator. 18 model-only controls (a wrong compare, a dropped store, a wrong constant, a wrong width or sign, a dropped special case of the callee, the sound requested before the step and index writes)
 * are each rejected by the cases. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "wraps.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void support__Support_open_step(void);

#define OFF_STEP 0x001DC209u  /* Support_step: u8 */
#define OFF_INDEX 0x001DC208u /* Support_state_block: u8 */
#define OFF_TABLE 0x001DC138u /* Support_player_start_by_stage: s8[] */
#define OFF_MUSIC 0x00098788u /* D_80098788: u8 */
#define OFF_STAGE 0x000C1B60u /* Game_stage: s8 (the halfword for the callee) */
#define OFF_C0E8 0x001DC0E8u  /* Support_player_start_x, Support_player_start_y, Support_player_start_z and Support_player_start_yaw occupy one 8-byte row */

static const struct {
    u32 lo, len;
} WIN[] = {
    {0x001DBC00u, 0x900u}, /* the overlay's table windows, the step and index bytes and the six words 0x1DC214..0x1DC22C (the callee's reads reach all of it) */
    {0x001EE000u, 0x10u},  /* the first command buffer */
    {0x001EE800u, 0x10u},  /* the second */
    {0x00098780u, 0x10u},  /* D_80098788 */
    {0x000C1B58u, 0x10u},  /* Game_stage */
    {0x000B51C0u, 0x70u},  /* the player's start values Player_work_pos ... D_800B5227 */
};
#define NWIN (sizeof(WIN) / sizeof(WIN[0]))

static u8 shadow[PS1_RAM_SIZE];
static u8 want[PS1_RAM_SIZE];
static u8 snap_model[PS1_RAM_SIZE]; /* the shadow at the model's call of Sound_key_off_voices_15_to_23 */
static u8 snap_got[PS1_RAM_SIZE];   /* ps1ram at the C's call of it */
static u8 snap_model_a[PS1_RAM_SIZE]; /* the shadow at the model's call of Sound_queue_command (the sound) */
static u8 snap_got_a[PS1_RAM_SIZE];   /* ps1ram at the C's call of it */

static u32 rd16(const u8 *img, u32 off) {
    u16 v;
    memcpy(&v, img + off, 2);
    return v;
}
static void wr32(u8 *img, u32 off, u32 v) {
    memcpy(img + off, &v, 4);
}
static void wr16(u8 *img, u32 off, u16 v) {
    memcpy(img + off, &v, 2);
}

static void copy_win(u8 *dst, const u8 *src) {
    unsigned i;

    for (i = 0; i < NWIN; i++)
        memcpy(dst + WIN[i].lo, src + WIN[i].lo, WIN[i].len);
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

static unsigned g_wrong; /* the model-only controls: 0 = the asm */

/* what the recording doubles saw */
typedef struct {
    int sounds;
    long long sa, sb, sc;
    int b314;
} Calls;
static Calls got;
static Calls model_calls;
static int snapshot_on;

static long long hook(int kind, long long a, long long b, long long c) {
    if (kind == FTG_A008) {
        got.sounds++;
        got.sa = a;
        got.sb = b;
        got.sc = c;
        if (snapshot_on)
            copy_win(snap_got_a, ps1ram);
    } else if (kind == FTG_B314) {
        got.b314++;
        if (snapshot_on)
            copy_win(snap_got, ps1ram);
    } else {
        got.sounds += 1000; /* a call that is not in the description */
    }
    return 0;
}

/* Support_set_player_start on the shadow image, from its asm */
static void callee_model(u8 *img, s32 a0) {
    u32 g = rd16(img, OFF_STAGE);
    s32 o;
    u32 v;

    if (g_wrong != 13 && g == 0xB13)
        a0 = 9;
    if (g == 0x61B)
        a0 = g_wrong == 14 ? 10 : 9;
    o = a0 * (g_wrong == 15 ? 4 : 8);
    v = rd16(img, OFF_C0E8 + (u32)o);
    wr16(img, 0xB51DC, (u16)v);
    wr16(img, 0xB51C4, (u16)v);
    wr32(img, 0xB51E4, v << (g_wrong == 16 ? 8 : 16));
    wr32(img, 0xB51CC, v << 16);
    v = rd16(img, OFF_C0E8 + 2u + (u32)o);
    wr16(img, 0xB51DE, (u16)v);
    wr16(img, 0xB51C6, (u16)v);
    wr32(img, 0xB51E8, v << 16);
    wr32(img, 0xB51D0, v << 16);
    v = rd16(img, OFF_C0E8 + 4u + (u32)o);
    wr16(img, 0xB520C, 0);
    wr16(img, 0xB5204, 0);
    wr16(img, 0xB51E0, (u16)v);
    wr16(img, 0xB51C8, (u16)v);
    wr32(img, 0xB51EC, v << 16);
    wr32(img, 0xB51D4, v << 16);
    v = rd16(img, OFF_C0E8 + 6u + (u32)o);
    wr16(img, 0xB5210, 0);
    wr16(img, 0xB5208, 0);
    /* PS1-layout: the four player bytes at 0x800B5224..0x800B5227 */
    img[0xB5225] = 0;
    img[0xB5224] = 0;
    img[0xB5227] = 0;
    img[0xB5226] = 0;
    wr16(img, 0xB520E, (u16)v);
    wr16(img, 0xB5206, (u16)v);
}

/* the asm on a shadow image */
static void asm_model(u8 *img) {
    u32 step = img[OFF_STEP];

    memset(&model_calls, 0, sizeof(model_calls));
    if (g_wrong == 1 ? step >= 1 && step <= 2 : step == 1) {
        if (g_wrong == 2 ? 1 : g_wrong == 3 ? img[OFF_MUSIC] != 0 : img[OFF_MUSIC] == 0) {
            /* the retail order: the step is cleared and the index counted up BEFORE the sound is requested; control 18 has the sound first */
            if (g_wrong == 18 && snapshot_on)
                copy_win(snap_model_a, img);
            img[OFF_STEP] = g_wrong == 4 ? img[OFF_STEP] : 0;
            img[OFF_INDEX] = (u8)(img[OFF_INDEX] + (g_wrong == 5 ? 2 : 1));
            if (g_wrong != 18 && snapshot_on)
                copy_win(snap_model_a, img);
            model_calls.sounds = 1;
            model_calls.sa = g_wrong == 6 ? 0x2C : 0x2B;
            model_calls.sb = 1;
            model_calls.sc = 0;
        }
        return;
    }
    if (g_wrong != 7)
        img[OFF_STEP] = (u8)(step + 1);
    wr32(img, 0x1EE000, 0x112003);
    wr32(img, 0x1DC224, 0x180);
    wr32(img, 0x1DC22C, 0x80);
    wr32(img, 0x1DC214, 0x40);
    wr32(img, 0x1DC218, g_wrong == 12 ? (u32)-0x95 : (u32)-0x96);
    wr32(img, 0x1DC228, 0);
    wr32(img, 0x1DC21C, 0);
    wr32(img, 0x1EE008, 0);
    wr32(img, 0x1EE004, 0x30000);
    wr32(img, 0x1EE808, g_wrong == 17 ? 1 : 0);
    wr32(img, 0x1EE800, g_wrong == 8 ? 0x52004 : 0x52003);
    wr32(img, 0x1EE804, 0x30000);
    {
        s32 stage = g_wrong == 9 ? (s32)(u8)img[OFF_STAGE] : (s32)(s8)img[OFF_STAGE];
        s32 a0 = g_wrong == 10 ? (s32)(u8)img[OFF_TABLE + (u32)stage] : (s32)(s8)img[OFF_TABLE + (u32)stage];

        callee_model(img, a0);
    }
    if (g_wrong != 11) {
        model_calls.b314 = 1;
        if (snapshot_on)
            copy_win(snap_model, img);
    }
}

/* by construction: the function's own writes as a table */
static void construct(u8 *img) {
    u32 step = img[OFF_STEP];
    s32 a0;

    if (step == 1) {
        if (img[OFF_MUSIC] == 0) {
            img[OFF_STEP] = 0;
            img[OFF_INDEX]++;
        }
        return;
    }
    {
        static const struct {
            u32 off, val;
        } F[] = {{0x1EE000, 0x112003}, {0x1DC224, 0x180}, {0x1DC22C, 0x80}, {0x1DC214, 0x40}, {0x1DC218, (u32)-0x96}, {0x1DC228, 0}, {0x1DC21C, 0},
                 {0x1EE008, 0},        {0x1EE004, 0x30000}, {0x1EE808, 0},    {0x1EE800, 0x52003}, {0x1EE804, 0x30000}};
        unsigned i;

        img[OFF_STEP] = (u8)(step + 1);
        for (i = 0; i < sizeof(F) / sizeof(F[0]); i++)
            wr32(img, F[i].off, F[i].val);
    }
    a0 = (s8)img[OFF_TABLE + (u32)(s32)(s8)img[OFF_STAGE]];
    callee_model(img, a0);
}

typedef struct {
    u8 step, music, stage, stagehi, tab;
    u32 tag;
} Case;

static u32 rng_state;
static u32 rnd(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static struct {
    unsigned init, wait_go, wait_block, special_b13, special_61b, tab_overlap, neg_arg;
} cnt;

static void fill(const Case *c) {
    unsigned i;
    u32 j;

    rng_state = 0x9E3779B9u ^ (c->tag * 0x85EBCA6Bu) ^ 1u;
    for (i = 0; i < NWIN; i++)
        for (j = 0; j < WIN[i].len; j++)
            ps1ram[WIN[i].lo + j] = (u8)(rnd() >> 11);
    ps1ram[OFF_STEP] = c->step;
    ps1ram[OFF_MUSIC] = c->music;
    ps1ram[OFF_STAGE] = c->stage;
    ps1ram[OFF_STAGE + 1] = c->stagehi;
    ps1ram[OFF_TABLE + (u32)(s32)(s8)c->stage] = c->tab;
}

static int run_case(const Case *c, int controls) {
    u32 bad;
    int ok = 1, want_sounds;

    fill(c);
    copy_win(shadow, ps1ram);
    copy_win(want, ps1ram);
    snapshot_on = 1;
    asm_model(shadow);
    if (!controls) {
        construct(want);
        if (diff_win(shadow, want) != 0) {
            fprintf(stderr, "support Support_open_step: case %u: construct() and asm_model() differ at 0x%X\n", c->tag, diff_win(shadow, want));
            FT_CHECK(0);
        }
    }

    memset(&got, 0, sizeof(got));
    ft_gen_hook = hook;
    support__Support_open_step();
    ft_gen_hook = NULL;

    want_sounds = model_calls.sounds;
    bad = diff_win(ps1ram, shadow);
    if (bad != 0 || got.sounds != want_sounds || got.b314 != model_calls.b314 || (want_sounds && (got.sa != model_calls.sa || got.sb != model_calls.sb || got.sc != model_calls.sc)))
        ok = 0;
    if (ok && model_calls.b314 && diff_win(snap_got, snap_model) != 0)
        ok = 0;
    if (ok && model_calls.sounds && diff_win(snap_got_a, snap_model_a) != 0) /* the memory at the sound request: the writes before it are done */
        ok = 0;
    if (!ok && !controls) {
        fprintf(stderr, "support Support_open_step: case %u (step %u music %u stage %u hi %u tab %u): 0x%X: got 0x%02X want 0x%02X, sounds %d want %d, B314 %d want %d\n", c->tag, c->step,
                c->music, c->stage, c->stagehi, c->tab, bad, ps1ram[bad], shadow[bad], got.sounds, want_sounds, got.b314, model_calls.b314);
    }
    return ok;
}

#define MAXCASE 40000
static Case cases[MAXCASE];
static unsigned ncase;

static void add(u8 step, u8 music, u8 stage, u8 stagehi, u8 tab) {
    Case *c = &cases[ncase];

    c->step = step;
    c->music = music;
    c->stage = stage;
    c->stagehi = stagehi;
    c->tab = tab;
    c->tag = ++ncase;
}

static void count(const Case *c) {
    if (c->step == 1) {
        if (c->music == 0)
            cnt.wait_go++;
        else
            cnt.wait_block++;
        return;
    }
    cnt.init++;
    if (c->stage == 0x13 && c->stagehi == 0x0B)
        cnt.special_b13++;
    if (c->stage == 0x1B && c->stagehi == 0x06)
        cnt.special_61b++;
    if (c->tab == 0x25 || c->tab == 0x26 || c->tab == 0x24)
        cnt.tab_overlap++;
    if (c->tab >= 0x80)
        cnt.neg_arg++;
}

void functest_support_Support_open_step(void) {
    static const u8 STEPS[] = {0, 1, 2, 3, 0x7F, 0x80, 0xFF};
    static const u8 MUSICS[] = {0, 1, 0xFF};
    static const u8 HIS[] = {0, 0x06, 0x0B, 0x0C, 0xFF};
    static const u8 TABS[] = {0, 1, 9, 0x24, 0x25, 0x26, 0x7F, 0x80, 0xFF};
    unsigned i, s, m, h, st, w, bad = 0;

    /* every step byte, the music byte at its edges, every stage byte with the high byte around the two special halfwords */
    for (s = 0; s < sizeof(STEPS); s++)
        for (m = 0; m < sizeof(MUSICS); m++)
            for (h = 0; h < sizeof(HIS); h++)
                for (st = 0; st < 256; st++)
                    add(STEPS[s], MUSICS[m], (u8)st, HIS[h], (u8)(st * 37u + s * 11u + m * 5u));
    /* the table byte at its edges (the callee's offsets reach back to the function's own stores at 0x24..0x26) */
    for (s = 0; s < sizeof(STEPS); s++)
        for (h = 0; h < sizeof(HIS); h++)
            for (i = 0; i < sizeof(TABS); i++)
                for (st = 0; st < 256; st += 15)
                    if (ncase < MAXCASE)
                        add(STEPS[s], 0, (u8)st, HIS[h], TABS[i]);
    /* the two special halfwords of the callee (0xB13: stage 0x13 over 0x0B, 0x61B: stage 0x1B over 0x06) and their neighbours, with every table byte */
    for (s = 0; s < sizeof(STEPS); s++)
        for (i = 0; i < sizeof(TABS); i++)
            for (h = 0; h < 8; h++) {
                static const u8 PAIRS[8][2] = {{0x13, 0x0B}, {0x1B, 0x06}, {0x14, 0x0B}, {0x13, 0x0C}, {0x1C, 0x06}, {0x1B, 0x07}, {0x12, 0x0B}, {0x1A, 0x06}};

                add(STEPS[s], 0, PAIRS[h][0], PAIRS[h][1], TABS[i]);
            }
    FT_CHECK(ncase <= MAXCASE);

    {
        static u8 keep[PS1_RAM_SIZE]; /* the windows of ps1ram are put back at the end */

        copy_win(keep, ps1ram);

        /* the collateral-store control: a stray store inside a window after the call must be seen by the comparison */
        fill(&cases[1]);
        copy_win(shadow, ps1ram);
        snapshot_on = 0;
        asm_model(shadow);
        support__Support_open_step();
        FT_CHECK(diff_win(ps1ram, shadow) == 0);
        ps1ram[0xB5200] ^= 0x10;
        FT_CHECK(diff_win(ps1ram, shadow) != 0);

        for (w = 1; w <= 18; w++) {
            unsigned rejected = 0;

            for (i = 0; i < ncase && !rejected; i++) {
                g_wrong = w;
                if (!run_case(&cases[i], 1))
                    rejected++;
                g_wrong = 0;
            }
            if (rejected == 0)
                fprintf(stderr, "support Support_open_step: the wrong model %u is not rejected\n", w);
            FT_CHECK(rejected > 0);
        }

        memset(&cnt, 0, sizeof(cnt));
        for (i = 0; i < ncase; i++) {
            count(&cases[i]);
            if (!run_case(&cases[i], 0))
                bad++;
        }
        FT_CHECK(bad == 0);
        copy_win(ps1ram, keep);
    }
    if (getenv("FT_COUNTS") != NULL)
        fprintf(stderr, "support Support_open_step: %u cases: init %u wait_go %u wait_block %u b13 %u 61b %u tab_overlap %u neg_arg %u\n", ncase, cnt.init, cnt.wait_go, cnt.wait_block,
                cnt.special_b13, cnt.special_61b, cnt.tab_overlap, cnt.neg_arg);
    FT_CHECK(cnt.init > 10000 && cnt.wait_go > 1000 && cnt.wait_block > 1000 && cnt.special_b13 > 40 && cnt.special_61b > 40 && cnt.tab_overlap > 100 && cnt.neg_arg > 1000);
}
