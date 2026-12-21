/* DATA-OK: test fixtures, not game data. The hex literals are record offsets and values derived by hand from the asm. */
/* Equivalence test of the stagefam8 236 B family's two former ASM copies, st09 and st0e `Stg_actor_face_player_fade` (`func_8010C8BC` in src/ovl/st09/ground_objects.c, `func_801040F4` in src/ovl/st0e/text_8010148C.c), now MATCHING with the st1d body (docs/hard/hard-m7-stagefam8.md); their asm is the same as st1d Stg_actor_face_player_fade's (func_8010A040), so this is its test run on each copy: the turn of an actor record plus a colour-fade step.
 * The asm (func_8010A040.s of the matching build's split, 236 bytes), in order, s0 = the record:
 *   - r = Bearing_step_yaw(rec + 0x14, Player_work_pos, lh +0x56, lh +0x382); halfword +0x56 = (lhu +0x56 read AFTER the call, + r) & 0xFFF;
 *   - when the signed byte at +0xA7 is -1: byte +0xA = 0;
 *   - the bytes b0, b1, b2 at +0x64, +0x65, +0x66 are read (unsigned); halfword 0x15E = (b0 & 0x1F) | ((b1 & 0x1F) << 5) | ((b2 & 0x1F) << 10); the halfword is read back and or-ed with 0xFFFF8000
 *     (bit 15 set); byte 0x66 = b2 + 1; the signed byte at 0x66 is compared with 0x10 (slti); the or-ed halfword is stored to 0x15E in the delay slot of the branch;
 *   - signed byte at 0x66 >= 0x10: halfword 0x15E = (or-ed halfword) & 0x7FFF; byte 0x66 = 0x10; when the signed byte at 0x64 is not 0x10: byte 0x64 = it + 4, byte 0x65 = b1 + 4.
 *
 * Expectations. (1) `model()`: the asm above in its order on an image of ps1ram, Bearing_step_yaw as a **recording double** (wraps.h: ft_hook_Bearing_step_yaw; a test double of pc_functest only): one log
 * record per call (arguments as RAM offsets and the two halfwords, a snapshot of the record at the call), the double returns the case's value and may overwrite +0x56 (to show the halfword is read
 * after the call). The C's call log and the whole of ps1ram must equal the model's. (2) By construction (independent of the model): literal rows of the turn (+0x56), the state byte and the fade
 * (f15E, the three bytes). Model-only controls (each must differ from the asm model on at least three cases): the shift 4 for b1, bit 15 not set, bit 15 not cleared, the packed colour taken from
 * the incremented byte, the test ">= 0x11", the test unsigned, byte 0x66 not held at 0x10, +0x65 not stepped, +0x64 stepped by 5, the 0x10 test on +0x64 inverted, the state cleared when +0xA7 is
 * not -1, +0x56 read before the call, mask 0x7FF, no mask, the base argument zero-extended, the limit argument zero-extended, the first argument rec + 0x10, the mask 0x3F on b0. */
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

void st09__Stg_actor_face_player_fade(StgRec *rec);
void st0e__Stg_actor_face_player_fade(StgRec *rec);

static const struct {
    const char *name;
    void (*fn)(StgRec *);
} copies[] = {
    {"st09 Stg_actor_face_player_fade", st09__Stg_actor_face_player_fade},
    {"st0e Stg_actor_face_player_fade", st0e__Stg_actor_face_player_fade},
};
static unsigned cur;

#define REC 0x001F0000u /* the record */
#define SZ_R 0x400u
#define TURN_B 0x000B51C4u /* Player_work_pos as an offset into ps1ram */
#define NFLAW 18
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
static int cur_scr; /* -1: the double leaves +0x56 alone, else the halfword it writes there */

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
    if (cur_scr >= 0)
        wr16(ps1ram + REC + 0x56, (u32)cur_scr); /* PS1-layout */
    return cur_ret;
}

/* the asm on the image `im`; flaw 0 is the asm, 1.. the model-only controls */
static void model(u8 *im, Log *l, unsigned flaw) {
    u8 *r = im + REC;
    u32 b0, b1, b2, v1, packed, nb2, f56pre;
    /* PS1-layout: r +0x56, 0x382 */
    s32 base = (s16)rd16(r + 0x56), lim = (s16)rd16(r + 0x382); /* PS1-layout */

    f56pre = rd16(r + 0x56); /* PS1-layout */
    log_call(l, im, flaw == 16 ? REC + 0x10 : REC + 0x14, TURN_B, flaw == 14 ? (long long)(u16)base : base, flaw == 15 ? (long long)(u16)lim : lim);
    if (cur_scr >= 0)
        wr16(r + 0x56, (u32)cur_scr); /* PS1-layout */
    /* PS1-layout: r +0x56 */
    wr16(r + 0x56, ((flaw == 12 ? f56pre : rd16(r + 0x56)) + (u32)cur_ret) & (flaw == 13 ? 0x7FFu : flaw == 17 ? 0xFFFFu : 0xFFFu)); /* PS1-layout */
    if (flaw == 11 ? ((s8)r[0xA7] != -1) : ((s8)r[0xA7] == -1)) /* PS1-layout */
        r[0xA] = 0; /* PS1-layout */
    b0 = r[0x64]; /* PS1-layout */
    b1 = r[0x65]; /* PS1-layout */
    b2 = r[0x66]; /* PS1-layout */
    nb2 = (b2 + 1) & 0xFF;
    packed = (b0 & (flaw == 18 ? 0x3Fu : 0x1Fu)) | ((b1 & 0x1F) << (flaw == 1 ? 4 : 5)) | (((flaw == 4 ? nb2 : b2) & 0x1F) << 10);
    v1 = (packed | (flaw == 2 ? 0u : 0x8000u)) & 0xFFFF;
    r[0x66] = (u8)nb2; /* PS1-layout */
    wr16(r + 0x15E, v1); /* PS1-layout */
    if (flaw == 6 ? ((nb2 & 0xFF) >= 0x10) : flaw == 5 ? ((s8)nb2 >= 0x11) : flaw == 3 ? ((nb2 & 0xFF) >= 0x10) : ((s8)nb2 >= 0x10)) {
        wr16(r + 0x15E, flaw == 3 ? v1 : (v1 & 0x7FFF)); /* PS1-layout */
        if (flaw != 7)
            r[0x66] = 0x10; /* PS1-layout */
        if (flaw == 9 ? ((s8)r[0x64] == 0x10) : ((s8)r[0x64] != 0x10)) { /* PS1-layout */
            r[0x64] = (u8)((s8)r[0x64] + (flaw == 8 ? 5 : 4)); /* PS1-layout */
            if (flaw != 10)
                r[0x65] = (u8)(b1 + 4); /* PS1-layout */
        }
    }
}

typedef struct {
    u16 f56;
    s32 ret;
    int scr;
    u8 fa7, st;
    u8 b0, b1, b2;
} In;

static int run_case(const char *what, u32 seed, const In *in, unsigned seen[NFLAW + 2]) {
    int ok = 1;
    unsigned f;
    u32 k;

    memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
    for (k = 0; k < SZ_R; k++)
        ps1ram[REC + k] = (u8)((k * 29u + seed) >> 2);
    wr16(ps1ram + REC + 0x56, in->f56); /* PS1-layout */
    ps1ram[REC + 0xA7] = in->fa7;       /* PS1-layout */
    ps1ram[REC + 0xA] = in->st;         /* PS1-layout */
    ps1ram[REC + 0x64] = in->b0;        /* PS1-layout */
    ps1ram[REC + 0x65] = in->b1;        /* PS1-layout */
    ps1ram[REC + 0x66] = in->b2;        /* PS1-layout */
    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);
    cur_ret = in->ret;
    cur_scr = in->scr;

    memcpy(img, keep_ram, PS1_RAM_SIZE);
    mlog.n = 0;
    model(img, &mlog, 0);

    clog.n = 0;
    ft_hook_Bearing_step_yaw = h_turn;
    copies[cur].fn((StgRec *)(ps1ram + REC));
    ft_hook_Bearing_step_yaw = NULL;

    if (clog.n != mlog.n || memcmp(clog.c, mlog.c, sizeof(Call) * (size_t)(mlog.n < MAXCALL ? mlog.n : MAXCALL)) != 0) {
        fprintf(stderr, "%s (%s): the call log differs (%d calls, model %d)\n", copies[cur].name, what, clog.n, mlog.n);
        ok = 0;
    }
    if (memcmp(ps1ram, img, PS1_RAM_SIZE) != 0) {
        for (k = 0; k < PS1_RAM_SIZE; k++)
            if (ps1ram[k] != img[k]) {
                fprintf(stderr, "%s (%s): first difference at ram 0x%X: got 0x%02X, want 0x%02X\n", copies[cur].name, what, k, ps1ram[k], img[k]);
                break;
            }
        ok = 0;
    }
    if (memcmp(keep_scr, g_scratch, PS1_SCRATCH_SIZE) != 0) {
        fprintf(stderr, "%s (%s): a scratchpad store\n", copies[cur].name, what);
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
    u8 ost;
    u16 f15e;
    u8 o0, o1, o2;
} Lit;

#define NS (-1)
static const Lit lits[] = {
    /* turn and state byte */
    {{0x0100, 0x23, NS, 0x00, 7, 0, 0, 0}, 0x0123, 7, 0x8000, 0x00, 0x00, 0x01},          /* f56 + r */
    {{0x0FF0, 0x20, NS, 0x00, 7, 0, 0, 0}, 0x0010, 7, 0x8000, 0x00, 0x00, 0x01},          /* masked to 12 bits */
    {{0x0000, -1, NS, 0x00, 7, 0, 0, 0}, 0x0FFF, 7, 0x8000, 0x00, 0x00, 0x01},            /* negative result wraps */
    {{0x0100, 5, 0x0200, 0x00, 7, 0, 0, 0}, 0x0205, 7, 0x8000, 0x00, 0x00, 0x01},         /* +0x56 read after the call */
    {{0x0100, 0, NS, 0xFF, 7, 0, 0, 0}, 0x0100, 0, 0x8000, 0x00, 0x00, 0x01},             /* +0xA7 == -1 clears the state */
    {{0x0100, 0, NS, 0xFE, 7, 0, 0, 0}, 0x0100, 7, 0x8000, 0x00, 0x00, 0x01},             /* +0xA7 == -2 does not */
    /* the fade */
    {{0x0000, 0, NS, 0x00, 7, 0x01, 0x02, 0x03}, 0x0000, 7, 0x8C41, 0x01, 0x02, 0x04},    /* 1 | 2 << 5 | 3 << 10 = 0x0C41, | 0x8000 */
    {{0x0000, 0, NS, 0x00, 7, 0xFF, 0xFF, 0x00}, 0x0000, 7, 0x83FF, 0xFF, 0xFF, 0x01},    /* the bytes masked to 5 bits */
    {{0x0000, 0, NS, 0x00, 7, 0x05, 0x06, 0x0E}, 0x0000, 7, 0xB8C5, 0x05, 0x06, 0x0F},    /* b2 + 1 = 0x0F: below the limit */
    {{0x0000, 0, NS, 0x00, 7, 0x05, 0x06, 0x0F}, 0x0000, 7, 0x3CC5, 0x09, 0x0A, 0x10},    /* b2 + 1 = 0x10: bit 15 cleared, b2 held, +0x64 and +0x65 stepped by 4 */
    {{0x0000, 0, NS, 0x00, 7, 0x10, 0x06, 0x0F}, 0x0000, 7, 0x3CD0, 0x10, 0x06, 0x10},    /* +0x64 already 0x10: no step */
    {{0x0000, 0, NS, 0x00, 7, 0x05, 0x06, 0x7F}, 0x0000, 7, 0xFCC5, 0x05, 0x06, 0x80},    /* b2 + 1 = 0x80: negative as a signed byte, no limit */
    {{0x0000, 0, NS, 0x00, 7, 0x05, 0x06, 0xFF}, 0x0000, 7, 0xFCC5, 0x05, 0x06, 0x00},    /* b2 + 1 wraps to 0: below the limit, bit 15 stays */
};

static u32 rnd_next(u32 *s) {
    *s = *s * 1664525u + 1013904223u;
    return *s >> 8;
}

static void test_copy(void) {
    unsigned i, f, b, seen[NFLAW + 2] = {0};
    u32 s = 0x4A1D2C73u + cur;

    for (i = 0; i < sizeof lits / sizeof lits[0]; i++) {
        char name[32];
        const u8 *r = ps1ram + REC;

        snprintf(name, sizeof name, "row %u", i);
        FT_CHECK(run_case(name, 0x40u + i, &lits[i].in, NULL));
        if (rd16(r + 0x56) != lits[i].o56 || r[0xA] != lits[i].ost || rd16(r + 0x15E) != lits[i].f15e || r[0x64] != lits[i].o0 || r[0x65] != lits[i].o1 || r[0x66] != lits[i].o2) { /* PS1-layout */
            fprintf(stderr, "%s (%s): by construction: f56 %04X want %04X, state %u want %u, f15E %04X want %04X, bytes %02X %02X %02X want %02X %02X %02X\n", copies[cur].name, name, /* PS1-layout */
                    /* PS1-layout: r +0x56, 0xA, 0x15E, 0x64..0x66 */
                    rd16(r + 0x56), lits[i].o56, r[0xA], lits[i].ost, rd16(r + 0x15E), lits[i].f15e, r[0x64], r[0x65], r[0x66], lits[i].o0, lits[i].o1, lits[i].o2); /* PS1-layout */
            FT_CHECK(0);
        }
    }
    for (i = 0; i < 3000; i++) {
        char name[32];
        unsigned v[3];
        In in;

#define NEXT() rnd_next(&s)
        for (b = 0; b < 3; b++) {
            u32 pick = NEXT() % 6u;

            v[b] = pick == 0 ? 0x0Eu + NEXT() % 4u : pick == 1 ? 0x7Eu + NEXT() % 4u : pick == 2 ? 0xFCu + NEXT() % 4u : pick == 3 ? 0x0Cu + NEXT() % 8u : (u8)NEXT();
        }
        if (NEXT() % 4u == 0)
            v[2] = 0x0Fu;
        in.b0 = (u8)v[0];
        in.b1 = (u8)v[1];
        in.b2 = (u8)v[2];
        in.f56 = (u16)NEXT();
        in.ret = (s32)(NEXT() << 4) >> (NEXT() % 20u);
        in.scr = NEXT() % 3u == 0 ? (int)(NEXT() & 0xFFFFu) : NS;
        in.fa7 = NEXT() % 3u == 0 ? 0xFFu : (u8)NEXT();
        in.st = (u8)NEXT();
        snprintf(name, sizeof name, "random %u", i);
        FT_CHECK(run_case(name, (u32)NEXT(), &in, seen));
#undef NEXT
    }
    for (f = 1; f <= NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "%s: the model-only control %u differs from the asm on %u cases\n", copies[cur].name, f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
}

void functest_stagefam8_236(void) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    u8 old_scr[PS1_SCRATCH_SIZE];
    u32 k;

    FT_CHECK(old_ram != NULL);
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(old_scr, g_scratch, PS1_SCRATCH_SIZE);
    for (k = 0; k < PS1_RAM_SIZE; k++)
        pat_ram[k] = (u8)((k * 131u + 7u) >> 3);
    for (cur = 0; cur < sizeof copies / sizeof copies[0]; cur++)
        test_copy();
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, old_scr, PS1_SCRATCH_SIZE);
    free(old_ram);
}
