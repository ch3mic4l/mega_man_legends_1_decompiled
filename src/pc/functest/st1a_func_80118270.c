/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets and values derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `func_80118270(rec, owner)` of the st1a overlay (src/ovl/st1a/text_80117BCC.c; the C symbol of the PC build is st1a__func_80118270): a handler of
 * the StgFnSub table D_80132C18. In the order of the asm: func_80117AB4(rec); func_80117910(owner, 4); func_80117930(owner, 7); func_800322A8(rec, 0x16, 0); the byte at 8 of the
 * record + 1 (loaded after the last call). func_80117AB4, func_80117910 and func_80117930 are C and run for real (func_80117AB4 -> func_8002F9C4 on a seeded class table); func_800322A8 is a
 * **recording double** (wraps.h: the generic hook `ft_gen_hook`, a test double of pc_functest only): one log record per call (arguments as RAM offsets, a snapshot of the record and of
 * the owner at the call), the double changes nothing.
 *
 * Expectations: `model()` is the asm written out by hand around those callees; the call log and the whole of ps1ram must equal the C's afterwards. The cases walk f08 over its edges (0, 1,
 * 0x7F, 0x80, 0xFE, 0xFF: the byte wraps). Model-only controls (each must differ on at least three cases): no increment, +2, the first call dropped, the owner call with 5 instead of 4, the
 * second owner call with 6, the owners swapped, the record call with 0x15, its third argument 1, the increment before the recording call (visible in its snapshot). */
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

void st1a__func_80118270(void *rec, void *owner);
void st1a__func_80117AB4(StgRec *arg0);
void st1a__func_80117910(StgRec *arg0, s32 arg1);
void st1a__func_80117930(void *arg0, s32 arg1);

#define ENT 0x0016C000u /* ENTRY_TABLE_STAGE: a count, then 16-byte entries */
#define REC 0x001F0000u /* the record */
#define OWN 0x001F2000u /* the owner (sub-record) */
#define T1 0x00132B2Cu  /* D_80132B2C: the word func_80117910 stores, by index */
#define T2 0x00132BACu  /* D_80132BAC: the word func_80117930 stores, by index */
#define SZ_R 0x400u
#define NFLAW 9
#define MAXCALL 4
#define NCASE 120

typedef struct {
    int kind;
    long long v[3];
    u8 rec[SZ_R];
    u8 own[0x40];
} Call;
typedef struct {
    int n;
    Call c[MAXCALL];
} Log;

static Log mlog, clog;
static u8 keep_ram[PS1_RAM_SIZE], img[PS1_RAM_SIZE], alt[PS1_RAM_SIZE];
static u8 keep_scr[PS1_SCRATCH_SIZE];

static void wr32(u8 *p, u32 v) {
    memcpy(p, &v, 4);
}

static u32 hoff(const void *p) {
    const u8 *b = (const u8 *)p;

    if (b == NULL)
        return 0;
    return (b >= ps1ram && b < ps1ram + PS1_RAM_SIZE) ? (u32)(b - ps1ram) : 0xFFFFFFFFu;
}

static void log_call(Log *l, const u8 *ram, int kind, long long a, long long b, long long c) {
    if (l->n < MAXCALL) {
        Call *r = &l->c[l->n];

        memset(r, 0, sizeof *r);
        r->kind = kind;
        r->v[0] = a;
        r->v[1] = b;
        r->v[2] = c;
        if (kind == FTG_22A8) { /* func_8002F9C4 runs after the first store of func_80117AB4: its record is not snapshotted */
            memcpy(r->rec, ram + REC, SZ_R);
            memcpy(r->own, ram + OWN, sizeof r->own);
        }
    }
    l->n++;
}

/* the C's callee: the pointer argument becomes a RAM offset */
static long long gen(int kind, long long a, long long b, long long c) {
    if (kind == FTG_22A8 || kind == FTG_F9C4)
        log_call(&clog, ps1ram, kind, hoff((const void *)(intptr_t)a), b, c);
    else
        log_call(&clog, ps1ram, -kind, a, b, c);
    return 0;
}

/* the asm on the image `im`; flaw 0 is the asm, 1.. the model-only controls */
static void model(u8 *im, Log *l, int flaw) {
    StgRec *rec = (StgRec *)(im + REC);
    void *own = im + OWN;
    u8 *r = im + REC;

    if (flaw != 3) {
        log_call(l, im, FTG_F9C4, REC, 0, 0); /* the class lookup of func_80117AB4 */
        st1a__func_80117AB4(rec);
    }
    if (flaw == 6) {
        st1a__func_80117910(rec, 4);
        st1a__func_80117930(rec, 7);
    } else {
        st1a__func_80117910(own, flaw == 4 ? 5 : 4);
        st1a__func_80117930(own, flaw == 5 ? 6 : 7);
    }
    /* PS1-layout: byte 8 of the record */
    if (flaw == 9)
        r[8] = (u8)(r[8] + 1);
    log_call(l, im, FTG_22A8, REC, flaw == 7 ? 0x15 : 0x16, flaw == 8 ? 1 : 0);
    if (flaw != 9)
        r[8] = (u8)(r[8] + (flaw == 1 ? 0 : flaw == 2 ? 2 : 1));
}

void functest_st1a_func_80118270(void) {
    static const u8 f08s[] = {0, 1, 0x7F, 0x80, 0xFE, 0xFF};
    u8 *saved = malloc(PS1_RAM_SIZE);
    u8 saved_scr[PS1_SCRATCH_SIZE];
    u32 s = 0x118270u;
    int seen[NFLAW + 1] = {0};
    int c, f, k;

    FT_CHECK(saved != NULL);
    if (saved == NULL)
        return;
    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    memcpy(saved_scr, g_scratch, PS1_SCRATCH_SIZE);

    for (c = 0; c < NCASE; c++) {
        memcpy(ps1ram, saved, PS1_RAM_SIZE);
        memcpy(g_scratch, saved_scr, PS1_SCRATCH_SIZE);
        for (k = 0; k < (int)SZ_R; k += 4) { /* noise over the record */
            s = s * 1664525u + 1013904223u;
            wr32(ps1ram + REC + k, s);
        }
        for (k = 0; k < 0x40; k += 4) { /* and over the owner */
            s = s * 1664525u + 1013904223u;
            wr32(ps1ram + OWN + k, s);
        }
        ps1ram[REC + 8] = f08s[(u32)c % 6u];
        /* func_8002F9C4's lookup must hit (a miss returns the trap address): class 0 (rec byte 1 = 1), key 0x33, one entry of an inert class */
        ps1ram[REC + 1] = 1;
        ps1ram[REC + 2] = 0x33;
        wr32(ps1ram + ENT, 1u);
        memset(ps1ram + ENT + 4, 0, 16);
        ps1ram[ENT + 4 + 1] = 0x33;
        for (k = 0; k < 16; k++) { /* distinct words, so that a wrong index shows */
            s = s * 1664525u + 1013904223u;
            wr32(ps1ram + T1 + 4 * k, s | 1u);
            wr32(ps1ram + T2 + 4 * k, ~s);
        }
        memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
        memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE);
        memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);

        memcpy(img, keep_ram, PS1_RAM_SIZE);
        mlog.n = 0;
        model(img, &mlog, 0);

        clog.n = 0;
        ft_gen_hook = gen;
        st1a__func_80118270(ps1ram + REC, ps1ram + OWN);
        ft_gen_hook = NULL;

        FT_CHECK(clog.n == mlog.n);
        FT_CHECK(memcmp(clog.c, mlog.c, sizeof(Call) * (size_t)(mlog.n < MAXCALL ? mlog.n : MAXCALL)) == 0);
        FT_CHECK(memcmp(ps1ram, img, PS1_RAM_SIZE) == 0);
        FT_CHECK(memcmp(keep_scr, g_scratch, PS1_SCRATCH_SIZE) == 0);

        for (f = 1; f <= NFLAW; f++) {
            Log al;

            al.n = 0;
            memcpy(alt, keep_ram, PS1_RAM_SIZE);
            model(alt, &al, f);
            if (memcmp(alt, img, PS1_RAM_SIZE) != 0 || al.n != mlog.n || memcmp(al.c, mlog.c, sizeof(Call) * (size_t)(mlog.n < MAXCALL ? mlog.n : MAXCALL)) != 0)
                seen[f]++;
        }
    }
    for (f = 1; f <= NFLAW; f++)
        FT_CHECK(seen[f] >= 3);
    memcpy(ps1ram, saved, PS1_RAM_SIZE);
    memcpy(g_scratch, saved_scr, PS1_SCRATCH_SIZE);
    free(saved);
}
