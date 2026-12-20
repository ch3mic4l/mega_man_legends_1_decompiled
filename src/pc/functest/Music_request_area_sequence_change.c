/* DATA-OK: test fixtures, not game data. The hex literals are hand-derived symbol offsets, table entries, indices and the expected values of the truth table. */
/* Equivalence test of `Music_request_area_sequence_change` (MATCHING since m7-swfix27) (src/main/game_80017618.c): the per-frame music hook of the area Stage_request_stage. Stage rung of
 * `build/pc/fncov/default.json` (the stop after Player_draw_prepare). The callee `Sound_request_mix_fade` runs for real (C); it is also what the hook entries point at.
 * The expectation comes from the original asm, read instruction by instruction (Music_request_area_sequence_change.s of the matching build's split). A = the byte Stage_request_stage,
 * E = the byte Stage_request_entry (both unsigned), S = the signed byte Game_stage, P = the signed byte D_800C1B61 (= Game_stage + 1), H = Stage_music_hooks[A] (a word), T = Music_area_sequence_tables[A],
 * U = Music_area_sequence_tables[S] (words, each a PS1 address of a halfword table, 0 = none):
 *
 *   - H nonzero: H is called with 1 (here only the game's own Sound_request_mix_fade, whose effect is the byte D_80098788 becoming the argument when it is 0);
 *   - then (A read again) need = T == 0, or the halfword id = T[E] is 0xFFFF, or the halfword U[P] differs from id (the compare is on the unsigned halfwords;
 *     U is used as it is, the tables are read at U + 2 * P with P signed);
 *   - need: Sound_request_mix_fade(0x10) (D_80098788 = 0x10 when it is 0), then D_80098958 |= 0x800. Not need: nothing else is written.
 *
 * Two independent expectations: (1) the truth table `fixtures` (predetermined rows with the literal final D_80098788 and D_80098958); (2) `model()`, the asm
 * over the same memory, run on a snapshot (state restored, then the C on the same input, then everything compared: the whole window of tables, the halfword
 * tables, the bytes named above, D_80098788 and D_80098958). For every fixture row the model must equal the literal row, and the C too. Random cases (seeded):
 * the indices of every sign and size (A, E unsigned bytes, S and P signed), the tables random, T and U zero, 0xFFFF entries, equal entries, the hook set or not.
 * Not reachable: a hook that changes Stage_request_stage (the second read of A is not told apart from the first); a hook other than Sound_request_mix_fade (the game's own other
 * hooks are asm). A U of 0 reads low RAM at 2 * P (P not negative), which only the NON_MATCHING C does as the original (the OR with the KSEG0 base).
 * Hand mutations of the C under test that this test fails are listed in the commit that added it. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "r4.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

void Music_request_area_sequence_change(void);
void Sound_request_mix_fade(u8 directions);

#define WIN_LO 0x00082100u /* the tables Music_area_sequence_tables (index S, signed bytes) and Stage_music_hooks (index A, 0..255) and their margins */
#define WIN_LEN 0x00000800u
#define HOOKTAB 0x000823A0u
#define STAGETAB 0x00082320u
#define O_A 0x000C356Eu
#define O_E 0x000C356Fu
#define O_S 0x000C1B60u /* Game_stage; P is the byte after it */
#define O_P 0x000C1B61u
#define O_B788 0x00098788u /* D_80098788 */
#define O_W958 0x00098958u /* D_80098958 */
#define TA 0x00124100u /* the table T points at: halfwords, indexed by the unsigned byte E (0..255) */
#define TS 0x00125100u /* the table U points at: indexed by the signed byte P */
#define TAB_LO 0x00124000u
#define TAB_LEN 0x00002000u
#define LOW_LEN 0x100u /* low RAM, read when U is 0 */
#define HOOKFN 0x0001D854u

static const Ps1FnEntry r4_e[] = {
    {PS1_KSEG0_BASE + HOOKFN, (void (*)(void))Sound_request_mix_fade},
};
static const char *const r4_n[] = {"Sound_request_mix_fade"};
static const Ps1FnTable r4_t = {r4_e, r4_n, 1, NULL, 0};

static u32 rng_state = 0x19C20u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static u32 rd32(u32 off) {
    u32 v;

    memcpy(&v, ps1ram + off, 4);
    return v;
}
static u32 rd16(u32 off) {
    u16 v;

    memcpy(&v, ps1ram + off, 2);
    return v;
}
static void wr32(u32 off, u32 v) {
    memcpy(ps1ram + off, &v, 4);
}
static void wr16(u32 off, u32 v) {
    u16 h = (u16)v;

    memcpy(ps1ram + off, &h, 2);
}

typedef struct {
    u8 win[WIN_LEN], tabs[TAB_LEN], low[LOW_LEN], a, e, s, p, b788;
    u32 w958;
} Img;

static void grab(Img *m) {
    memcpy(m->win, ps1ram + WIN_LO, WIN_LEN);
    memcpy(m->tabs, ps1ram + TAB_LO, TAB_LEN);
    memcpy(m->low, ps1ram, LOW_LEN);
    m->a = ps1ram[O_A];
    m->e = ps1ram[O_E];
    m->s = ps1ram[O_S];
    m->p = ps1ram[O_P];
    m->b788 = ps1ram[O_B788];
    m->w958 = rd32(O_W958);
}
static void put(const Img *m) {
    memcpy(ps1ram + WIN_LO, m->win, WIN_LEN);
    memcpy(ps1ram + TAB_LO, m->tabs, TAB_LEN);
    memcpy(ps1ram, m->low, LOW_LEN);
    ps1ram[O_A] = m->a;
    ps1ram[O_E] = m->e;
    ps1ram[O_S] = m->s;
    ps1ram[O_P] = m->p;
    ps1ram[O_B788] = m->b788;
    wr32(O_W958, m->w958);
}

typedef struct {
    int hook, t_zero, e_ffff, u_zero, equal, need;
} Path;

/* the asm */
static void model(Path *pth) {
    u32 a = ps1ram[O_A], h = rd32(HOOKTAB + 4 * a);
    s32 s = (s8)ps1ram[O_S], p = (s8)ps1ram[O_P];
    u32 t, id, u, e;
    int need = 0;

    if (h != 0) {
        pth->hook++;
        if (ps1ram[O_B788] == 0)
            ps1ram[O_B788] = 1; /* Sound_request_mix_fade(1) */
    }
    a = ps1ram[O_A];
    t = rd32(STAGETAB + 4 * a);
    e = ps1ram[O_E];
    if (t == 0) {
        need = 1;
        pth->t_zero++;
    } else {
        id = rd16(((t | PS1_KSEG0_BASE) & 0x1FFFFFu) + 2 * e);
        if (id == 0xFFFFu) {
            need = 1;
            pth->e_ffff++;
        } else {
            u = rd32(STAGETAB + 4 * (u32)s);
            pth->u_zero += u == 0;
            if (rd16((((u | PS1_KSEG0_BASE) & 0x1FFFFFu) + 2 * (u32)p) & 0x1FFFFFu) != id)
                need = 1;
            else
                pth->equal++;
        }
    }
    if (need) {
        pth->need++;
        if (ps1ram[O_B788] == 0)
            ps1ram[O_B788] = 0x10; /* Sound_request_mix_fade(0x10) */
        wr32(O_W958, rd32(O_W958) | 0x800u);
    }
}

typedef struct {
    u32 n_cases, n_hook, n_tzero, n_effff, n_uzero, n_equal, n_need, n_noneed, n_hook_noneed;
} Counts;
static Counts ct;
static unsigned fx_fail;

/* a literal row: the indices, which tables exist, the entries and the expected results */
typedef struct {
    const char *name;
    u8 a, e;
    s8 s, p;
    u8 hook;         /* 1: the hook entry of A is Sound_request_mix_fade */
    u8 t_ptr;        /* 0: T = 0, 1: T = TA */
    u8 u_ptr;        /* 0: U = 0, 1: U = TS (U != T's table, but separate memory) */
    u16 id;          /* T[E] */
    u16 uid;         /* U[P] */
    u8 b788_before;
    u32 w958_before;
    u8 b788_after;   /* expected */
    u32 w958_after;  /* expected */
} Fx;

static const Fx fixtures[] = {
    {.name = "T = 0: need; no hook: 0x10 requested, bit 0x800", .a = 3, .e = 0, .s = 1, .p = 0, .t_ptr = 0, .u_ptr = 1, .b788_before = 0, .w958_before = 0x100, .b788_after = 0x10, .w958_after = 0x900},
    {.name = "T = 0 with the hook: the hook sets 1 first, the request 0x10 does not override it", .a = 3, .e = 0, .s = 1, .p = 0, .hook = 1, .t_ptr = 0, .u_ptr = 1, .b788_before = 0,
     .w958_before = 0, .b788_after = 1, .w958_after = 0x800},
    {.name = "id 0xFFFF: need", .a = 4, .e = 7, .s = 2, .p = 5, .t_ptr = 1, .u_ptr = 1, .id = 0xFFFF, .uid = 0xFFFF, .b788_before = 0, .w958_before = 0, .b788_after = 0x10, .w958_after = 0x800},
    {.name = "id equal to U[P]: no need, nothing written", .a = 4, .e = 7, .s = 2, .p = 5, .t_ptr = 1, .u_ptr = 1, .id = 0x1234, .uid = 0x1234, .b788_before = 0, .w958_before = 0x55,
     .b788_after = 0, .w958_after = 0x55},
    {.name = "id differs from U[P]: need", .a = 4, .e = 7, .s = 2, .p = 5, .t_ptr = 1, .u_ptr = 1, .id = 0x1234, .uid = 0x1235, .b788_before = 0, .w958_before = 0x55, .b788_after = 0x10,
     .w958_after = 0x855},
    {.name = "no need with the hook: only the hook's 1", .a = 4, .e = 7, .s = 2, .p = 5, .hook = 1, .t_ptr = 1, .u_ptr = 1, .id = 0x0042, .uid = 0x0042, .b788_before = 0, .w958_before = 0x55,
     .b788_after = 1, .w958_after = 0x55},
    {.name = "no need, hook, D_80098788 already 5: stays 5", .a = 4, .e = 7, .s = 2, .p = 5, .hook = 1, .t_ptr = 1, .u_ptr = 1, .id = 0x0042, .uid = 0x0042, .b788_before = 5,
     .w958_before = 0, .b788_after = 5, .w958_after = 0},
    {.name = "need, D_80098788 already 5: stays 5, bit set", .a = 4, .e = 7, .s = 2, .p = 5, .t_ptr = 1, .u_ptr = 1, .id = 0x0042, .uid = 0x0043, .b788_before = 5, .w958_before = 0x800,
     .b788_after = 5, .w958_after = 0x800},
    {.name = "A = 0xFF, E = 0xFF (unsigned bytes), S = -1, P = -1 (signed): equal entries, no need", .a = 0xFF, .e = 0xFF, .s = -1, .p = -1, .t_ptr = 1, .u_ptr = 1, .id = 0x7001, .uid = 0x7001,
     .b788_before = 0, .w958_before = 0, .b788_after = 0, .w958_after = 0},
    {.name = "A = 0x80 (index 128, not -128): hook and need", .a = 0x80, .e = 0x80, .s = 0x7F, .p = -128, .hook = 1, .t_ptr = 1, .u_ptr = 1, .id = 0x0001, .uid = 0x0002, .b788_before = 0,
     .w958_before = 0, .b788_after = 1, .w958_after = 0x800},
    {.name = "U = 0, P = 0: reads low RAM at 0, which the table sets to the id: no need", .a = 6, .e = 9, .s = 3, .p = 0, .t_ptr = 1, .u_ptr = 0, .id = 0x5A5A, .uid = 0x5A5A, .b788_before = 0,
     .w958_before = 0, .b788_after = 0, .w958_after = 0},
    {.name = "U = 0, P = 4: low RAM at 8 differs: need", .a = 6, .e = 9, .s = 3, .p = 4, .t_ptr = 1, .u_ptr = 0, .id = 0x5A5A, .uid = 0x5A5B, .b788_before = 0, .w958_before = 0, .b788_after = 0x10,
     .w958_after = 0x800},
};

/* every byte of the window random, then the row's entries on top */
static void setup(const Fx *x) {
    u32 i, tbl_t, tbl_u;

    for (i = 0; i < WIN_LEN; i++)
        ps1ram[WIN_LO + i] = (u8)rng();
    for (i = 0; i < TAB_LEN; i++)
        ps1ram[TAB_LO + i] = (u8)rng();
    for (i = 0; i < LOW_LEN; i++)
        ps1ram[i] = (u8)rng();
    ps1ram[O_A] = x->a;
    ps1ram[O_E] = x->e;
    ps1ram[O_S] = (u8)x->s;
    ps1ram[O_P] = (u8)x->p;
    ps1ram[O_B788] = x->b788_before;
    wr32(O_W958, x->w958_before);
    tbl_t = x->t_ptr ? PS1_KSEG0_BASE + TA : 0;
    tbl_u = x->u_ptr ? PS1_KSEG0_BASE + TS : 0;
    wr32(STAGETAB + 4 * (u32)x->a, tbl_t);
    wr32(STAGETAB + 4 * (u32)(s32)x->s, tbl_u);
    wr32(HOOKTAB + 4 * (u32)x->a, x->hook ? PS1_KSEG0_BASE + HOOKFN : 0);
    if (x->t_ptr)
        wr16(TA + 2 * (u32)x->e, x->id);
    if (x->u_ptr)
        wr16(TS + 2 * (u32)(s32)x->p, x->uid);
    else if (x->p >= 0)
        wr16(2 * (u32)x->p, x->uid);
}

static void run_checked(const Fx *x, const char *what, int fixture) {
    static Img before, via_model, via_c;
    Path pth;
    const char *d = NULL;
    int ok;
    u32 k;

    memset(&pth, 0, sizeof(pth));
    grab(&before);
    model(&pth);
    grab(&via_model);
    put(&before);
    Music_request_area_sequence_change();
    grab(&via_c);
    ok = memcmp(&via_c, &via_model, sizeof(Img)) == 0;
    if (!ok) {
        for (k = 0; k < sizeof(Img); k++)
            if (((u8 *)&via_c)[k] != ((u8 *)&via_model)[k]) {
                d = "differs";
                break;
            }
        fprintf(stderr, "Music_request_area_sequence_change %s: the C and the model differ at image byte %u (b788 C 0x%X model 0x%X, w958 C 0x%X model 0x%X)\n", what, k, via_c.b788, via_model.b788, via_c.w958,
                via_model.w958);
    }
    FT_CHECK(ok);
    (void)d;
    if (fixture) {
        int r = via_model.b788 == x->b788_after && via_model.w958 == x->w958_after && via_c.b788 == x->b788_after && via_c.w958 == x->w958_after;

        if (!r) {
            fprintf(stderr, "Music_request_area_sequence_change fixture \"%s\": model b788 0x%X w958 0x%X, C b788 0x%X w958 0x%X, want 0x%X 0x%X\n", x->name, via_model.b788, via_model.w958, via_c.b788,
                    via_c.w958, x->b788_after, x->w958_after);
            fx_fail++;
        }
        FT_CHECK(r);
    } else {
        ct.n_cases++;
        ct.n_hook += pth.hook > 0;
        ct.n_tzero += pth.t_zero;
        ct.n_effff += pth.e_ffff;
        ct.n_uzero += pth.u_zero;
        ct.n_equal += pth.equal;
        ct.n_need += pth.need;
        ct.n_noneed += pth.need == 0;
        ct.n_hook_noneed += pth.hook > 0 && pth.need == 0;
    }
}

static void fx_run(const Fx *x) {
    setup(x);
    run_checked(x, x->name, 1);
}

static void run_case(void) {
    Fx x;
    u32 uz;
    char what[32];

    memset(&x, 0, sizeof(x));
    x.a = (u8)(rng() % 3 ? rng() % 0x20 : rng());
    x.e = (u8)(rng() % 3 ? rng() % 8 : rng());
    x.s = (s8)(rng() % 3 ? rng() % 0x20 : rng());
    x.p = (s8)(rng() % 3 ? rng() % 8 : rng());
    x.hook = rng() % 3 == 0;
    x.t_ptr = rng() % 5 != 0;
    x.u_ptr = rng() % 5 != 0;
    if (!x.u_ptr && x.p < 0)
        x.p = (s8)(rng() % 0x40); /* U = 0 reads low RAM at 2 * P: not below it */
    x.id = rng() % 4 ? (u16)(rng() % 3) : (u16)rng();
    x.uid = rng() % 2 ? x.id : (u16)(rng() % 3 ? rng() % 3 : rng());
    if (rng() % 6 == 0)
        x.id = 0xFFFF;
    x.b788_before = rng() % 3 == 0 ? (u8)rng() : 0;
    x.w958_before = (u32)rng();
    setup(&x);
    /* the stage table entry may equal 0 through an aliased entry (the hook table overlaps the stage table at index + 0x20): then P is read from low RAM */
    uz = rd32(STAGETAB + 4 * (u32)(s32)x.s);
    if (uz == 0 && (s8)ps1ram[O_P] < 0)
        ps1ram[O_P] = (u8)(rng() % 0x40);
    snprintf(what, sizeof(what), "random case %u", ct.n_cases);
    run_checked(&x, what, 0);
}

void functest_Music_request_area_sequence_change(void) {
    int i;
    static Img saved;

    grab(&saved);
    pc_r4_install(&r4_t);
    for (i = 0; i < (int)(sizeof(fixtures) / sizeof(fixtures[0])); i++)
        fx_run(&fixtures[i]);
    FT_CHECK(fx_fail == 0);
    for (i = 0; i < 6000; i++)
        run_case();
    FT_CHECK(ct.n_hook > 1000 && ct.n_tzero > 500 && ct.n_effff > 300 && ct.n_uzero > 100 && ct.n_equal > 500 && ct.n_need > 2000 && ct.n_noneed > 500 && ct.n_hook_noneed > 100);
    put(&saved);
    pc_r4_install(NULL);
}
