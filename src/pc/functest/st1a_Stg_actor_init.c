/* DATA-OK: test fixtures, not game data. The hex literals are record offsets and values derived by hand from the asm. */
/* Equivalence test of the MATCHING `Stg_actor_init` (FUNCTIONAL until m7-trynow1) of the st1a overlay (src/ovl/st1a/text_8010C530.c; the C symbol of the PC build is st1a__Stg_actor_init; the same asm is st09's Stg_actor_init and
 * st14's Stg_actor_init, which differ only in the address stored at +0x78): the set-up of an actor record. The asm (Stg_actor_init.s of the matching build's split, 300 bytes), in order, s0 = the record:
 *   - v1 = lbu 0(s0); halfwords 0x158, 0x15A, 0x15C = 0x200, 0x15E = 0x4210; halfwords 0x54, 0x58, 0x48, 0x46, 0x44, 0x50, 0x4E, 0x4C = 0; byte 0 = v1 | 2 (stored in the delay slot of the jal);
 *   - Table_lookup_entry_stage(rec, 0); Chase_init(rec + 0x348, 4, -0x60); word 0x78 = 0x80131E50 (St1a_actor_ground_probe_vector);
 *   - v0 = type[8] where type = the word at (D_80098844 + 4 * lbu 2(s0)) taken as an address, D_80098844 being the address of the pointer table; byte 0x74 = 0; D_80098844 is read again;
 *     halfwords 0xB0 and 0x6E = v0 << 4; lbu 2(s0) is read again; halfword 0xB2 = 0; words 0x358, 0x35C, 0x368, 0x36C = 0; the type record is looked up again (with the pointer loaded before the
 *     stores to 0xB0) and its byte +0xB is read (after the clears); halfwords 0x37C = 0x100, 0x37E = 0x40; word 0x378 = byte | 0x01000000 (stored in the delay slot of the next jal);
 *   - Actor_anim_select_yaw_pose(rec, 0, 0); bytes 8 = 1, 9 = 0xA = 0xB = 0.
 *
 * Expectations. (1) `model()`: the asm above in its order on an image of ps1ram, the three callees as **recording doubles** (wraps.h: the generic hook `ft_gen_hook`; test doubles of pc_functest only):
 * one log record per call (callee, arguments as RAM offsets, a snapshot of the record at the call), the doubles change nothing. The C's call log and the whole of ps1ram must equal the model's.
 * (2) By construction (independent of the model): the stores as numbers on a record of known contents. Placements: the type record apart, and inside the record where a store of the function lands on
 * it before it is read (+0x34D: its byte +0xB is the word cleared at +0x358; +0x374: its byte +0xB is halfword 0x37E, written after the read; +0x66: its byte +8 is the halfword 0x6E, written after the
 * read), which makes the order of reads and stores visible. Model-only controls (each must differ from the asm model on at least three cases): the shift 3, the +0xB byte read before the clears, no
 * 0x01000000, the two calls swapped, byte 0 or-ed with 1, +0xA not cleared, +0xB2 not cleared, a different +0x78, +0x368 not cleared, the first byte stored after Table_lookup_entry_stage (visible in its snapshot),
 * 0x15C = 0x20, 0x15E = 0x4211, +0x74 not cleared, the word +0x378 stored after Actor_anim_select_yaw_pose (visible in its snapshot). */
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

void st1a__Stg_actor_init(StgRec *r);

#define TAB1 0x00098844u /* D_80098844: the address of the pointer table */
#define PT 0x001A0000u   /* the pointer table */
#define REC 0x001F0000u  /* the record */
#define SZ_R 0x400u
#define TYPE_APART 0x001F4000u
#define NFLAW 14
#define MAXCALL 8

typedef struct {
    int kind;
    long long v[3];
    u8 rec[SZ_R];
} Call;
typedef struct {
    int n;
    Call c[MAXCALL];
} Log;

static Log mlog, clog;
static Log *curlog;
static u8 pat_ram[PS1_RAM_SIZE], keep_ram[PS1_RAM_SIZE], img[PS1_RAM_SIZE], alt[PS1_RAM_SIZE];
static u8 keep_scr[PS1_SCRATCH_SIZE];

static u32 rd32(const u8 *p) { u32 v; memcpy(&v, p, 4); return v; }
static void wr32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static void wr16(u8 *p, u32 v) { u16 h = (u16)v; memcpy(p, &h, 2); }
static u32 rd16(const u8 *p) { u16 h; memcpy(&h, p, 2); return h; }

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
        memcpy(r->rec, ram + REC, SZ_R);
    }
    l->n++;
}

/* the C's callees: ptr arguments become RAM offsets, the others stay */
static long long gen(int kind, long long a, long long b, long long c) {
    if (kind == FTG_6478)
        log_call(curlog, ps1ram, kind, hoff((const void *)(intptr_t)a), b, c);
    else if (kind == FTG_F9C4)
        log_call(curlog, ps1ram, kind, hoff((const void *)(intptr_t)a), hoff((const void *)(intptr_t)b), c);
    else if (kind == FTG_22A8)
        log_call(curlog, ps1ram, kind, hoff((const void *)(intptr_t)a), b, c);
    else
        log_call(curlog, ps1ram, -kind, a, b, c);
    return 0;
}

/* the type record the pointer table gives for the record's byte 2, as the asm reads it at this point */
static u32 type_off(const u8 *im) {
    u32 tab = rd32(im + TAB1) & 0x1FFFFFu;
    u32 t = rd32(im + tab + 4u * im[REC + 2]);

    return t & 0x1FFFFFu;
}

/* the asm on the image `im`; flaw 0 is the asm, 1.. the model-only controls */
static void model(u8 *im, Log *l, unsigned flaw) {
    u8 *r = im + REC;
    u32 b0, v0, v1, b;

    /* PS1-layout: the record's offsets 0..0xB, 0x44..0x58, 0x6E, 0x74, 0x78, 0xB0, 0xB2, 0x158..0x15E, 0x358..0x37E, as in the asm above */
    b0 = r[0];
    wr16(r + 0x158, 0x200);
    wr16(r + 0x15A, 0x200);
    wr16(r + 0x15C, flaw == 10 ? 0x20 : 0x200);
    wr16(r + 0x15E, flaw == 12 ? 0x4211 : 0x4210);
    wr16(r + 0x54, 0);
    wr16(r + 0x58, 0);
    wr16(r + 0x48, 0);
    wr16(r + 0x46, 0);
    wr16(r + 0x44, 0);
    wr16(r + 0x50, 0);
    wr16(r + 0x4E, 0);
    wr16(r + 0x4C, 0);
    if (flaw != 11)
        r[0] = (u8)(b0 | (flaw == 5 ? 1u : 2u));
    if (flaw == 4) {
        log_call(l, im, FTG_6478, REC + 0x348, 4, 0xFFFFFFA0LL);
        log_call(l, im, FTG_F9C4, REC, 0, 0);
    } else {
        log_call(l, im, FTG_F9C4, REC, 0, 0);
        if (flaw == 11)
            r[0] = (u8)(b0 | 2u); /* PS1-layout */
        log_call(l, im, FTG_6478, REC + 0x348, 4, 0xFFFFFFA0LL);
    }
    wr32(r + 0x78, flaw == 8 ? (PS1_KSEG0_BASE + 0x131E54u) : (PS1_KSEG0_BASE + 0x131E50u)); /* PS1-layout */
    v0 = im[type_off(im) + 8];
    if (flaw != 13)
        r[0x74] = 0; /* PS1-layout */
    v1 = rd32(im + TAB1);
    v0 <<= flaw == 1 ? 3 : 4;
    wr16(r + 0xB0, v0); /* PS1-layout */
    wr16(r + 0x6E, v0); /* PS1-layout */
    if (flaw != 7)
        wr16(r + 0xB2, 0); /* PS1-layout */
    b = 0;
    if (flaw == 2)
        b = im[((rd32(im + (v1 & 0x1FFFFFu) + 4u * r[2])) & 0x1FFFFFu) + 0xB]; /* PS1-layout */
    wr32(r + 0x358, 0); /* PS1-layout */
    wr32(r + 0x35C, 0); /* PS1-layout */
    if (flaw != 9)
        wr32(r + 0x368, 0); /* PS1-layout */
    wr32(r + 0x36C, 0); /* PS1-layout */
    if (flaw != 2)
        b = im[((rd32(im + (v1 & 0x1FFFFFu) + 4u * r[2])) & 0x1FFFFFu) + 0xB]; /* PS1-layout */
    wr16(r + 0x37C, 0x100); /* PS1-layout */
    wr16(r + 0x37E, 0x40); /* PS1-layout */
    b |= flaw == 3 ? 0u : 0x01000000u;
    if (flaw == 14) {
        log_call(l, im, FTG_22A8, REC, 0, 0);
        wr32(r + 0x378, b); /* PS1-layout */
    } else {
        wr32(r + 0x378, b); /* PS1-layout */
        log_call(l, im, FTG_22A8, REC, 0, 0);
    }
    r[8] = 1; /* PS1-layout */
    r[9] = 0; /* PS1-layout */
    if (flaw != 6)
        r[0xA] = 0; /* PS1-layout */
    r[0xB] = 0; /* PS1-layout */
}

/* placement: where the type record sits (0 apart, 1 at +0x34D, 2 at +0x374, 3 at +0x66) */
static int run_case(const char *what, u32 seed, unsigned place, unsigned t, unsigned seen[NFLAW + 1]) {
    u32 k, s = seed * 2654435761u + 977u, toff;
    int ok = 1;
    unsigned f;
    u8 *r;

    memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
    for (k = 0; k < SZ_R; k++) {
        s = s * 1664525u + 1013904223u;
        ps1ram[REC + k] = (u8)(s >> 16);
    }
    ps1ram[REC + 2] = (u8)t;
    toff = place == 0 ? TYPE_APART : REC + (place == 1 ? 0x34Du : place == 2 ? 0x374u : 0x66u);
    if (place == 0)
        for (k = 0; k < 16; k++) {
            s = s * 1664525u + 1013904223u;
            ps1ram[toff + k] = (u8)(s >> 16);
        }
    wr32(ps1ram + TAB1, PS1_KSEG0_BASE | PT);
    for (k = 0; k < 8; k++)
        wr32(ps1ram + PT + 4 * k, PS1_KSEG0_BASE | (k == t ? toff : TYPE_APART + 0x100 + 0x10 * k));
    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);

    memcpy(img, keep_ram, PS1_RAM_SIZE);
    mlog.n = 0;
    model(img, &mlog, 0);

    clog.n = 0;
    curlog = &clog;
    ft_gen_hook = gen;
    st1a__Stg_actor_init((StgRec *)(ps1ram + REC));
    ft_gen_hook = NULL;

    if (clog.n != mlog.n || memcmp(clog.c, mlog.c, sizeof(Call) * (size_t)(mlog.n < MAXCALL ? mlog.n : MAXCALL)) != 0) {
        fprintf(stderr, "st1a Stg_actor_init (%s, seed %u, place %u): the call log differs (%d calls, model %d)\n", what, seed, place, clog.n, mlog.n);
        ok = 0;
    }
    if (memcmp(ps1ram, img, PS1_RAM_SIZE) != 0) {
        for (k = 0; k < PS1_RAM_SIZE; k++)
            if (ps1ram[k] != img[k]) {
                fprintf(stderr, "st1a Stg_actor_init (%s, seed %u, place %u): first difference at ram 0x%X: got 0x%02X, want 0x%02X\n", what, seed, place, k, ps1ram[k], img[k]);
                break;
            }
        ok = 0;
    }
    if (memcmp(keep_scr, g_scratch, PS1_SCRATCH_SIZE) != 0) {
        fprintf(stderr, "st1a Stg_actor_init (%s): a scratchpad store\n", what);
        ok = 0;
    }

    /* (2) by construction, on the C's result */
    r = ps1ram + REC;
    {
        const u8 *ty = keep_ram + toff;
        u32 want378 = (place == 1 ? 0u : ty[0xB]) | 0x01000000u; /* +0x34D: byte +0xB is the cleared word at +0x358 */ /* PS1-layout */
        u32 want6e = (u32)ty[8] << 4; /* PS1-layout */

        if (place == 3)
            want6e = (u32)keep_ram[REC + 0x66 + 8] << 4;
        if (rd32(r + 0x78) != (PS1_KSEG0_BASE + 0x131E50u) || rd16(r + 0x6E) != (u16)want6e || rd16(r + 0xB0) != (u16)want6e || rd32(r + 0x378) != want378 || /* PS1-layout */
            r[0] != (keep_ram[REC] | 2) || r[8] != 1 || r[9] != 0 || r[0xA] != 0 || r[0xB] != 0 || rd32(r + 0x358) != 0 || rd32(r + 0x35C) != 0 || rd32(r + 0x368) != 0 || /* PS1-layout */
            rd32(r + 0x36C) != 0 || rd16(r + 0x37C) != 0x100 || rd16(r + 0x37E) != 0x40 || rd16(r + 0x15E) != 0x4210 || clog.n != 3) { /* PS1-layout */
            /* PS1-layout: the words +0x78, +0x378 and the halfword +0x6E, for the message */
            u32 got78 = rd32(r + 0x78), got378 = rd32(r + 0x378), got6e = rd16(r + 0x6E);

            fprintf(stderr, "st1a Stg_actor_init (%s, seed %u, place %u): by construction: a field is wrong (+0x78 %08X, +0x378 %08X want %08X, +0x6E %04X want %04X)\n", what, seed, place, got78, got378, want378,
                    got6e, want6e & 0xFFFF);
            ok = 0;
        }
    }

    if (seen)
        for (f = 1; f <= NFLAW; f++) {
            Log al;

            al.n = 0;
            memcpy(alt, keep_ram, PS1_RAM_SIZE);
            model(alt, &al, f);
            if (memcmp(alt, img, PS1_RAM_SIZE) != 0 || al.n != mlog.n || memcmp(al.c, mlog.c, sizeof(Call) * (size_t)(mlog.n < MAXCALL ? mlog.n : MAXCALL)) != 0)
                seen[f]++;
        }
    return ok;
}

void functest_st1a_Stg_actor_init(void) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    u8 old_scr[PS1_SCRATCH_SIZE];
    unsigned i, f, seen[NFLAW + 1] = {0};
    u32 k;

    FT_CHECK(old_ram != NULL);
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(old_scr, g_scratch, PS1_SCRATCH_SIZE);
    for (k = 0; k < PS1_RAM_SIZE; k++)
        pat_ram[k] = (u8)((k * 131u + 7u) >> 3);
    for (i = 0; i < 800; i++) {
        char name[32];

        snprintf(name, sizeof name, "case %u", i);
        FT_CHECK(run_case(name, 0x1000u + i * 7u, i % 4u, (i / 4u) % 8u, seen));
    }
    for (f = 1; f <= NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "st1a Stg_actor_init: the model-only control %u differs from the asm on %u cases\n", f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, old_scr, PS1_SCRATCH_SIZE);
    free(old_ram);
}
