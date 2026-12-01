/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, call results and seeds read by hand from the C and the asm. */
/* Focused test of the st18 emitter's two states (src/ovl/st18/text.c, MATCHING; the C symbols of the PC build are st18__St18_begin_type_0E_emission and
 * st18__St18_emit_type_0E_child_every_5_ticks), the form changes of m7-stgsingle22 r1 (b8d0877006, e206c03cda: the u32 zero test of the byte countdown; review
 * m7-stgsingle22 r1 P3 #3):
 *   - St18_begin_type_0E_emission (St18_type_0E_object_states[0]): f0D (+0x0D) = 5, f08 (+0x08) += 1 (a byte, so 0xFF wraps to 0);
 *   - St18_emit_type_0E_child_every_5_ticks (St18_type_0E_object_states[1]): f0D -= 1 as a byte; while it is nonzero nothing else happens (0 wraps to 0xFF, still counting). When it
 *     reaches 0: Pool_take_class80_object() allocates; a child gets f00 = 1, f02 = 0x0E, f0C = 1, f28 = the emitter's address, f03 = the emitter's f03
 *     (the variant), mask 0x20 in f06, the halfword +0x3E = rand() & 0xFFF, f40 = (s16 at the emitter's +0x28) << 16 and f30 = (the
 *     emitter's +0x1E halfword) << 16: the asm loads it signed (`lh` at 0x80100670) and then shifts it (`sll 16`), so only its low 16 bits
 *     survive and its sign never shows; with or without a child, f0D = 5 (the reload).
 * The allocator and rand are recording doubles (wraps.h: `ft_hook_debris` for Pool_take_class80_object, the generic hook for psyq_rand). Each case seeds
 * the emitter and the child record at random and checks the call log and the 8 KiB area (AREA bytes from EMIT: the emitter, the child and
 * the bytes around them) against the model written out here.
 * Controls (wrong models that must fail): no reload on a failed allocation, f30 from the other halfword of f1C (+0x1C), f03 not copied, the countdown
 * expiring at 0xFF instead of 0 and the f08 step done as a halfword. */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "runtime.h"
#include "ovl/stgrec.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void st18__St18_begin_type_0E_emission(StgRec *emitter);
void st18__St18_emit_type_0E_child_every_5_ticks(StgRec *emitter);

#define EMIT 0x001F0000u
#define CHILD 0x001F1000u
#define AREA 0x2000u /* both records and the bytes around them */
#define NCASE 4000
#define NCTL 5

static u8 pat[AREA], model[AREA];
static int allocate, ev_n, ev_bad;
static int ev_kind[4];
static s32 rand_ret;

/* PS1-layout: a little-endian halfword at p[0..1] of the ps1ram image */
static u32 rd16(const u8 *p) {
    return (u32)p[0] | (u32)p[1] << 8; /* PS1-layout */
}

/* PS1-layout: a little-endian word at p[0..3] of the ps1ram image */
static void wr32(u8 *p, u32 v) {
    p[0] = (u8)v; /* PS1-layout */
    p[1] = (u8)(v >> 8); /* PS1-layout */
    p[2] = (u8)(v >> 16); /* PS1-layout */
    p[3] = (u8)(v >> 24); /* PS1-layout */
}

static long long hook(int kind, long long a, long long b, long long c) {
    (void)a;
    (void)b;
    (void)c;
    if (ev_n < 4)
        ev_kind[ev_n] = kind;
    ev_n++;
    if (kind == FTG_31618)
        return allocate ? (long long)(intptr_t)(ps1ram + CHILD) : 0;
    if (kind == FTG_RAND)
        return rand_ret;
    ev_bad++;
    return 0;
}

/* the model of St18_emit_type_0E_child_every_5_ticks on a copy of the area (offset 0 = EMIT); ctl 0 is the function, 1..NCTL wrong models */
static int model_emit(u8 *m, unsigned ctl) {
    /* PS1-layout: the StgRec offsets +0x00, +0x02, +0x03, +0x06, +0x0C, +0x0D, +0x1C, +0x1E, +0x28, +0x30, +0x3E, +0x40 of the emitter
     * (e) and the child (ch), as the C and the asm address them */
    u8 *e = m, *ch = m + (CHILD - EMIT);
    u8 cd = (u8)(e[0x0D] - 1);
    int expire = ctl == 4 ? cd == 0xFF : cd == 0;

    e[0x0D] = cd; /* PS1-layout */
    if (!expire)
        return 0;
    if (allocate) {
        u32 hi = rd16(e + (ctl == 2 ? 0x1C : 0x1E));
        u32 f40;

        ch[0x00] = 1; /* PS1-layout */
        ch[0x02] = 0x0E; /* PS1-layout */
        ch[0x0C] = 1; /* PS1-layout */
        wr32(ch + 0x28, PS1_KSEG0_BASE | EMIT); /* PS1-layout */
        if (ctl != 3)
            ch[0x03] = e[0x03]; /* PS1-layout */
        ch[0x06] |= 0x20; /* PS1-layout */
        ch[0x3E] = (u8)(rand_ret & 0xFF); /* PS1-layout */
        ch[0x3F] = (u8)((rand_ret >> 8) & 0x0F); /* PS1-layout */
        f40 = (u32)(s32)(s16)rd16(e + 0x28) << 16; /* PS1-layout */
        wr32(ch + 0x40, f40); /* PS1-layout */
        wr32(ch + 0x30, hi << 16); /* PS1-layout */
    }
    if (ctl != 1 || allocate)
        e[0x0D] = 5; /* PS1-layout */
    return allocate ? 2 : 1;
}

static int run_emit(unsigned i, unsigned fails[NCTL + 1], unsigned *nexp) {
    int ok = 1, calls;
    unsigned ctl;

    memcpy(model, pat, AREA);
    calls = model_emit(model, 0);
    if (calls)
        (*nexp)++;
    memcpy(ps1ram + EMIT, pat, AREA);
    ev_n = ev_bad = 0;
    ft_hook_debris = hook;
    ft_gen_hook = hook;
    st18__St18_emit_type_0E_child_every_5_ticks((StgRec *)(ps1ram + EMIT));
    ft_gen_hook = NULL;
    ft_hook_debris = NULL;
    if (ev_bad != 0 || ev_n != calls || (calls >= 1 && ev_kind[0] != FTG_31618) || (calls == 2 && ev_kind[1] != FTG_RAND)) {
        fprintf(stderr, "st18 St18_emit_type_0E_child_every_5_ticks(case %u, f0D %02X, alloc %d): call log differs: expected %d calls, got %d\n", i, pat[0x0D], allocate,
                calls, ev_n);
        ok = 0;
    }
    if (memcmp(model, ps1ram + EMIT, AREA) != 0) {
        u32 k;

        for (k = 0; k < AREA; k++)
            if (model[k] != ps1ram[EMIT + k]) {
                fprintf(stderr, "st18 St18_emit_type_0E_child_every_5_ticks(case %u, f0D %02X, alloc %d): first difference at +%X: got %02X, expected %02X\n", i, pat[0x0D],
                        allocate, k, ps1ram[EMIT + k], model[k]);
                break;
            }
        ok = 0;
    }
    for (ctl = 1; ctl <= 4; ctl++) {
        static u8 alt[AREA];

        memcpy(alt, pat, AREA);
        model_emit(alt, ctl);
        if (memcmp(alt, ps1ram + EMIT, AREA) != 0)
            fails[ctl]++;
    }
    return ok;
}

void functest_st18_St18_emit_type_0E_child_every_5_ticks(void) {
    u8 *old = malloc(AREA);
    unsigned i, ctl, nexp = 0, nfail_alloc = 0, nlane = 0, nvar = 0, nwrap = 0, nedge = 0, fails[NCTL + 1] = {0};
    u32 k, s = 0x2545F491u;

    FT_CHECK(old != NULL);
    if (old == NULL)
        return; /* no scratch copy: the failed check above stands, and nothing is copied */
    memcpy(old, ps1ram + EMIT, AREA);
#define NEXT() (s = s * 1664525u + 1013904223u, s >> 8)
    /* St18_begin_type_0E_emission: every f08 byte, the record around it random */
    for (i = 0; i < 0x200; i++) {
        for (k = 0; k < AREA; k++)
            pat[k] = (u8)NEXT();
        pat[0x08] = (u8)i;
        memcpy(model, pat, AREA);
        model[0x0D] = 5;
        model[0x08] = (u8)(i + 1);
        memcpy(ps1ram + EMIT, pat, AREA);
        ev_n = ev_bad = 0;
        ft_hook_debris = hook;
        ft_gen_hook = hook;
        st18__St18_begin_type_0E_emission((StgRec *)(ps1ram + EMIT));
        ft_gen_hook = NULL;
        ft_hook_debris = NULL;
        FT_CHECK(ev_n == 0);
        if (memcmp(model, ps1ram + EMIT, AREA) != 0) {
            fprintf(stderr, "st18 St18_begin_type_0E_emission(f08 %02X): the record differs from the model\n", i & 0xFF);
            FT_CHECK(0);
        }
        /* control 5: the step as a halfword carries into +0x09 on 0xFF */
        if ((i & 0xFF) == 0xFF) {
            nwrap++;
            if (ps1ram[EMIT + 0x09] != (u8)(pat[0x09] + 1))
                fails[5]++;
        }
    }
    /* St18_emit_type_0E_child_every_5_ticks: every countdown byte, both allocator results, random variants, rand values and halfwords */
    for (i = 0; i < NCASE; i++) {
        for (k = 0; k < AREA; k++)
            pat[k] = (u8)NEXT();
        pat[0x0D] = (u8)(i < 0x200 ? i : (NEXT() % 3u == 0 ? 1 : NEXT()));
        allocate = (int)((i >> 8) & 1) ^ (int)(NEXT() & 1);
        rand_ret = (s32)NEXT();
        rand_ret |= (s32)(NEXT() << 24);
        if (rd16(pat + 0x1C) == rd16(pat + 0x1E))
            pat[0x1C] ^= 0xA5; /* the two halfwords of f1C differ, so the wrong-lane control shows */
        if (pat[0x03] == pat[CHILD - EMIT + 0x03])
            pat[0x03] ^= 0x5A;
        if (pat[0x0D] <= 1)
            nedge++; /* the cases where the 0xFF control differs */
        if (pat[0x0D] == 1) {
            if (!allocate)
                nfail_alloc++;
            else {
                nlane++;
                nvar++;
            }
        }
        FT_CHECK(run_emit(i, fails, &nexp));
    }
#undef NEXT
    FT_CHECK(nexp > 200 && nfail_alloc > 50 && nlane > 50 && nvar > 100 && nwrap == 2);
    if (fails[1] < nfail_alloc || fails[2] < nlane || fails[3] < nvar || fails[4] < nedge || fails[5] < nwrap) {
        for (ctl = 1; ctl <= NCTL; ctl++)
            fprintf(stderr, "st18 St18_emit_type_0E_child_every_5_ticks: control %u failed %u times\n", ctl, fails[ctl]);
        FT_CHECK(0);
    }
    memcpy(ps1ram + EMIT, old, AREA);
    free(old);
}
