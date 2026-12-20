/* DATA-OK: test fixtures, not game data. The hex literals are stage ids, record offsets and call arguments derived by hand from the asm. */
/* Equivalence test of the MATCHING (formerly FUNCTIONAL) `St19_setup_stage_entry` of the st19 overlay (src/ovl/st19/text_801141F4.c; the C symbol of the PC build is st19__St19_setup_stage_entry): the per-stage-id
 * dispatch that starts a sound slot and/or a sub-record setup.
 * The asm (St19_setup_stage_entry.s of the matching build's split, 0x164 bytes) writes no memory. It compares the word D_800C4C58 (a whole signed word) with the stage ids below and calls,
 * with rec = the argument and sub = rec + 0x4E0 (both passed as pointers):
 *   0xBA:  Actor_anim_select_yaw_pose(rec, 2, 0); Stg_select_halfword_script_pair(rec, sub, 4)     0xEB:  Stg_select_halfword_script_pair(rec, sub, 5)
 *   0x104: Actor_anim_select_yaw_pose(rec, 3, 0); Stg_select_halfword_script_pair(rec, sub, 6)     0x17C: Stg_select_halfword_script_pair(rec, sub, 7)
 *   0x1F4: Actor_anim_select_yaw_pose(rec, 4, 0)                                 0x168 and 0x214: Stg_select_halfword_script_pair(rec, sub, 8)
 *   0x258: Actor_anim_select_yaw_pose(rec, 5, 0)                                 any other id: no call.
 *
 * Expectations. (1) `model()`: the table above on an image of ps1ram, the two callees as **recording doubles** (wraps.h: the generic hook `ft_gen_hook`; a test double of pc_functest
 * only; Stg_select_halfword_script_pair is C in the same translation unit, so its double needs FUNCTEST_OVL_DOUBLES): one log record per call (pointer arguments as RAM offsets), the doubles change
 * nothing. The C's call log, the whole of ps1ram and the scratchpad must equal the model's (no memory is written).
 * (2) By construction (independent of the model, every case): an id outside the eight gives no call; an id inside gives one or two calls, the first with the record as its first argument.
 * Model-only controls (each must differ from the asm model on at least three cases): per id the match moved to id + 1, the Stg_select_halfword_script_pair call dropped or its index + 1, the
 * Actor_anim_select_yaw_pose call dropped or its slot + 1; the two calls swapped for 0xBA and 0x104; only the low 16 bits of the id compared; sub = rec + 0x4E4 or rec; the third argument of
 * Actor_anim_select_yaw_pose 1; the record argument of either call moved by 4. */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "ovl/stgrec.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void st19__St19_setup_stage_entry(StgRec *arg0);

#define REC 0x001F0000u /* the record */
#define SUB (REC + 0x4E0u)
#define ID 0x000C4C58u /* D_800C4C58 as a RAM offset */
#define NFLAW 36
#define MAXCALL 4
#define NROW 8

typedef struct {
    int kind;
    long long v[3];
} Call;
typedef struct {
    int n;
    Call c[MAXCALL];
} Log;
typedef struct {
    u32 id;
    int slot; /* Actor_anim_select_yaw_pose's second argument, 0 = no call */
    int idx;  /* Stg_select_halfword_script_pair's third argument, 0 = no call */
} Row;

/* PS1-layout: the stage ids of the asm's compare tree */
static const Row rows[NROW] = {
    {0xBA, 2, 4}, {0xEB, 0, 5}, {0x104, 3, 6}, {0x17C, 0, 7}, {0x1F4, 4, 0}, {0x168, 0, 8}, {0x214, 0, 8}, {0x258, 5, 0},
};

static Log mlog, clog;
static u8 pat_ram[PS1_RAM_SIZE], keep_ram[PS1_RAM_SIZE], img[PS1_RAM_SIZE], alt[PS1_RAM_SIZE];
static u8 keep_scr[PS1_SCRATCH_SIZE];

static u32 rd32(const u8 *p) { u32 w; memcpy(&w, p, 4); return w; }
static void wr32(u8 *p, u32 v) { memcpy(p, &v, 4); }

static u32 hoff(const void *p) {
    const u8 *b = (const u8 *)p;

    if (b == NULL)
        return 0;
    return (b >= ps1ram && b < ps1ram + PS1_RAM_SIZE) ? (u32)(b - ps1ram) : 0xFFFFFFFFu;
}

static void log_call(Log *l, int kind, long long a, long long b, long long c) {
    if (l->n < MAXCALL) {
        Call *r = &l->c[l->n];

        memset(r, 0, sizeof *r);
        r->kind = kind;
        r->v[0] = a;
        r->v[1] = b;
        r->v[2] = c;
    }
    l->n++;
}

/* the C's callees: pointer arguments become RAM offsets */
static long long gen(int kind, long long a, long long b, long long c) {
    if (kind == FTG_22A8)
        log_call(&clog, kind, hoff((const void *)(intptr_t)a), b, c);
    else if (kind == FTG_ST19_4FC4)
        log_call(&clog, kind, hoff((const void *)(intptr_t)a), hoff((const void *)(intptr_t)b), c);
    else
        log_call(&clog, -kind, a, b, c);
    return 0;
}

/* the asm on the image `im`; flaw 0 is the asm, 1.. the model-only controls */
static void model(u8 *im, Log *l, unsigned flaw) {
    u32 id = rd32(im + ID);
    unsigned i, k22 = 0, kfc = 0;

    for (i = 0; i < NROW; i++) {
        u32 want = rows[i].id + (flaw == 1 + i ? 1u : 0u);
        int slot = rows[i].slot, idx = rows[i].idx;
        int hit = (flaw == 9 ? (id & 0xFFFFu) : id) == want;
        int first_fc = (flaw == 30 && i == 0) || (flaw == 31 && i == 2);

        if (slot != 0) {
            k22++;
            if (flaw == 21 + k22)
                slot = 0;
            if (flaw == 25 + k22)
                slot++;
        }
        if (idx != 0) {
            kfc++;
            if (flaw == 9 + kfc)
                idx = 0;
            if (flaw == 15 + kfc)
                idx++;
        }
        if (!hit)
            continue;
        if (first_fc && idx != 0)
            log_call(l, FTG_ST19_4FC4, REC, SUB, idx);
        if (slot != 0)
            log_call(l, FTG_22A8, flaw == 36 ? REC + 4 : REC, slot, flaw == 34 ? 1 : 0);
        if (!first_fc && idx != 0)
            log_call(l, FTG_ST19_4FC4, flaw == 35 ? REC + 4 : REC, flaw == 32 ? SUB + 4 : flaw == 33 ? REC : SUB, idx);
        break;
    }
}

static int run_case(const char *what, u32 seed, u32 id, unsigned seen[NFLAW + 1]) {
    int ok = 1;
    unsigned f, j;
    u32 k;
    int isrow = 0;

    memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
    for (k = 0; k < 0x600; k++)
        ps1ram[REC + k] = (u8)((k * 29u + seed) >> 2);
    wr32(ps1ram + ID, id);
    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);

    memcpy(img, keep_ram, PS1_RAM_SIZE);
    mlog.n = 0;
    model(img, &mlog, 0);

    clog.n = 0;
    ft_gen_hook = gen;
    st19__St19_setup_stage_entry((StgRec *)(ps1ram + REC));
    ft_gen_hook = NULL;

    if (clog.n != mlog.n || memcmp(clog.c, mlog.c, sizeof(Call) * (size_t)(mlog.n < MAXCALL ? mlog.n : MAXCALL)) != 0) {
        fprintf(stderr, "st19 St19_setup_stage_entry (%s): the call log differs (%d calls, model %d)\n", what, clog.n, mlog.n);
        ok = 0;
    }
    if (memcmp(ps1ram, img, PS1_RAM_SIZE) != 0) {
        fprintf(stderr, "st19 St19_setup_stage_entry (%s): a store to RAM\n", what);
        ok = 0;
    }
    if (memcmp(keep_scr, g_scratch, PS1_SCRATCH_SIZE) != 0) {
        fprintf(stderr, "st19 St19_setup_stage_entry (%s): a scratchpad store\n", what);
        ok = 0;
    }
    /* by construction: an id outside the eight gives no call, an id inside one or two */
    for (j = 0; j < NROW; j++)
        if (rows[j].id == id)
            isrow = 1;
    if (!isrow && clog.n != 0) {
        fprintf(stderr, "st19 St19_setup_stage_entry (%s): by construction: id 0x%X gave %d calls\n", what, id, clog.n);
        ok = 0;
    }
    if (isrow && (clog.n < 1 || clog.n > 2 || (clog.c[0].kind != FTG_22A8 && clog.c[0].kind != FTG_ST19_4FC4) || clog.c[0].v[0] != (long long)REC)) {
        fprintf(stderr, "st19 St19_setup_stage_entry (%s): by construction: id 0x%X gave %d calls\n", what, id, clog.n);
        ok = 0;
    }

    if (seen)
        for (f = 1; f <= NFLAW; f++) {
            Log al;

            al.n = 0;
            memcpy(alt, keep_ram, PS1_RAM_SIZE);
            model(alt, &al, f);
            if (al.n != mlog.n || memcmp(al.c, mlog.c, sizeof(Call) * (size_t)(mlog.n < MAXCALL ? mlog.n : MAXCALL)) != 0)
                seen[f]++;
        }
    return ok;
}

static u32 rnd_next(u32 *s) {
    *s = *s * 1664525u + 1013904223u;
    return *s >> 8;
}

void functest_st19_St19_setup_stage_entry(void) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    u8 old_scr[PS1_SCRATCH_SIZE];
    unsigned i, j, f, seen[NFLAW + 1] = {0};
    u32 k, s = 0x2B6D19F3u;

    FT_CHECK(old_ram != NULL);
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(old_scr, g_scratch, PS1_SCRATCH_SIZE);
    for (k = 0; k < PS1_RAM_SIZE; k++)
        pat_ram[k] = (u8)((k * 131u + 7u) >> 3);
    /* literal rows: each id, its neighbours and the high-bit variants, three seeds each */
    for (i = 0; i < NROW; i++) {
        static const u32 delta[] = {0, 1u, 0xFFFFFFFFu, 2u, 0x10000000u, 1u << 31};

        for (j = 0; j < sizeof delta / sizeof delta[0]; j++)
            for (k = 0; k < 3; k++) {
                char name[48];

                snprintf(name, sizeof name, "id 0x%X +0x%X seed %u", rows[i].id, delta[j], k);
                FT_CHECK(run_case(name, 0x40u + k * 7u + i, rows[i].id + delta[j], seen));
            }
    }
    {
        static const u32 other[] = {0, 1, 0xFF, 0x300, 0xFFFFFFFFu, 0x7FFFFFFFu};

        for (j = 0; j < sizeof other / sizeof other[0]; j++)
            for (k = 0; k < 3; k++) {
                char name[32];

                snprintf(name, sizeof name, "other 0x%X seed %u", other[j], k);
                FT_CHECK(run_case(name, 0x90u + k, other[j], seen));
            }
    }
    for (i = 0; i < 800; i++) {
        char name[32];
        u32 id = rnd_next(&s);

        if ((id & 1u) != 0)
            id = rows[(id >> 1) & 7u].id; /* a real id half of the time */
        snprintf(name, sizeof name, "random %u", i);
        FT_CHECK(run_case(name, rnd_next(&s), id, seen));
    }
    for (f = 1; f <= NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "st19 St19_setup_stage_entry: the model-only control %u differs from the asm on %u cases\n", f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, old_scr, PS1_SCRATCH_SIZE);
    free(old_ram);
}
