/* DATA-OK: test fixtures, not game data. The hex literals are table addresses, record offsets, keys, tags, flag words, choice words and expected values derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `Stage_idx_apply_choices` (src/main/game_80037534.c): the stage's walk that gives each of the 0x800 twelve-byte IDX records at D_8015C006/D_8015C008
 * its weight and table entry from the stage's 2-bit choices. The asm is Stage_idx_apply_choices.s of the matching build's split. In words:
 *
 *   - the halfword Stage_downtown_setup_request (the two request bytes Stage_downtown_setup_request / Stage_city_hall_setup_request) not 0: Stage_choice_setup() first;
 *   - stage = the signed byte Game_stage (read after that call), grp = the signed byte Stage_choice_group_by_stage[stage]; negative: nothing more happens (the first record's word is not written);
 *   - the first record's address word D_8015C008 = 1, then the 16 table entries tbl[i] = Stage_hed_find_node(Stage_choice_node_keys[i]), i = 0..15 in order (the asm's three nested loops, 2 x 2 x 4);
 *   - Game_stage read again equal to 6: Stage_choice_get_for_stage(6, 0x1C7) - 1 below 2 (unsigned: the answer 1 or 2) sets the halfwords D_8015D554/56/58 (record 0x1C7's +0/+2/+4) to -0x1200, -0x300,
 *     0xA00, any other answer to -0x11F0, -0x300, 0xA10; then Stage_choice_get_for_stage(6, 0x1F8) the same way for D_8015D7A0/A2/A4 (record 0x1F8): 0x2000, -0x300, 0xE00, else 0x2010, -0x300, 0xE10;
 *   - tagged = (stage - 5) below 2 (unsigned, the first read's stage); for each block g = 0, 16, ..., 0x7F0: bits = the word Stage_choice_words[grp * 0x80 + g / 16]; for its 16 records n = g + s,
 *     o = n * 12: the address word at D_8015C008 + o is 0: return at once (the first word stays 1); n == 0: nothing; sel = (bits >> 2s) & 3: 0 stores 0 in the halfword D_8015C006 + o; 3
 *     nothing; 1 and 2 store 0x64 / 0xC8 there, then koff = ((the word at (the word at obj + 0x18) & 0xFFFFFF) >> 12) & 0xC (obj: the address word) and the address word becomes the table
 *     word at byte koff + (tagged and (the word at obj & 0xFFFF0000) == 0x81000000 ? 0 : 0x20) + (sel == 2 ? 0x10 : 0);
 *   - after the last block the first word is 0.
 *
 * The callees: Stage_hed_find_node (the HED lookup, C) is replaced by the test's lookup (wraps.c, ft_hook_Stage_hed_find_node), which records each key with the first record's word at the time of the
 * call and answers a hash of the key; Stage_choice_setup (C, cross-object) by the generic hook (--wrap, FTG_B5B4), which records the call with the request halfword and the first word, and in
 * some scenes changes the stage's group byte or the stage byte (the asm reads both after the call); Stage_choice_get_for_stage (MATCHING, C in the same unit) runs for real and the model has its own
 * copy of it. Expectations: (1) literal rows, whose wanted RAM is the pre-image plus the stores written out by hand (a negative group with and without a request, every choice for
 * untagged and tagged objects, the tag test at its edges, every table quarter, both answers of both stage 6 probes, each early stop, a null first word before the call, the last record,
 * a hook that makes the group negative); (2) `model()`, the asm in its own order on the same RAM: the C must leave the whole 2 MB RAM byte-identical to the model and make the same calls
 * in the same order, on seeded random scenes (the counters assert that every path is reached). Five flawed models (record 0 not skipped, the tag test in every stage, the two table halves
 * of sel 1 and 2 swapped, the first word left 1, koff from bits 13..12) must each make the literal rows fail. What no scene can show: the real Stage_choice_setup (its own test covers it) and a
 * stored address outside the RAM. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "wraps.h"

#include <stdio.h>
#include <string.h>

void Stage_idx_apply_choices(void);
extern u8 D_8015C008[];

#define SGN (1u << 31) /* KSEG0 base: the address is set by the sign bit, no literal 0x80... in this file */
#define K(x) (SGN + (x))

#define STAGE 0x000C1B60u  /* Game_stage */
#define REQ 0x000C1B74u    /* Stage_downtown_setup_request: the request halfword */
#define TABLE 0x00089F04u  /* Stage_choice_group_by_stage: the group byte of each stage */
#define NTAB 0x20u
#define KEYS 0x00089F24u   /* Stage_choice_node_keys: 16 keys */
#define GROUPS 0x000BD3B8u /* Stage_choice_words: 4 groups of 0x80 words */
#define NGRP 4u
#define RECS 0x0015C000u /* D_8015C008 - 8: 0x800 records of 12 bytes */
#define NREC 0x800u
#define OBJS 0x00170000u
#define OBJSZ 0x20u
#define NOBJ 8u
#define FLAGS 0x00180000u
#define V1 (RECS + 0x1C7u * 12u) /* D_8015D554 */
#define V2 (RECS + 0x1F8u * 12u) /* D_8015D7A0 */

static u8 pre[PS1_RAM_SIZE], mres[PS1_RAM_SIZE], want[PS1_RAM_SIZE];

static u32 rd32(const u8 *m, u32 off) {
    u32 v;

    memcpy(&v, m + off, 4);
    return v;
}
static void wr32(u8 *m, u32 off, u32 v) {
    memcpy(m + off, &v, 4);
}
static u32 rd16(const u8 *m, u32 off) {
    u16 v;

    memcpy(&v, m + off, 2);
    return v;
}
static void wr16(u8 *m, u32 off, u32 v) {
    u16 h = (u16)v;

    memcpy(m + off, &h, 2);
}

/* ---- the callees' doubles and the call log ---- */
enum { L_LOOKUP = 1, L_B5B4 };
typedef struct {
    int n;
    u32 e[40][3]; /* kind, argument, the first record's word at the call */
} Log;
static Log log_c, log_m, *cur;
static int fx;  /* what Stage_choice_setup's double does: 0 nothing, 1 the stage's group byte := fxv, 2 the stage byte := fxv */
static u8 fxv;

static void note(u32 kind, u32 arg) {
    if (cur->n < 40) {
        cur->e[cur->n][0] = kind;
        cur->e[cur->n][1] = arg;
        cur->e[cur->n][2] = rd32(ps1ram, RECS + 8);
    }
    cur->n++;
}
static u32 tval(u32 key) {
    return (key * 0x9E3779B1u) ^ 0x5BD1E995u;
}
static s32 lookup(s32 key) {
    note(L_LOOKUP, (u32)key);
    return (s32)tval((u32)key);
}
static void b5b4(void) {
    note(L_B5B4, rd16(ps1ram, REQ));
    if (fx == 1)
        ps1ram[TABLE + (u32)(s32)(s8)ps1ram[STAGE]] = fxv;
    else if (fx == 2)
        ps1ram[STAGE] = fxv;
}
static long long gen_hook(int kind, long long a, long long b, long long c) {
    (void)a;
    (void)b;
    (void)c;
    FT_CHECK(kind == FTG_B5B4);
    b5b4();
    return 0;
}

/* ---- the model ---- */
enum { C_NEG, C_CALL, C_V1A, C_V1B, C_V2A, C_V2B, C_SEL0, C_SEL1T, C_SEL1U, C_SEL2T, C_SEL2U, C_SEL3, C_REC0, C_STOP, C_FULL, C_FX1, C_FX2, NCOV };
static const char *const cov_name[NCOV] = {"negGroup", "b5b4Call", "v1Near", "v1Far", "v2Near", "v2Far", "sel0", "sel1Tagged", "sel1Untagged", "sel2Tagged", "sel2Untagged", "sel3",
                                           "record0", "earlyStop", "fullWalk", "hookGroup", "hookStage"};
static unsigned cov[NCOV];
/* the model-only controls: 1 record 0 not skipped, 2 the tag test in every stage, 3 the table halves of sel 1 and 2 swapped, 4 the first word left 1, 5 koff from bits 13..12 */
static int flaw;

/* Stage_choice_get_for_stage(6, rec), the asm's answer: -1 without a group, else the record's 2-bit choice */
static s32 choice6(s32 rec) {
    s32 grp = (s8)ps1ram[TABLE + 6];

    if (grp < 0)
        return -1;
    return (s32)((rd32(ps1ram, GROUPS + (u32)grp * 0x200u + (u32)(rec >> 4) * 4u) >> ((rec & 0xF) * 2)) & 3u);
}

/* the asm with its registers, on ps1ram */
static void model(void) {
    s32 stage, grp, s3, s4, a1;
    u32 tbl[16], t2, t1, a0, v1, v0, w;
    int i;

    if (rd16(ps1ram, REQ) != 0) {
        b5b4();
        cov[C_CALL]++;
    }
    stage = (s8)ps1ram[STAGE];
    grp = (s8)ps1ram[TABLE + (u32)stage];
    if (grp < 0) {
        cov[C_NEG]++;
        return;
    }
    wr32(ps1ram, RECS + 8, 1);
    for (i = 0; i < 16; i++)
        tbl[i] = (u32)lookup((s32)rd32(ps1ram, KEYS + (u32)i * 4u));
    if ((s8)ps1ram[STAGE] == 6) {
        if ((u32)(choice6(0x1C7) - 1) < 2) {
            wr16(ps1ram, V1, (u32)-0x1200);
            wr16(ps1ram, V1 + 2, (u32)-0x300);
            wr16(ps1ram, V1 + 4, 0xA00);
            cov[C_V1A]++;
        } else {
            wr16(ps1ram, V1, (u32)-0x11F0);
            wr16(ps1ram, V1 + 2, (u32)-0x300);
            wr16(ps1ram, V1 + 4, 0xA10);
            cov[C_V1B]++;
        }
        if ((u32)(choice6(0x1F8) - 1) < 2) {
            wr16(ps1ram, V2, 0x2000);
            wr16(ps1ram, V2 + 2, (u32)-0x300);
            wr16(ps1ram, V2 + 4, 0xE00);
            cov[C_V2A]++;
        } else {
            wr16(ps1ram, V2, 0x2010);
            wr16(ps1ram, V2 + 2, (u32)-0x300);
            wr16(ps1ram, V2 + 4, 0xE10);
            cov[C_V2B]++;
        }
    }
    t1 = flaw == 2 ? 1u : (u32)(stage - 5) < 2;
    for (s3 = 0; s3 < 0x800; s3 += 16) {
        t2 = rd32(ps1ram, GROUPS + ((u32)grp << 9) + (u32)(s3 >> 4) * 4u);
        for (s4 = 0, a1 = s3; s4 < 16; s4++, a1++) {
            a0 = (u32)a1 * 12u;
            if (rd32(ps1ram, RECS + 8 + a0) == 0) {
                cov[C_STOP]++;
                return;
            }
            if (a1 == 0 && flaw != 1) {
                cov[C_REC0]++;
                continue;
            }
            v1 = (t2 >> (s4 * 2)) & 3u;
            if (v1 == 0) {
                wr16(ps1ram, RECS + 6 + a0, 0);
                cov[C_SEL0]++;
                continue;
            }
            if (v1 == 3) {
                cov[C_SEL3]++;
                continue;
            }
            wr16(ps1ram, RECS + 6 + a0, v1 == 1 ? 0x64 : 0xC8);
            v1 = v1 == 1 ? (flaw == 3 ? 0x10u : 0u) : (flaw == 3 ? 0u : 0x10u); /* the half of sel 1 / sel 2 */
            v0 = rd32(ps1ram, RECS + 8 + a0); /* the object, read again */
            if (!(t1 && (rd32(ps1ram, v0 & 0x1FFFFFu) & 0xFFFF0000u) == 0x81000000u))
                v1 += 0x20; /* untagged */
            cov[v1 == 0 ? C_SEL1T : v1 == 0x10 ? C_SEL2T : v1 == 0x20 ? C_SEL1U : C_SEL2U]++;
            w = rd32(ps1ram, rd32(ps1ram, (v0 & 0x1FFFFFu) + 0x18) & 0x1FFFFFu); /* & 0xFFFFFF in the asm: the RAM's 2 MB */
            v0 = flaw == 5 ? (w >> 10) & 0xCu : (w >> 12) & 0xCu;
            wr32(ps1ram, RECS + 8 + a0, tbl[(v0 + v1) / 4]);
        }
    }
    if (flaw != 4)
        wr32(ps1ram, RECS + 8, 0);
    cov[C_FULL]++;
}

/* ---- running ---- */
static long first_diff(const u8 *a, const u8 *b) {
    u32 i;

    if (memcmp(a, b, PS1_RAM_SIZE) == 0)
        return -1;
    for (i = 0; i < PS1_RAM_SIZE; i++)
        if (a[i] != b[i])
            return (long)i;
    return -1;
}
static int same_log(const Log *a, const Log *b) {
    int i;

    if (a->n != b->n || a->n > 40)
        return 0;
    for (i = 0; i < a->n; i++)
        if (memcmp(a->e[i], b->e[i], sizeof(a->e[i])) != 0)
            return 0;
    return 1;
}
/* the scene in ps1ram is the pre-image: the model's result in mres (log_m), the C's in ps1ram (log_c) */
static void run_both(void) {
    memcpy(pre, ps1ram, PS1_RAM_SIZE);
    cur = &log_m;
    log_m.n = 0;
    model();
    memcpy(mres, ps1ram, PS1_RAM_SIZE);
    memcpy(ps1ram, pre, PS1_RAM_SIZE);
    cur = &log_c;
    log_c.n = 0;
    ft_hook_Stage_hed_find_node = lookup;
    ft_gen_hook = gen_hook;
    Stage_idx_apply_choices();
    ft_hook_Stage_hed_find_node = NULL;
    ft_gen_hook = NULL;
}
static void agree(const char *name) {
    long d;

    run_both();
    d = first_diff(mres, ps1ram);
    if (d >= 0)
        fprintf(stderr, "Stage_idx_apply_choices test: %s: the C differs from the model at 0x%lX (0x%02X vs 0x%02X)\n", name, d, ps1ram[d], mres[d]);
    FT_CHECK(d < 0);
    if (!same_log(&log_m, &log_c))
        fprintf(stderr, "Stage_idx_apply_choices test: %s: the calls differ (%d vs %d)\n", name, log_c.n, log_m.n);
    FT_CHECK(same_log(&log_m, &log_c));
}

/* ---- the scenes ---- */
static const u32 tagdef[NOBJ] = {0x81000000u, 0x8100ABCDu, 0x81010000u, (SGN + 0x00FF0000u), 0x01000000u, 0x81000000u, 0x8100FFFFu, 0x00000000u};
/* the flag words: koff from bits 15..14 (0, 1, 2, 3, 0, 1, 2, 1); 5 and 6 have other bits 13..12 */
static const u32 flagdef[NOBJ] = {0x00000000u, 0x00004000u, 0x00008000u, 0x0000C000u, 0xFFFF3FFFu, 0x00007000u, 0x0000B000u, 0x12345678u};
static const u32 hidef[NOBJ] = {SGN, SGN, SGN, 0xA0000000u, 0u, SGN, 0xA0000000u, 0u}; /* the high byte of the stored address */
static const u32 kdef[NOBJ] = {0, 1, 2, 3, 0, 1, 2, 1};

static void put_object(u32 i, u32 tag, u32 flag, u32 hi) {
    wr32(ps1ram, OBJS + i * OBJSZ, tag);
    wr32(ps1ram, OBJS + i * OBJSZ + 0x18, hi | (FLAGS + i * 4));
    wr32(ps1ram, FLAGS + i * 4, flag);
}
static void set_rec(u32 n, s32 obj, u32 h6) {
    wr32(ps1ram, RECS + n * 12 + 8, obj < 0 ? 0u : K(OBJS + (u32)obj * OBJSZ));
    wr16(ps1ram, RECS + n * 12 + 6, h6);
}
/* every choice 3 (nothing), every record object 0 with h6 0x1111 */
static void default_scene(s32 stage, s32 grp, u32 req) {
    u32 i;

    ps1ram[STAGE] = (u8)stage;
    wr16(ps1ram, REQ, req);
    for (i = 0; i < NTAB; i++)
        ps1ram[TABLE + i] = (u8)(i == (u32)stage ? grp : 2);
    for (i = 0; i < 16; i++)
        wr32(ps1ram, KEYS + i * 4, 0x1000u + i * 0x111u);
    for (i = 0; i < NGRP * 0x80; i++)
        wr32(ps1ram, GROUPS + i * 4, 0xFFFFFFFFu);
    for (i = 0; i < NOBJ; i++)
        put_object(i, tagdef[i], flagdef[i], hidef[i]);
    for (i = 0; i < NREC; i++) {
        set_rec(i, 0, 0x1111);
        wr16(ps1ram, RECS + i * 12 + 0, 0x3000u + i); /* halfwords the walk leaves alone */
        wr16(ps1ram, RECS + i * 12 + 2, 0x5000u + i);
        wr16(ps1ram, RECS + i * 12 + 4, 0xA000u + i);
    }
    fx = 0;
}
#define GW(G, B) (GROUPS + ((G) * 0x80u + (B)) * 4u)
static u32 T(u32 i) {
    return tval(0x1000u + i * 0x111u);
}
/* the wanted image: the pre-image (ps1ram now) with the stores the row names */
static void want_begin(void) {
    memcpy(want, ps1ram, PS1_RAM_SIZE);
}
static void want_rec(u32 n, u32 h6, int set, u32 word) {
    wr16(want, RECS + n * 12 + 6, h6);
    if (set)
        wr32(want, RECS + n * 12 + 8, word);
}
/* the wanted calls: the request's call, then the 16 lookups (each sees the first word 1) unless the group is negative */
static void want_log(Log *l, u32 req, int lookups) {
    u32 i;

    l->n = 0;
    if (req != 0) {
        l->e[l->n][0] = L_B5B4;
        l->e[l->n][1] = req;
        l->e[l->n][2] = rd32(ps1ram, RECS + 8);
        l->n++;
    }
    if (lookups)
        for (i = 0; i < 16; i++) {
            l->e[l->n][0] = L_LOOKUP;
            l->e[l->n][1] = 0x1000u + i * 0x111u;
            l->e[l->n][2] = 1;
            l->n++;
        }
}

static unsigned row_fails; /* the rows a flawed model fails */
static int quiet;
/* a literal row: ps1ram holds the scene, `want` the wanted image, `wl` the wanted calls */
static void row(const char *name, const Log *wl) {
    long dm, dc;
    int lm, lc;

    run_both();
    dm = first_diff(mres, want);
    dc = first_diff(ps1ram, want);
    lm = same_log(&log_m, wl);
    lc = same_log(&log_c, wl);
    if (dm >= 0 || !lm)
        row_fails++;
    if (quiet)
        return;
    if (dm >= 0)
        fprintf(stderr, "Stage_idx_apply_choices test: %s: the model differs from the row at 0x%lX\n", name, dm);
    if (dc >= 0)
        fprintf(stderr, "Stage_idx_apply_choices test: %s: the C differs from the row at 0x%lX (0x%02X, wanted 0x%02X)\n", name, dc, ps1ram[dc], want[dc]);
    FT_CHECK(dm < 0);
    FT_CHECK(dc < 0);
    FT_CHECK(lm);
    FT_CHECK(lc);
    FT_CHECK(first_diff(mres, ps1ram) < 0);
}

/* block 0's choices for the records 0..6: 1 (record 0, skipped), 1, 2, 0, 3, 1, 2, the rest 3 */
#define BLOCK0 0xFFFFE725u

static void rows(void) {
    Log wl;

    /* a negative group: nothing, with and without the request (the call still made) */
    default_scene(3, -1, 0);
    want_begin();
    want_log(&wl, 0, 0);
    row("a negative group", &wl);
    default_scene(4, -128, 0x0100);
    want_begin();
    want_log(&wl, 0x0100, 0);
    row("a negative group -128 with the second request byte", &wl);

    /* every record choice 3: only the first word (0 at the end) */
    default_scene(3, 0, 0);
    want_begin();
    wr32(want, RECS + 8, 0);
    want_log(&wl, 0, 1);
    row("the full walk with every choice 3", &wl);

    /* stage 3 (untagged): block 0's choices on objects 1, 2, 0, 0, 5, 6 */
    default_scene(3, 0, 0);
    wr32(ps1ram, GW(0, 0), BLOCK0);
    set_rec(0, 1, 0x1111);
    set_rec(1, 1, 0x1111);
    set_rec(2, 2, 0x2222);
    set_rec(3, 0, 0x3333);
    set_rec(4, 3, 0x4444);
    set_rec(5, 5, 0x5555);
    set_rec(6, 6, 0x6666);
    want_begin();
    want_rec(1, 0x64, 1, T(kdef[1] + 8));
    want_rec(2, 0xC8, 1, T(kdef[2] + 12));
    want_rec(3, 0, 0, 0);
    want_rec(5, 0x64, 1, T(kdef[5] + 8));
    want_rec(6, 0xC8, 1, T(kdef[6] + 12));
    wr32(want, RECS + 8, 0);
    want_log(&wl, 0, 1);
    row("stage 3: choices 1, 2, 0, 3 on untagged objects, record 0 skipped", &wl);

    /* stage 5 (tagged when the tag is 0x8100): objects 0 and 1 tagged, 2 (0x8101), 3 (0x80FF), 4 (0x0100) not; group 1 */
    default_scene(5, 1, 0x0001);
    wr32(ps1ram, GW(1, 0), BLOCK0);
    set_rec(1, 0, 0x1111);
    set_rec(2, 1, 0x2222);
    set_rec(3, 4, 0x3333);
    set_rec(5, 2, 0x5555);
    set_rec(6, 3, 0x6666);
    want_begin();
    want_rec(1, 0x64, 1, T(kdef[0]));
    want_rec(2, 0xC8, 1, T(kdef[1] + 4));
    want_rec(3, 0, 0, 0);
    want_rec(5, 0x64, 1, T(kdef[2] + 8));
    want_rec(6, 0xC8, 1, T(kdef[3] + 12));
    wr32(want, RECS + 8, 0);
    want_log(&wl, 0x0001, 1);
    row("stage 5: tagged and untagged objects, the request's call first", &wl);

    /* stage 5 again: objects 5 (k 1) and 6 (tag 0x8100FFFF, k 2) tagged; object 7 (tag 0, hi byte 0) not; and object 3 (stored address through KSEG1) */
    default_scene(5, 3, 0);
    wr32(ps1ram, GW(3, 0), BLOCK0);
    set_rec(1, 5, 0x1111);
    set_rec(2, 6, 0x2222);
    set_rec(5, 7, 0x5555);
    set_rec(6, 3, 0x6666);
    want_begin();
    want_rec(1, 0x64, 1, T(kdef[5]));
    want_rec(2, 0xC8, 1, T(kdef[6] + 4));
    want_rec(3, 0, 0, 0);
    want_rec(5, 0x64, 1, T(kdef[7] + 8));
    want_rec(6, 0xC8, 1, T(kdef[3] + 12));
    wr32(want, RECS + 8, 0);
    want_log(&wl, 0, 1);
    row("stage 5: the tag's low half does not matter, koff from bits 15..14 only", &wl);

    /* stage 6: record 0x1C7 choice 1, 0x1F8 choice 2 (the near positions); both tagged object 0 */
    default_scene(6, 2, 0);
    wr32(ps1ram, GW(2, 0x1C), 0xFFFF7FFFu);
    wr32(ps1ram, GW(2, 0x1F), 0xFFFEFFFFu);
    want_begin();
    wr16(want, V1, (u32)-0x1200);
    wr16(want, V1 + 2, (u32)-0x300);
    wr16(want, V1 + 4, 0xA00);
    wr16(want, V2, 0x2000);
    wr16(want, V2 + 2, (u32)-0x300);
    wr16(want, V2 + 4, 0xE00);
    want_rec(0x1C7, 0x64, 1, T(0));
    want_rec(0x1F8, 0xC8, 1, T(4));
    wr32(want, RECS + 8, 0);
    want_log(&wl, 0, 1);
    row("stage 6: the answers 1 and 2 give the near positions", &wl);

    /* stage 6: choices 0 and 3 (the far positions) */
    default_scene(6, 2, 0);
    wr32(ps1ram, GW(2, 0x1C), 0xFFFF3FFFu);
    want_begin();
    wr16(want, V1, (u32)-0x11F0);
    wr16(want, V1 + 2, (u32)-0x300);
    wr16(want, V1 + 4, 0xA10);
    wr16(want, V2, 0x2010);
    wr16(want, V2 + 2, (u32)-0x300);
    wr16(want, V2 + 4, 0xE10);
    want_rec(0x1C7, 0, 0, 0);
    wr32(want, RECS + 8, 0);
    want_log(&wl, 0, 1);
    row("stage 6: the answers 0 and 3 give the far positions", &wl);

    /* stage 6, answer 2 for 0x1C7 and 1 for 0x1F8 */
    default_scene(6, 0, 0);
    wr32(ps1ram, GW(0, 0x1C), 0xFFFFBFFFu);
    wr32(ps1ram, GW(0, 0x1F), 0xFFFDFFFFu);
    want_begin();
    wr16(want, V1, (u32)-0x1200);
    wr16(want, V1 + 2, (u32)-0x300);
    wr16(want, V1 + 4, 0xA00);
    wr16(want, V2, 0x2000);
    wr16(want, V2 + 2, (u32)-0x300);
    wr16(want, V2 + 4, 0xE00);
    want_rec(0x1C7, 0xC8, 1, T(4));
    want_rec(0x1F8, 0x64, 1, T(0));
    wr32(want, RECS + 8, 0);
    want_log(&wl, 0, 1);
    row("stage 6: the answers 2 and 1", &wl);

    /* an early stop at record 5: records 1..4 done, the first word stays 1 */
    default_scene(3, 0, 0);
    wr32(ps1ram, GW(0, 0), BLOCK0);
    set_rec(1, 1, 0x1111);
    set_rec(2, 2, 0x2222);
    set_rec(5, -1, 0x5555);
    set_rec(6, 6, 0x6666);
    want_begin();
    want_rec(1, 0x64, 1, T(kdef[1] + 8));
    want_rec(2, 0xC8, 1, T(kdef[2] + 12));
    want_rec(3, 0, 0, 0);
    wr32(want, RECS + 8, 1);
    want_log(&wl, 0, 1);
    row("a null record 5 stops the walk, the first word stays 1", &wl);

    /* a stop at the first record of block 1 */
    default_scene(3, 0, 0);
    wr32(ps1ram, GW(0, 0), BLOCK0);
    wr32(ps1ram, GW(0, 1), 0x00000000u);
    set_rec(16, -1, 0x1111);
    want_begin();
    want_rec(1, 0x64, 1, T(kdef[0] + 8));
    want_rec(2, 0xC8, 1, T(kdef[0] + 12));
    want_rec(3, 0, 0, 0);
    want_rec(5, 0x64, 1, T(kdef[0] + 8));
    want_rec(6, 0xC8, 1, T(kdef[0] + 12));
    wr32(want, RECS + 8, 1);
    want_log(&wl, 0, 1);
    row("a null record 16 stops at block 1's first record", &wl);

    /* the first word 0 before the call: stored as 1 first, the walk runs; the last record 0x7FF choice 1 (object 7, k 1) */
    default_scene(3, 0, 0);
    wr32(ps1ram, RECS + 8, 0);
    wr32(ps1ram, GW(0, 0x7F), 0x7FFFFFFFu);
    set_rec(0x7FF, 7, 0x1111);
    want_begin();
    want_rec(0x7FF, 0x64, 1, T(kdef[7] + 8));
    wr32(want, RECS + 8, 0);
    want_log(&wl, 0, 1);
    row("a null first word before the call, the last record", &wl);

    /* the request's call makes the group negative: the group is read after it */
    default_scene(3, 0, 0x0100);
    wr32(ps1ram, GW(0, 0), BLOCK0);
    want_begin();
    want[TABLE + 3] = 0xFF;
    want_log(&wl, 0x0100, 0);
    fx = 1;
    fxv = 0xFF;
    row("the request's call turns the group negative", &wl);

    /* the request's call turns stage 3 into stage 5: the walk is tagged (group 2 from stage 5's byte) */
    default_scene(3, 0, 0xFFFF);
    wr32(ps1ram, GW(2, 0), BLOCK0);
    set_rec(1, 0, 0x1111);
    want_begin();
    want[STAGE] = 5;
    want_rec(1, 0x64, 1, T(kdef[0]));
    want_rec(2, 0xC8, 1, T(kdef[0] + 4));
    want_rec(3, 0, 0, 0);
    want_rec(5, 0x64, 1, T(kdef[0]));
    want_rec(6, 0xC8, 1, T(kdef[0] + 4));
    wr32(want, RECS + 8, 0);
    want_log(&wl, 0xFFFF, 1);
    fx = 2;
    fxv = 5;
    row("the request's call changes the stage to 5", &wl);
}

static u32 rng_state = 0x3AD14u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}
static u32 rnd(u32 n) {
    return rng() % n;
}
static const u32 tagpool[] = {0x81000000u, 0x8100ABCDu, 0x81010000u, (SGN + 0x00FF0000u), 0x01000000u, 0x8100FFFFu, 0u, 0xFFFFFFFFu};
static const u32 hipool[] = {SGN, SGN, 0xA0000000u, 0u, 0x7F000000u};
static const u32 reqpool[] = {0, 0, 0, 0x0001u, 0x0100u, 0xFFFFu};

static void random_scene(void) {
    s32 stage, grp;
    u32 i, req, nulls;

    switch (rnd(3)) {
    case 0:
        stage = 5;
        break;
    case 1:
        stage = 6;
        break;
    default:
        stage = (s32)rnd(NTAB);
        break;
    }
    grp = rnd(8) == 0 ? -1 - (s32)rnd(100) : (s32)rnd(NGRP);
    req = reqpool[rnd(6)];
    default_scene(stage, grp, req);
    for (i = 0; i < NTAB; i++)
        if (i != (u32)stage)
            ps1ram[TABLE + i] = (u8)(rnd(6) == 0 ? 0xFF : rnd(NGRP));
    for (i = 0; i < 16; i++)
        wr32(ps1ram, KEYS + i * 4, rng());
    for (i = 0; i < NGRP * 0x80; i++)
        wr32(ps1ram, GROUPS + i * 4, rng());
    for (i = 0; i < NOBJ; i++)
        put_object(i, tagpool[rnd(8)], rng(), hipool[rnd(5)]);
    for (i = 0; i < NREC; i++) {
        set_rec(i, (s32)rnd(NOBJ), rng());
        wr32(ps1ram, RECS + i * 12, rng());
        wr16(ps1ram, RECS + i * 12 + 4, rng());
    }
    if (rnd(3) == 0) {
        nulls = 1 + rnd(2);
        for (i = 0; i < nulls; i++)
            set_rec(rnd(5) == 0 ? rnd(32) : rnd(NREC), -1, rng());
    }
    if (req != 0)
        switch (rnd(4)) {
        case 1:
            fx = 1;
            fxv = (u8)(rnd(4) == 0 ? 0xFF : rnd(NGRP));
            cov[C_FX1]++;
            break;
        case 2:
            fx = 2;
            fxv = (u8)(rnd(2) ? 5 : 6);
            cov[C_FX2]++;
            break;
        default:
            break;
        }
}

void functest_Stage_idx_apply_choices(void) {
    static u8 old_ram[PS1_RAM_SIZE];
    u32 i;
    int f;
    char name[48];

    memcpy(old_ram, ps1ram, PS1_RAM_SIZE); /* the RAM as the other tests left it, put back at the end */
    FT_CHECK((u8 *)D_8015C008 == ps1ram + RECS + 8);

    rows();

    /* the full-RAM comparison sees a stray byte */
    default_scene(3, 0, 0);
    memcpy(want, ps1ram, PS1_RAM_SIZE);
    ps1ram[OBJS + 0x7] ^= 0x5A;
    FT_CHECK(first_diff(ps1ram, want) == (long)(OBJS + 0x7));

    /* each flawed model fails a row */
    quiet = 1;
    for (f = 1; f <= 5; f++) {
        flaw = f;
        row_fails = 0;
        rows();
        if (row_fails == 0)
            fprintf(stderr, "Stage_idx_apply_choices test: the flawed model %d passes every row\n", f);
        FT_CHECK(row_fails > 0);
    }
    flaw = 0;
    quiet = 0;
    memset(cov, 0, sizeof(cov));

    for (i = 0; i < 500; i++) {
        random_scene();
        snprintf(name, sizeof(name), "random scene %u", i);
        agree(name);
    }
    for (i = 0; i < NCOV; i++) {
        if (cov[i] < 40)
            fprintf(stderr, "Stage_idx_apply_choices test: path %s reached %u times\n", cov_name[i], cov[i]);
        FT_CHECK(cov[i] >= 40);
    }
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
}
