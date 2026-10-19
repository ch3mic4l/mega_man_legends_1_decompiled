/* DATA-OK: test fixtures, not game data. The hex literals are table addresses, record offsets, tags, counters and expected values derived by hand from the asm of the original. */
/* Equivalence test of the FUNCTIONAL `func_8003B5B4` (src/main/game_8003B5B4.c): the stage 5 / stage 6 timer set-up. The asm is func_8003B5B4.s of the matching build's split. In words:
 *
 *   - the stage byte Game_stage[0] minus 5 must be below 2 (unsigned): any other stage does nothing at all;
 *   - stage 5 and the byte D_800C1B74 not zero: clear the byte, call func_8003B8B0(Game_stage - 0x1C, 0xC8, D_80089F64, 5, 0x240); n = D_800C1B48 / 150 (unsigned); walk the records
 *     i = 1..0x7FF of D_8015C008 (12 bytes each; the first word is an object address, 0 ends the walk): when (the object's word & 0xFFFF0000) == D_80089F68, ask a = func_8003B360(i);
 *     a == 1: state 2; a == 2 or 3: state 3; any other answer (below 2 or 4 and above): state 1 when n is not 0 (then n--, the byte at Game_stage + 0x16 takes 1 off and the word at
 *     Game_stage + 0x16 - 0x2E = D_800C1B48 takes 0x96 off), else state 0; then func_8003B540(5, i, state) (also for state 0);
 *   - stage 6 and the byte D_800C1B75 not zero (tested after the stage 5 part, but the stage is still 5 if that part ran): clear it, call func_8003BA58(Game_stage - 0x28, 0x1F4,
 *     D_80089F6C, 6), func_8003B8B0(Game_stage - 0x24, 0xC8, D_80089F70, 6, 0x23E), func_8003B8B0(Game_stage - 0x20, 0xFA, D_80089F74, 6, 0x23F); n = D_800C1B4C / 180 (unsigned); the same
 *     walk with the tag D_80089F78, the byte at Game_stage + 0x17, the word at Game_stage + 0x17 - 0x2B = D_800C1B4C taking 0xB4 off, and func_8003B540(6, i, state).
 *
 * The four callees are asm in the unit itself: a recording hook (wraps.h, FTT_*) takes each call and answers func_8003B360 from a script. What the memory is: `ps1ram`; the function
 * must change nothing but the two request bytes, the byte and the word of the counter it names (the whole image is compared after every run). Expectations: (1) literal rows (the
 * calls and the memory changes written by hand: each stage and flag, every answer, the counter at its edges, the walk's ends, a tag that never matches, the record 0x800 not read);
 * (2) `model()`, the asm with its registers (the divisions as the asm's multiplications) on a copy of the image: the C and the model must agree on seeded random scenes (calls in order and
 * the whole RAM). The counters assert that every path is reached at least 100 times (30 for the long walk). Three flawed models (the answer 4 taken as state 3, the counter divided by 180 in stage 5, the record
 * walk starting at 0) must each make the literal rows fail. What no scene can show: a callee that changes the stage byte or the records (the hooks do not). */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "wraps.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void func_8003B5B4(void);

#define SGN (1u << 31) /* KSEG0 base: the address is set by the sign bit, no literal 0x80... in this file */
#define K(x) (SGN + (x))

#define STAGE 0x000C1B60u /* Game_stage */
#define CNT5 0x000C1B48u  /* D_800C1B48 */
#define CNT6 0x000C1B4Cu  /* D_800C1B4C */
#define REQ5 0x000C1B74u  /* D_800C1B74 */
#define REQ6 0x000C1B75u  /* D_800C1B75 */
#define BYTE5 (STAGE + 0x16u)
#define BYTE6 (STAGE + 0x17u)
#define W64 0x00089F64u /* D_80089F64: the five words D_80089F64, 68, 6C, 70, 74, 78 */
#define W68 0x00089F68u
#define W6C 0x00089F6Cu
#define W70 0x00089F70u
#define W74 0x00089F74u
#define W78 0x00089F78u
#define RECS 0x0015C008u /* D_8015C008: the 12-byte records */
#define NREC 0x800u
#define OBJS 0x00170000u
#define OBJSZ 0x10u
#define NOBJ 8u

static u8 model_ram[PS1_RAM_SIZE];

static u32 rd32(const u8 *ram, u32 off) {
    u32 v;

    memcpy(&v, ram + off, 4);
    return v;
}
static void wr32(u8 *ram, u32 off, u32 v) {
    memcpy(ram + off, &v, 4);
}
static void put32(u32 off, u32 v) {
    wr32(ps1ram, off, v);
}

/* a call as the hooks record it */
typedef struct {
    int fn;
    s32 a[5];
} Call;
#define MAXLOG 8192
typedef struct {
    Call c[MAXLOG];
    int n;
} Log;
static Log log_c, log_m;
static s32 answers[NREC]; /* func_8003B360's answer for record i */

static void note(Log *l, int fn, s32 a, s32 b, s32 c, s32 d, s32 e) {
    if (l->n < MAXLOG) {
        l->c[l->n].fn = fn;
        l->c[l->n].a[0] = a;
        l->c[l->n].a[1] = b;
        l->c[l->n].a[2] = c;
        l->c[l->n].a[3] = d;
        l->c[l->n].a[4] = e;
    }
    l->n++;
}

static long long hook(int fn, long long a, long long b, long long c, long long d, long long e) {
    /* a pointer argument is recorded as its offset in ps1ram */
    s32 pa = (fn == FTT_B8B0 || fn == FTT_BA58) ? (s32)((u8 *)(intptr_t)a - ps1ram) : (s32)a;

    note(&log_c, fn, pa, (s32)b, (s32)c, (s32)d, (s32)e);
    return fn == FTT_B360 ? answers[(u32)a < NREC ? (u32)a : 0] : 0;
}

/* the model-only controls: 1 the answer 4 gives state 3, 2 the stage 5 divisor is 180, 3 the walk starts at record 0 */
static int flaw;

/* the asm with its registers, on a RAM copy */
static void walk(u8 *m, u32 stage_byte, u32 cnt_word, u32 tag, u32 stage_no) {
    u32 s1, s2, s5 = tag;
    u32 x = rd32(m, cnt_word);

    if (stage_no == 5) {
        s2 = (u32)(((uint64_t)x * 0x1B4E81B5u) >> 32) >> 4;
        if (flaw == 2)
            s2 = (u32)(((uint64_t)(x >> 2) * 0x16C16C17u) >> 32) >> 2;
    } else {
        s2 = (u32)(((uint64_t)(x >> 2) * 0x16C16C17u) >> 32) >> 2;
    }
    for (s1 = flaw == 3 ? 0 : 1; s1 < 0x800; s1++) {
        u32 obj = rd32(m, RECS + s1 * 12);
        s32 a, s0 = 0;

        if (obj == 0)
            return;
        if ((rd32(m, obj & PS1_RAM_MASK) & 0xFFFF0000u) != s5)
            continue;
        a = s1 < NREC ? answers[s1] : 0;
        note(&log_m, FTT_B360, (s32)s1, 0, 0, 0, 0);
        if (a == 1) {
            s0 = 2;
        } else if (a < 2 || (a >= 4 && !(flaw == 1 && a == 4))) {
            if (s2 != 0) {
                s2--;
                s0 = 1;
                m[stage_byte] = (u8)(m[stage_byte] - 1);
                wr32(m, cnt_word, rd32(m, cnt_word) - (stage_no == 5 ? 0x96u : 0xB4u));
            }
        } else {
            s0 = 3;
        }
        note(&log_m, FTT_B540, (s32)stage_no, (s32)s1, s0, 0, 0);
    }
}

static void model(u8 *m) {
    u32 st = m[STAGE];

    if (st - 5 >= 2)
        return;
    if ((s8)st == 5 && m[REQ5] != 0) {
        m[REQ5] = 0;
        note(&log_m, FTT_B8B0, (s32)(STAGE - 0x1C), 0xC8, (s32)rd32(m, W64), 5, 0x240);
        walk(m, BYTE5, CNT5, rd32(m, W68), 5);
    }
    if ((s8)m[STAGE] == 6 && m[REQ6] != 0) {
        m[REQ6] = 0;
        note(&log_m, FTT_BA58, (s32)(STAGE - 0x28), 0x1F4, (s32)rd32(m, W6C), 6, 0);
        note(&log_m, FTT_B8B0, (s32)(STAGE - 0x24), 0xC8, (s32)rd32(m, W70), 6, 0x23E);
        note(&log_m, FTT_B8B0, (s32)(STAGE - 0x20), 0xFA, (s32)rd32(m, W74), 6, 0x23F);
        walk(m, BYTE6, CNT6, rd32(m, W78), 6);
    }
}

/* ---- scenes ---- */

static const u32 TAGS[4] = {0x81000000u, 0x8FFF0000u, 0x12340000u, 0x00010000u};

static void clear_scene(void) {
    memset(ps1ram, 0, PS1_RAM_SIZE);
    memset(answers, 0, sizeof(answers));
    log_c.n = 0;
    log_m.n = 0;
}

/* object j's first word: the tag in its high half, `low` in the low half (the low half never matters to the compare) */
static void set_obj(u32 j, u32 tag, u32 low) {
    put32(OBJS + j * OBJSZ, tag | (low & 0xFFFFu));
}
static void set_rec(u32 i, u32 j) {
    put32(RECS + i * 12, K(OBJS + j * OBJSZ));
}

static void scene_basic(u32 stage, u32 req5, u32 req6) {
    clear_scene();
    ps1ram[STAGE] = (u8)stage;
    ps1ram[REQ5] = (u8)req5;
    ps1ram[REQ6] = (u8)req6;
    put32(W64, 0x11111111u);
    put32(W68, TAGS[0]);
    put32(W6C, 0x22222222u);
    put32(W70, 0x33333333u);
    put32(W74, 0x44444444u);
    put32(W78, TAGS[1]);
    set_obj(0, TAGS[0], 0x1234);
    set_obj(1, TAGS[1], 0x5678);
    set_obj(2, TAGS[2], 0x9ABC);
}

/* the run: C on ps1ram, model on its copy; returns "" or the first difference */
static const char *run_both(void) {
    static char buf[160];
    u32 k;

    memcpy(model_ram, ps1ram, PS1_RAM_SIZE);
    log_c.n = 0;
    log_m.n = 0;
    ft_hook_func_8003B5B4 = hook;
    func_8003B5B4();
    ft_hook_func_8003B5B4 = NULL;
    model(model_ram);
    if (log_c.n != log_m.n || (log_c.n <= MAXLOG && memcmp(log_c.c, log_m.c, (size_t)log_c.n * sizeof(Call)) != 0)) {
        int i, lim = log_c.n < log_m.n ? log_c.n : log_m.n;

        for (i = 0; i < lim && i < MAXLOG; i++)
            if (memcmp(&log_c.c[i], &log_m.c[i], sizeof(Call)) != 0)
                break;
        snprintf(buf, sizeof(buf), "calls differ at %d (C %d calls, model %d)", i, log_c.n, log_m.n);
        return buf;
    }
    for (k = 0; k < PS1_RAM_SIZE; k++)
        if (ps1ram[k] != model_ram[k]) {
            snprintf(buf, sizeof(buf), "RAM differs at 0x%X (C 0x%02X, model 0x%02X)", k, ps1ram[k], model_ram[k]);
            return buf;
        }
    return NULL;
}

/* a literal row: the expected calls (fn, a, b, c, d, e), then the run's C log is compared with it */
typedef struct {
    int fn;
    s32 a[5];
} Want;

static void expect(const char *name, const Want *w, int nw) {
    int i, ok = log_c.n == nw;

    for (i = 0; ok && i < nw; i++) {
        ok = log_c.c[i].fn == w[i].fn && memcmp(log_c.c[i].a, w[i].a, sizeof(w[i].a)) == 0;
        if (!ok)
            fprintf(stderr, "func_8003B5B4 row %s: call %d differs (C fn %d %d %d %d %d %d)\n", name, i, log_c.c[i].fn, log_c.c[i].a[0], log_c.c[i].a[1], log_c.c[i].a[2],
                    log_c.c[i].a[3], log_c.c[i].a[4]);
    }
    if (!ok && log_c.n != nw)
        fprintf(stderr, "func_8003B5B4 row %s: %d calls, wanted %d\n", name, log_c.n, nw);
    FT_CHECK(ok);
}

static void run_c(void) {
    log_c.n = 0;
    ft_hook_func_8003B5B4 = hook;
    func_8003B5B4();
    ft_hook_func_8003B5B4 = NULL;
}

#define B8B0(off, a1, a2, a3, fl) {FTT_B8B0, {(s32)(off), a1, (s32)(a2), a3, fl}}
#define BA58(off, a1, a2, a3) {FTT_BA58, {(s32)(off), a1, (s32)(a2), a3, 0}}
#define B360(i) {FTT_B360, {i, 0, 0, 0, 0}}
#define B540(st, i, s) {FTT_B540, {st, i, s, 0, 0}}

/* the model must agree with the C on the current scene */
static void agree(const char *name) {
    const char *d = run_both();

    if (d != NULL)
        fprintf(stderr, "func_8003B5B4 row %s: %s\n", name, d);
    FT_CHECK(d == NULL);
}

static void rows(void) {
    u32 i;

    /* stages that do nothing, with both requests set */
    for (i = 0; i < 256; i++) {
        if (i == 5 || i == 6)
            continue;
        scene_basic(i, 1, 1);
        set_rec(1, 0);
        run_c();
        FT_CHECK(log_c.n == 0);
        FT_CHECK(ps1ram[REQ5] == 1 && ps1ram[REQ6] == 1);
    }

    /* stage 5, request clear: nothing; the stage 6 request alone does nothing in stage 5 */
    scene_basic(5, 0, 1);
    set_rec(1, 0);
    run_c();
    FT_CHECK(log_c.n == 0 && ps1ram[REQ6] == 1);
    scene_basic(6, 1, 0);
    set_rec(1, 1);
    run_c();
    FT_CHECK(log_c.n == 0 && ps1ram[REQ5] == 1);

    /* stage 5, request set, no records: the one set-up call, the request cleared, nothing else changed */
    scene_basic(5, 0xFF, 0x77);
    run_c();
    {
        const Want w[] = {B8B0(STAGE - 0x1C, 0xC8, 0x11111111, 5, 0x240)};
        expect("s5-empty", w, 1);
        FT_CHECK(ps1ram[REQ5] == 0 && ps1ram[REQ6] == 0x77);
    }

    /* stage 5 with records: counter 450 (n = 3). Records 1..9: tags match for 1..7 (two objects, the low half of the object word differs), 8 does not (another tag), 9 is the null end;
     * answers 1, 2, 3, 0, 4, -1 (all three take a unit of n), 7 (n is 0 now: state 0) */
    scene_basic(5, 1, 0);
    put32(CNT5, 450);
    ps1ram[BYTE5] = 10;
    set_obj(3, TAGS[0] | 1, 0); /* the object's low halfword is not compared: 0x81000001 matches the tag 0x81000000 */
    for (i = 1; i <= 7; i++)
        set_rec(i, (i & 1) ? 0 : 3);
    set_rec(8, 2); /* another tag */
    answers[1] = 1;
    answers[2] = 2;
    answers[3] = 3;
    answers[4] = 0;
    answers[5] = 4;
    answers[6] = -1;
    answers[7] = 7;
    run_c();
    {
        const Want w[] = {B8B0(STAGE - 0x1C, 0xC8, 0x11111111, 5, 0x240), B360(1), B540(5, 1, 2), B360(2), B540(5, 2, 3), B360(3), B540(5, 3, 3), B360(4), B540(5, 4, 1),
                          B360(5), B540(5, 5, 1), B360(6), B540(5, 6, 1), B360(7), B540(5, 7, 0)};
        expect("s5-walk", w, 15);
        FT_CHECK(rd32(ps1ram, CNT5) == 0 && ps1ram[BYTE5] == 7 && ps1ram[REQ5] == 0);
    }
    agree("s5-walk (model)");

    /* the counter at its edges: 149 -> n 0, 150 -> 1, 299 -> 1, 300 -> 2; answer 0 on four records; the state counts the units */
    {
        static const u32 cnt[] = {0, 149, 150, 299, 300, 0xFFFFFFFFu};
        static const int units[] = {0, 0, 1, 1, 2, 4};
        int c;

        for (c = 0; c < 6; c++) {
            int ones = 0, r;

            scene_basic(5, 1, 0);
            put32(CNT5, cnt[c]);
            ps1ram[BYTE5] = 100;
            for (i = 1; i <= 4; i++) {
                set_rec(i, 0);
                answers[i] = 0;
            }
            run_c();
            for (r = 0; r < log_c.n; r++)
                if (log_c.c[r].fn == FTT_B540 && log_c.c[r].a[2] == 1)
                    ones++;
            FT_CHECK(ones == units[c]);
            FT_CHECK(rd32(ps1ram, CNT5) == cnt[c] - 0x96u * (u32)units[c]);
            FT_CHECK(ps1ram[BYTE5] == 100 - units[c]);
            agree("s5-counter (model)");
        }
    }

    /* stage 6: three set-up calls, tag D_80089F78, counter 360 (n = 2), the byte at +0x17 */
    scene_basic(6, 0, 1);
    put32(CNT6, 360);
    ps1ram[BYTE6] = 5;
    set_rec(1, 1);
    set_rec(2, 0); /* the stage 5 tag: no match */
    set_rec(3, 1);
    set_rec(4, 1);
    set_rec(5, 1);
    answers[1] = 5;
    answers[3] = 2;
    answers[4] = 3;
    answers[5] = 1000;
    run_c();
    {
        const Want w[] = {BA58(STAGE - 0x28, 0x1F4, 0x22222222, 6),       B8B0(STAGE - 0x24, 0xC8, 0x33333333, 6, 0x23E), B8B0(STAGE - 0x20, 0xFA, 0x44444444, 6, 0x23F),
                          B360(1), B540(6, 1, 1), B360(3), B540(6, 3, 3), B360(4), B540(6, 4, 3), B360(5), B540(6, 5, 1)};
        expect("s6-walk", w, 11);
        FT_CHECK(rd32(ps1ram, CNT6) == 0 && ps1ram[BYTE6] == 3 && ps1ram[REQ6] == 0);
    }
    agree("s6-walk (model)");

    /* stage 6 counter edges: 179 -> 0, 180 -> 1, 359 -> 1, 360 -> 2, and the stage 5 byte is not touched */
    {
        static const u32 cnt[] = {0, 179, 180, 359, 360, 0xFFFFFFFFu};
        static const int units[] = {0, 0, 1, 1, 2, 4};
        int c;

        for (c = 0; c < 6; c++) {
            int ones = 0, r;

            scene_basic(6, 1, 1);
            put32(CNT6, cnt[c]);
            put32(CNT5, 0x5555);
            ps1ram[BYTE6] = 100;
            ps1ram[BYTE5] = 50;
            for (i = 1; i <= 4; i++) {
                set_rec(i, 1);
                answers[i] = 9;
            }
            run_c();
            for (r = 0; r < log_c.n; r++)
                if (log_c.c[r].fn == FTT_B540 && log_c.c[r].a[2] == 1)
                    ones++;
            FT_CHECK(ones == units[c]);
            FT_CHECK(rd32(ps1ram, CNT6) == cnt[c] - 0xB4u * (u32)units[c]);
            FT_CHECK(ps1ram[BYTE6] == 100 - units[c] && ps1ram[BYTE5] == 50 && rd32(ps1ram, CNT5) == 0x5555);
            agree("s6-counter (model)");
        }
    }

    /* the walk reads records 1..0x7FF: a full table of tagged records is 0x7FF asks; a tagged object in record 0x800 (outside) is not asked */
    scene_basic(5, 1, 0);
    put32(CNT5, 0);
    for (i = 1; i < NREC; i++) {
        set_rec(i, 0);
        answers[i] = 2;
    }
    put32(RECS + NREC * 12, K(OBJS)); /* record 0x800 */
    run_c();
    FT_CHECK(log_c.n == 1 + 2 * 0x7FF);
    FT_CHECK(log_c.n == 1 + 2 * 0x7FF && log_c.c[log_c.n - 1].fn == FTT_B540 && log_c.c[log_c.n - 1].a[1] == 0x7FF && log_c.c[log_c.n - 1].a[2] == 3);
    agree("full walk (model)");

    /* a tag with low bits set never matches; a null record ends the walk although later records match */
    scene_basic(5, 1, 0);
    put32(W68, TAGS[0] | 0x10);
    set_rec(1, 0);
    set_rec(2, 0);
    run_c();
    FT_CHECK(log_c.n == 1);
    scene_basic(5, 1, 0);
    set_rec(1, 0);
    set_rec(3, 0); /* record 2 is null */
    run_c();
    {
        const Want w[] = {B8B0(STAGE - 0x1C, 0xC8, 0x11111111, 5, 0x240), B360(1), B540(5, 1, 0)};
        expect("null end", w, 3);
    }
}

/* the flawed models must each be caught by a literal row */
static int caught(int which) {
    int bad = 0;
    u32 i;

    flaw = which;
    scene_basic(5, 1, 0);
    put32(CNT5, 450);
    for (i = 1; i <= 3; i++) {
        set_rec(i, 0);
        answers[i] = i == 1 ? 4 : (i == 2 ? 0 : 4);
    }
    if (run_both() != NULL)
        bad = 1;
    flaw = 0;
    return bad;
}

/* ---- seeded random scenes ---- */
static u32 rng_state = 0x3B5B4u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

enum { C_S5, C_S6, C_NONE, C_ANS1, C_ANS23, C_ANSOTHER_N, C_ANSOTHER_0, C_FULL, NCOV };
static unsigned cov[NCOV];

static void scene_random(void) {
    u32 stage, nrec, i, j;
    static const u32 stages[] = {0, 4, 5, 5, 5, 6, 6, 6, 7, 0xFF, 0x85, 0x86};

    scene_basic(0, 0, 0);
    stage = stages[rng() % 12];
    ps1ram[STAGE] = (u8)stage;
    ps1ram[REQ5] = (rng() % 4) ? (u8)(rng() | 1) : 0;
    ps1ram[REQ6] = (rng() % 4) ? (u8)(rng() | 1) : 0;
    ps1ram[BYTE5] = (u8)rng();
    ps1ram[BYTE6] = (u8)rng();
    put32(W64, rng());
    put32(W68, TAGS[rng() % 4]);
    put32(W6C, rng());
    put32(W70, rng());
    put32(W74, rng());
    put32(W78, TAGS[rng() % 4]);
    put32(CNT5, (rng() % 3) ? rng() % 2000 : rng());
    put32(CNT6, (rng() % 3) ? rng() % 2000 : rng());
    for (j = 0; j < NOBJ; j++)
        set_obj(j, TAGS[rng() % 4], rng());
    nrec = (rng() % 5 == 0) ? NREC - 1 : rng() % 40;
    for (i = 1; i <= nrec; i++) {
        set_rec(i, rng() % NOBJ);
        answers[i] = (s32)(rng() % 11) - 3;
    }
    if (nrec < NREC - 1)
        put32(RECS + (nrec + 1) * 12, 0);
    for (i = nrec + 2; i < nrec + 6 && i < NREC; i++)
        set_rec(i, rng() % NOBJ); /* matching records after the end */
}

static void tally(void) {
    int r;

    for (r = 0; r < log_c.n && r < MAXLOG; r++) {
        if (log_c.c[r].fn == FTT_B8B0 && log_c.c[r].a[3] == 5)
            cov[C_S5]++;
        if (log_c.c[r].fn == FTT_BA58)
            cov[C_S6]++;
        if (log_c.c[r].fn == FTT_B360) {
            s32 a = answers[log_c.c[r].a[0]];
            if (a == 1)
                cov[C_ANS1]++;
            else if (a == 2 || a == 3)
                cov[C_ANS23]++;
        }
        if (log_c.c[r].fn == FTT_B540 && log_c.c[r].a[2] == 1)
            cov[C_ANSOTHER_N]++;
        if (log_c.c[r].fn == FTT_B540 && log_c.c[r].a[2] == 0)
            cov[C_ANSOTHER_0]++;
    }
    if (log_c.n == 0)
        cov[C_NONE]++;
    if (log_c.n > 200)
        cov[C_FULL]++;
}

void functest_func_8003B5B4(void) {
    int k, w;

    rows();

    /* the flawed models must each differ from the C on a scene the literal rows contain */
    for (w = 1; w <= 3; w++) {
        FT_CHECK(caught(w));
    }

    for (k = 0; k < 1500; k++) {
        const char *d;

        scene_random();
        d = run_both();
        if (d != NULL)
            fprintf(stderr, "func_8003B5B4 random scene %d: %s\n", k, d);
        FT_CHECK(d == NULL);
        tally();
    }
    {
        static const char *const nm[NCOV] = {"stage5", "stage6", "nothing", "answer1", "answer23", "otherWithN", "otherNoN", "longWalk"};
        int ok = 1;

        for (k = 0; k < NCOV; k++) {
            if (cov[k] < (k == C_FULL ? 30u : 100u)) {
                fprintf(stderr, "func_8003B5B4: path %s reached only %u times\n", nm[k], cov[k]);
                ok = 0;
            }
        }
        FT_CHECK(ok);
    }
    clear_scene();
}
