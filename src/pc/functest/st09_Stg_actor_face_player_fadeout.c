/* DATA-OK: test fixtures, not game data. The hex literals are record offsets and values derived by hand from the asm. */
/* Equivalence test of the MATCHING `Stg_actor_face_player_fadeout`, all five copies (st09 0x8010C9A8 text_8010A13C.c, st0e 0x801041E0
 * text_8010148C.c, st13 0x8010E3F8 objects_and_actors.c, st14 0x8010AAFC interactive_and_patrol_actors.c, st1d 0x8010A12C text_80105FB0.c; the PC build's
 * symbols are stNN__Stg_actor_face_player_fadeout). It covers the colour pack (m7-stgname9 ea1dcc3516: unsigned shift operands) and
 * the countdown of the three bytes. The asm (268 bytes, the same in all five), in order, s0 = the record:
 *   - r = Bearing_step_yaw(rec + 0x14, Player_work_pos, lh +0x56, lh +0x382); halfword +0x56 = (lhu +0x56 read AFTER the call, + r) & 0xFFF;
 *   - when the signed byte at +0xA7 is -1: byte +9 = 1, byte +0xA = 0;
 *   - only when the byte at +3 is 2: halfword 0x15E = (b0 & 0x1F) | ((b1 & 0x1F) << 5) | ((b2 & 0x1F) << 10) of the bytes +0x64..+0x66;
 *     byte +0x64 -= 4, byte +0x65 -= 4; when the signed byte at +0x64 is then negative: both bytes = 0 and 0x15E |= 0x8000;
 *     then when the signed halfword 0x15E has bit 15: byte +0x66 -= 1, and when it is then negative as a signed byte, it is 0.
 *
 * Expectations. (1) `model()`: the asm above in its order on an image of ps1ram, Bearing_step_yaw as a recording double
 * (ft_hook_Bearing_step_yaw): one log record per call (arguments as RAM offsets and the two halfwords, a snapshot of the record), the
 * double returns the case's value and leaves the record alone. The C reads f56 for the sum in an order C leaves open (the PC build reads
 * it before the call, the asm after); the game's Bearing_step_yaw (src/main/game_80031618.c) writes nothing, so both orders agree and the
 * double does not write +0x56. The C's call log and the whole of ps1ram must equal the model's, for every copy. (2) By construction: literal rows of the pack and the countdown. Model-only controls (each must differ from the asm model on at
 * least three cases): the shift 4 for b1, the shift 11 for b2, the mask 0x3F on b0, bit 15 never set, the +0x64 test unsigned, +0x65
 * not cleared, the +0x66 decrement unconditional, the +0x66 clamp unsigned, the step 3, the +3 test skipped, +0x56 not masked to 12
 * bits, byte +9 not set. */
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

void st09__Stg_actor_face_player_fadeout(StgRec *rec);
void st0e__Stg_actor_face_player_fadeout(StgRec *rec);
void st13__Stg_actor_face_player_fadeout(StgRec *rec);
void st14__Stg_actor_face_player_fadeout(StgRec *rec);
void st1d__Stg_actor_face_player_fadeout(StgRec *rec);

typedef void (*FadeoutFn)(StgRec *);
static const struct {
    const char *name;
    FadeoutFn fn;
} copies[] = {
    {"st09", st09__Stg_actor_face_player_fadeout}, {"st0e", st0e__Stg_actor_face_player_fadeout},
    {"st13", st13__Stg_actor_face_player_fadeout}, {"st14", st14__Stg_actor_face_player_fadeout},
    {"st1d", st1d__Stg_actor_face_player_fadeout},
};

#define REC 0x001F0000u /* the record */
#define SZ_R 0x400u
#define TURN_B 0x000B51C4u /* Player_work_pos as an offset into ps1ram */
#define NFLAW 12
#define MAXCALL 4

typedef struct {
    long long v[4];
    u8 rec[SZ_R];
} Call;
typedef struct {
    int n;
    Call c[MAXCALL];
} Log;

static Log mlog, clog;
static u8 pat_ram[PS1_RAM_SIZE], keep_ram[PS1_RAM_SIZE], img[PS1_RAM_SIZE], alt[PS1_RAM_SIZE];
static u8 keep_scr[PS1_SCRATCH_SIZE];
static s32 cur_ret;

static u32 rd16(const u8 *p) { u16 h; memcpy(&h, p, 2); return h; }
static void wr16(u8 *p, u32 v) { u16 h = (u16)v; memcpy(p, &h, 2); }

static u32 hoff(const void *p) {
    const u8 *b = (const u8 *)p;

    return (b >= ps1ram && b < ps1ram + PS1_RAM_SIZE) ? (u32)(b - ps1ram) : 0xFFFFFFFFu;
}

static void log_call(Log *l, const u8 *ram, long long a, long long b, long long c, long long d) {
    if (l->n < MAXCALL) {
        Call *r = &l->c[l->n];

        memset(r, 0, sizeof *r);
        r->v[0] = a;
        r->v[1] = b;
        r->v[2] = c;
        r->v[3] = d;
        memcpy(r->rec, ram + REC, SZ_R);
    }
    l->n++;
}

/* the C's callee */
static s32 h_turn(SVECTOR *a, SVECTOR *b, s16 base, s32 lim) {
    log_call(&clog, ps1ram, hoff(a), hoff(b), base, lim);
    return cur_ret;
}

/* the asm on the image `im`; flaw 0 is the asm, 1.. the model-only controls */
static void model(u8 *im, Log *l, unsigned flaw) {
    u8 *r = im + REC;
    u32 step = flaw == 9 ? 3u : 4u;
    /* PS1-layout: r +0x56, 0x382 */
    s32 base = (s16)rd16(r + 0x56), lim = (s16)rd16(r + 0x382); /* PS1-layout */

    log_call(l, im, REC + 0x14, TURN_B, base, lim);
    wr16(r + 0x56 /* PS1-layout */, (rd16(r + 0x56 /* PS1-layout */) + (u32)cur_ret) & (flaw == 11 ? 0xFFFFu : 0xFFFu));
    if ((s8)r[0xA7] == -1) { /* PS1-layout */
        if (flaw != 12)
            r[9] = 1; /* PS1-layout */
        r[0xA] = 0; /* PS1-layout */
    }
    if (flaw != 10 && r[3] != 2) /* PS1-layout */
        return;
    /* PS1-layout: r +0x64..0x66, 0x15E */
    wr16(r + 0x15E, (r[0x64] & (flaw == 3 ? 0x3Fu : 0x1Fu)) | ((r[0x65] & 0x1Fu) << (flaw == 1 ? 4 : 5)) | /* PS1-layout */
                        ((r[0x66] & 0x1Fu) << (flaw == 2 ? 11 : 10))); /* PS1-layout */
    r[0x64] = (u8)(r[0x64] - step); /* PS1-layout */
    r[0x65] = (u8)(r[0x65] - step); /* PS1-layout */
    if (flaw == 5 ? 0 : (s8)r[0x64] < 0) { /* PS1-layout */
        r[0x64] = 0; /* PS1-layout */
        if (flaw != 6)
            r[0x65] = 0; /* PS1-layout */
        if (flaw != 4)
            wr16(r + 0x15E, rd16(r + 0x15E) | 0x8000u); /* PS1-layout */
    }
    if (flaw == 7 || ((s16)rd16(r + 0x15E) & 0x8000)) { /* PS1-layout */
        r[0x66] = (u8)(r[0x66] - 1); /* PS1-layout */
        if (flaw == 8 ? 0 : (s8)r[0x66] < 0) /* PS1-layout */
            r[0x66] = 0; /* PS1-layout */
    }
}

typedef struct {
    u16 f56;
    s32 ret;
    u8 f03, fa7;
    u8 b0, b1, b2;
} In;

static int run_case(unsigned cp, const char *what, u32 seed, const In *in, unsigned seen[NFLAW + 2]) {
    int ok = 1;
    unsigned f;
    u32 k;

    memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
    for (k = 0; k < SZ_R; k++)
        ps1ram[REC + k] = (u8)((k * 29u + seed) >> 2);
    wr16(ps1ram + REC + 0x56, in->f56); /* PS1-layout */
    ps1ram[REC + 3] = in->f03;          /* PS1-layout */
    ps1ram[REC + 0xA7] = in->fa7;       /* PS1-layout */
    ps1ram[REC + 0x64] = in->b0;        /* PS1-layout */
    ps1ram[REC + 0x65] = in->b1;        /* PS1-layout */
    ps1ram[REC + 0x66] = in->b2;        /* PS1-layout */
    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);
    cur_ret = in->ret;

    memcpy(img, keep_ram, PS1_RAM_SIZE);
    mlog.n = 0;
    model(img, &mlog, 0);

    clog.n = 0;
    ft_hook_Bearing_step_yaw = h_turn;
    copies[cp].fn((StgRec *)(ps1ram + REC));
    ft_hook_Bearing_step_yaw = NULL;

    if (clog.n != mlog.n || memcmp(clog.c, mlog.c, sizeof(Call) * (size_t)(mlog.n < MAXCALL ? mlog.n : MAXCALL)) != 0) {
        fprintf(stderr, "%s Stg_actor_face_player_fadeout (%s): the call log differs (%d calls, model %d)\n", copies[cp].name, what, clog.n, mlog.n);
        ok = 0;
    }
    if (memcmp(ps1ram, img, PS1_RAM_SIZE) != 0) {
        for (k = 0; k < PS1_RAM_SIZE; k++)
            if (ps1ram[k] != img[k]) {
                fprintf(stderr, "%s Stg_actor_face_player_fadeout (%s): first difference at ram 0x%X: got 0x%02X, want 0x%02X\n", copies[cp].name, what, k,
                        ps1ram[k], img[k]);
                break;
            }
        ok = 0;
    }
    if (memcmp(keep_scr, g_scratch, PS1_SCRATCH_SIZE) != 0) {
        fprintf(stderr, "%s Stg_actor_face_player_fadeout (%s): a scratchpad store\n", copies[cp].name, what);
        ok = 0;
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

/* written by hand from the description above */
typedef struct {
    In in;
    u16 o56;
    u8 o09, o0a;
    u16 f15e;
    u8 o0, o1, o2;
} Lit;

/* the record's pattern bytes at +9, +0xA and +0x15E come from run_case's seed: rows that leave them alone are only checked by the model */
static const Lit lits[] = {
    /* the pack and the countdown (f03 == 2, fA7 != -1) */
    {{0x0100, 0x23, 2, 0x00, 0x01, 0x02, 0x03}, 0x0123, 0, 0, 0x8C41, 0x00, 0x00, 0x02}, /* 1 | 2 << 5 | 3 << 10; 1 - 4 < 0: cleared, bit 15, b2 - 1 */
    {{0x0000, 0, 2, 0x00, 0x1F, 0x1F, 0x1F}, 0x0000, 0, 0, 0x7FFF, 0x1B, 0x1B, 0x1F},     /* all 5 bits; 0x1B >= 0: no bit 15, b2 kept */
    {{0x0000, 0, 2, 0x00, 0xFF, 0xE5, 0xC6}, 0x0000, 0, 0, 0x98BF, 0x00, 0x00, 0x00},     /* masked to 5 bits; 0xFB < 0: cleared, bit 15; 0xC5 < 0: b2 0 */
    {{0x0000, 0, 2, 0x00, 0x84, 0x10, 0x00}, 0x0000, 0, 0, 0x8204, 0x00, 0x00, 0x00},     /* 0x80 < 0: cleared, bit 15; b2 0 - 1 < 0: clamped to 0 */
    {{0x0000, 0, 2, 0x00, 0x04, 0x08, 0x05}, 0x0000, 0, 0, 0x1504, 0x00, 0x04, 0x05},     /* 4 - 4 = 0: not negative, no bit 15, b2 kept */
    {{0x0000, 0, 2, 0x00, 0x03, 0x08, 0x81}, 0x0000, 0, 0, 0x8503, 0x00, 0x00, 0x00},     /* b2 0x81 & 0x1F = 1 in the pack; 0x81 - 1 = 0x80 < 0: b2 0 */
    {{0x0000, 0, 2, 0x00, 0x02, 0x09, 0x11}, 0x0000, 0, 0, 0xC522, 0x00, 0x00, 0x10},     /* 2 | 9 << 5 | 0x11 << 10 = 0x4522, bit 15; b2 0x11 - 1 = 0x10 */
};

static u32 rnd_next(u32 *s) {
    *s = *s * 1664525u + 1013904223u;
    return *s >> 8;
}

void functest_st09_Stg_actor_face_player_fadeout(void) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    u8 old_scr[PS1_SCRATCH_SIZE];
    unsigned i, f, b, cp, seen[NFLAW + 2] = {0};
    u32 k, s = 0x2545F491u;

    FT_CHECK(old_ram != NULL);
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(old_scr, g_scratch, PS1_SCRATCH_SIZE);
    for (k = 0; k < PS1_RAM_SIZE; k++)
        pat_ram[k] = (u8)((k * 131u + 7u) >> 3);
    for (cp = 0; cp < sizeof copies / sizeof copies[0]; cp++) {
        for (i = 0; i < sizeof lits / sizeof lits[0]; i++) {
            char name[32];
            const u8 *r = ps1ram + REC;

            snprintf(name, sizeof name, "row %u", i);
            FT_CHECK(run_case(cp, name, 0x40u + i, &lits[i].in, NULL));
            /* PS1-layout: r +0x56, 0x15E, 0x64..0x66 */
            if (rd16(r + 0x56) != lits[i].o56 || rd16(r + 0x15E) != lits[i].f15e || r[0x64] != lits[i].o0 || r[0x65] != lits[i].o1 || r[0x66] != lits[i].o2) { /* PS1-layout */
                fprintf(stderr, "%s Stg_actor_face_player_fadeout (%s): by construction: f56 %04X want %04X, f15E %04X want %04X, bytes %02X %02X %02X want %02X %02X %02X\n",
                        copies[cp].name, name, rd16(r + 0x56), lits[i].o56, rd16(r + 0x15E), lits[i].f15e, r[0x64], r[0x65], r[0x66], lits[i].o0, lits[i].o1, /* PS1-layout */
                        lits[i].o2);
                FT_CHECK(0);
            }
        }
        for (i = 0; i < 1500; i++) {
            char name[32];
            unsigned v[3];
            In in;

#define NEXT() rnd_next(&s)
            for (b = 0; b < 3; b++) {
                u32 pick = NEXT() % 5u;

                v[b] = pick == 0 ? NEXT() % 8u : pick == 1 ? 0x7Eu + NEXT() % 6u : pick == 2 ? 0xFCu + NEXT() % 4u : (u8)NEXT();
            }
            in.b0 = (u8)v[0];
            in.b1 = (u8)v[1];
            in.b2 = (u8)v[2];
            in.f03 = NEXT() % 4u == 0 ? (u8)NEXT() : 2;
            in.f56 = (u16)NEXT();
            in.ret = (s32)(NEXT() << 4) >> (NEXT() % 20u);
            in.fa7 = NEXT() % 3u == 0 ? 0xFFu : (u8)NEXT();
            snprintf(name, sizeof name, "random %u", i);
            FT_CHECK(run_case(cp, name, (u32)NEXT(), &in, seen));
#undef NEXT
        }
    }
    for (f = 1; f <= NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "st09 Stg_actor_face_player_fadeout: the model-only control %u differs from the asm on %u cases\n", f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, old_scr, PS1_SCRATCH_SIZE);
    free(old_ram);
}
