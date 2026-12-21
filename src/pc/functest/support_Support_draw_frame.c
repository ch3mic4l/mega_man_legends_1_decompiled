/* Equivalence test of the FUNCTIONAL `Support_draw_frame` of the SUPPORT overlay (src/ovl/support/support_screen.c; the C symbol of the PC build is support__Support_draw_frame): the SUPPORT
 * screen's draw. The expectation comes from the original asm, read instruction by instruction (Support_draw_frame.s of the matching build's split):
 *
 *   - four calls in this order: Support_call_handler_a, Support_call_handler_b, Support_draw_view, Support_draw_models. All four are C and run for real (Support_call_handler_a and Support_call_handler_b call the
 *     handler of the table Support_model_a_handlers for the byte Support_model_a_step and that of Support_model_b_handlers for Support_model_b_step, the test's tables lead to four test handlers registered with the R4 table;
 *     Support_draw_view calls Scene_view_draw in main, C and tested on its own; Support_draw_models hands main's Model_draw_jointed the two command buffers, 0x801EE000 then 0x801EE800). The test replaces
 *     Scene_view_draw and Model_draw_jointed by `ld --wrap` hooks (wraps.h) and the table handlers by registered test handlers; each of these five events records itself and moves the two inputs below,
 *     so that reading an input too early is seen. The hook for Scene_view_draw also records its four arguments (the asm of Support_draw_view loads
 *     a0 = the address 0x801DC214 and a1, a2, a3 from the words at 0x801DC224, 0x801DC228, 0x801DC22C) and each case checks them against distinct fixture words;
 *   - then, after the last call: b = the byte at scratchpad +0 (unsigned; only 0 or 1 in the game, the two buffers of Main_ordering_tables, so the cases use those), D = the word D_80098934 (the address of a display buffer), O = Main_ordering_tables + (b << 14) (bytes),
 *     H = O + 0x3FFC; the word at O keeps its top byte and takes the low 24 bits of the word at D + 0x80 (v1 = [O], v0 = [D + 0x80], [O] = v1 & 0xFF000000 | v0 & 0xFFFFFF);
 *     then the word at D + 0x80 is read AGAIN and keeps its top byte and takes the low 24 bits of H ([D + 0x80] = v0 & 0xFF000000 | H & 0xFFFFFF).
 *     That is `addPrims(entry, H, O)`: the first word of the buffer takes over the entry's old link and the entry now links to the buffer's last word.
 *
 * Two independent expectations per case: (1) `construct()` for the cases whose words do not overlap: the link fields by name (the old link of the entry moved into
 * O's tag, the entry's tag now H, every top byte and every other word unchanged); (2) `asm_model()`, the asm's loads and stores in order on a shadow image of the whole
 * of ps1ram, also for the overlapping cases (the entry is O itself or H itself, the buffer pointer variable is the entry). Neither calls the C. The whole RAM image
 * and the scratchpad are compared. The stand-ins' effects: each one writes a different (valid) buffer number and display buffer address, the last one writes the
 * case's; the C must use those. 11 model-only controls (a wrong shift, a wrong offset, a lost top byte, a wrong entry, the input read before the last call, a wrong order, a wrong handler in either dispatch, and
 * Scene_view_draw's arguments: the pointer from the wrong word, two scalars swapped, the last one zero)
 * are each rejected by the cases. */
#include "functest.h"

#include "common.h"
#include "gamehelpers.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "psyq/libgpu.h"
#include "r4.h"
#include "runtime.h"
#include "support.h"
#include "wraps.h"

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* the entry under test and the stand-in for the asm routine are what the overlay's header declares for Support_draw_frame / Support_draw_models (the PC build prefixes the overlay's symbols) */
void support__Support_draw_frame(void);
/* the production body: support__Support_draw_frame itself is a double now (FUNCTEST_OVL_DOUBLES, wraps.c) that calls the generic hook, which this test sets for its callees' events */
void __real_support__Support_draw_frame(void);
void support__Support_draw_models(void);
_Static_assert(FT_SAME_TYPE(support__Support_draw_frame, Support_draw_frame), "the draw: Support_draw_fn");
_Static_assert(FT_SAME_TYPE(support__Support_draw_models, Support_draw_models), "the draw's last routine: Support_draw_fn");
_Static_assert(FT_SAME_TYPE(support__Support_draw_frame, Support_draw_fn), "Support_draw_fn");

#define OFF_TAB 0x001DC19Cu /* Support_model_a_handlers: the handler table Support_call_handler_a reads (code addresses, one per value of the byte below) */
#define OFF_HSEL 0x001EE008u /* Support_model_a_step: its low byte selects the entry */
#define OFF_TABB 0x001DC1A8u /* Support_model_b_handlers: the table Support_call_handler_b reads: 12 bytes after the first one, so the two overlap (entry j of this one is entry j + 3 of the first) */
#define OFF_HSELB 0x001EE808u /* Support_model_b_step: its low byte selects the entry */
#define NTAB 262
#define OFF_VEC 0x001DC214u /* Support_view_focus_x: the first of the three words Support_draw_view hands Scene_view_draw by address (Support_view_focus_y, Support_view_focus_z follow) */
#define OFF_A1 0x001DC224u  /* Support_view_distance, Support_view_yaw, Support_view_pitch: the three words it hands by value (the asm loads a1, a2, a3 from them) */
#define OFF_A2 0x001DC228u
#define OFF_A3 0x001DC22Cu
#define OFF_PTR 0x00098934u /* D_80098934: the display buffer's address (a PS1 address) */
#define OFF_BIG 0x000A4D40u /* Main_ordering_tables: the big ordering tables, 0x4000 bytes a buffer */
#define ENTRY 0x80u         /* the display buffer's entry 4 (its ordering table starts at 0x70) */
#define HEAD 0x3FFCu

/* the layouts the C overlays on ps1ram (the PS1 build checks them in support.h; the PC build cannot take that form of offsetof as a constant, so here): the draw's ordering table
 * and the command record's fields (the records are the two command buffers at 0x801EE000 and 0x801EE800) */
_Static_assert(sizeof(SupDB) == 0x90 && offsetof(SupDB, ot) == 0x70 && offsetof(SupDB, ot[4]) == ENTRY, "SupDB: the display buffer's ordering table");
_Static_assert(sizeof(SupCmd) == 0x160 && offsetof(SupCmd, step) == 0x08 && offsetof(SupCmd, pos_x) == 0x14 && offsetof(SupCmd, fixed_pos_x) == 0x1C && offsetof(SupCmd, secondary_pos_x) == 0x2C &&
                   offsetof(SupCmd, secondary_fixed_pos_x) == 0x34 && offsetof(SupCmd, rotation_x) == 0x54 && offsetof(SupCmd, scale_xy) == 0x158 && offsetof(SupCmd, scale_z_colour) == 0x15C,
               "SupCmd: the command record");

static u8 base[PS1_RAM_SIZE];
static u8 shadow[PS1_RAM_SIZE];
static u8 sc_before[PS1_SCRATCH_SIZE];
static u8 sc_want[PS1_SCRATCH_SIZE];

static u32 rd32(const u8 *img, u32 off) {
    u32 v;
    memcpy(&v, img + off, 4);
    return v;
}
static void wr32(u8 *img, u32 off, u32 v) {
    memcpy(img + off, &v, 4);
}

static unsigned g_wrong; /* the model-only controls: 0 = the asm */

typedef struct {
    u32 tag;
    u8 buf;     /* the scratchpad byte after the last stand-in */
    u32 db;     /* the buffer address (an offset into ps1ram) after the last stand-in */
    u32 words[2]; /* the entry's word and the first word of the table: random fixtures */
    u8 sel, selb; /* the two handler selector bytes */
    u8 rot, ha, hb; /* the table's rotation, the handlers forced at the two selected entries */
} Case;

/* what the stand-ins do: they log their number and write poison (the other valid buffer, case->buf ^ 1, and a distinct display buffer per call); the last one writes the case's values.
 * The poison selector stays in the two-table extent (include/support.h), so an early read forms only in-object addresses and the final compare catches it */
static const Case *cur;
static int log_n;
static int log_v[8];
static const u32 POISON_DB[4] = {0x00190000u, 0x001A0000u, 0x001B0000u, 0x001C0000u};

static void put_inputs(u8 b, u32 db) {
    g_scratch[0] = b;
    wr32(ps1ram, OFF_PTR, PS1_KSEG0_BASE | db);
}
static void standin(int k) {
    log_v[log_n++] = k;
    if (k < 5)
        put_inputs((u8)(cur->buf ^ 1), POISON_DB[k - 1]);
    else
        put_inputs(cur->buf, cur->db);
}
/* Support_call_handler_a and Support_call_handler_b are C now and run for real: each calls the table's handler for its selector byte (Support_model_a_step, Support_model_b_step) with its command buffer's address; the
 * four test handlers below are what the tables' entries (fake addresses of main's range, registered with the R4 table) lead to. Each is the first or the second call of the
 * sequence (the stand-in number is the count of handler calls so far) and checks its argument. */
static int bad_arg;
static int hid[2]; /* which handler ran in the first and in the second dispatch: 0..3, or -1 */
static int hn;
static void handler(int k, void *cmd) {
    if (cmd != (void *)(ps1ram + (hn == 0 ? 0x1EE000u : 0x1EE800u)))
        bad_arg++;
    if (hn < 2)
        hid[hn] = k;
    hn++;
    standin(hn);
}
/* the registered handlers have exactly the tables' call type, which the overlay calls through (SupCmdFn, support.h) */
static void h0(void *c) { handler(0, c); }
static void h1(void *c) { handler(1, c); }
static void h2(void *c) { handler(2, c); }
static void h3(void *c) { handler(3, c); }
_Static_assert(FT_SAME_TYPE(h0, SupCmdFn) && FT_SAME_TYPE(h1, SupCmdFn) && FT_SAME_TYPE(h2, SupCmdFn) && FT_SAME_TYPE(h3, SupCmdFn), "the registered handlers: SupCmdFn");
#define HADDR(n) (PS1_KSEG0_BASE + 0x11000u + 0x100u * (n))
static const Ps1FnEntry r4_e[] = {
    {HADDR(0), (void (*)(void))h0}, /* the R4 table stores every entry as void(void): the call goes through SupCmdFn again (PS1_FN) */
    {HADDR(1), (void (*)(void))h1},
    {HADDR(2), (void (*)(void))h2},
    {HADDR(3), (void (*)(void))h3},
};
static const char *const r4_n[] = {"h0", "h1", "h2", "h3"};
static const Ps1FnTable r4_t = {r4_e, r4_n, 4, NULL, 0};
/* the callee of Support_draw_view, which is C and runs for real (a main function, MATCHING C, no test of its own; here an `ld --wrap` hook, wraps.h, replaces it
 * so that the call's interface is what this test observes): it records its pointer and its three scalars */
static struct {
    int n;
    s32 *vec;
    s32 a1, a2, a3;
} f23728;
static void stand_in_80023728(s32 *vec, s32 a1, s32 a2, s32 a3) {
    f23728.n++;
    f23728.vec = vec;
    f23728.a1 = a1;
    f23728.a2 = a2;
    f23728.a3 = a3;
    standin(3);
}
/* Support_draw_models is C and runs for real: it hands main's Model_draw_jointed the two command buffers, in this order. The generic hook is the double of that callee: the fourth and fifth events of the sequence */
static int hook_n;
static long long gen_hook(int kind, long long a, long long b, long long c) {
    (void)b;
    (void)c;
    if (kind != FTG_28F90) {
        bad_arg += 1000; /* a call that is not in the description */
        return 0;
    }
    if ((const u8 *)(intptr_t)a != ps1ram + (hook_n == 0 ? 0x1EE000u : 0x1EE800u))
        bad_arg++;
    hook_n++;
    standin(3 + hook_n);
    return 0;
}
_Static_assert(FT_SAME_TYPE(*ft_hook_Scene_view_draw, Scene_view_draw), "the hook has the shared declaration of Scene_view_draw");
_Static_assert(FT_SAME_TYPE(stand_in_80023728, Scene_view_draw), "the stand-in has the shared declaration of Scene_view_draw");

/* the asm after the calls, on the image */
static void asm_model(u8 *img, const u8 *sc, u8 *scout, int early) {
    u32 b = sc[0], d, o, h, v1, v0; /* PS1-layout: sc is the scratch window; byte 0 */

    (void)scout;
    if (g_wrong == 5 && early)
        b ^= 1; /* the input read after the fourth event only (before the last): the poison selector, the other valid buffer */
    d = rd32(img, OFF_PTR) & 0x1FFFFFFFu;
    o = OFF_BIG + (b << (g_wrong == 1 ? 13 : 14));
    h = o + (g_wrong == 2 ? 0x3FF8u : HEAD);
    v1 = rd32(img, o);
    v0 = rd32(img, d + (g_wrong == 4 ? 0x7Cu : ENTRY));
    wr32(img, o, (g_wrong == 3 ? 0 : (v1 & ~(u32)PSX_TAG_ADDR_MASK)) | (v0 & (u32)PSX_TAG_ADDR_MASK));
    v0 = rd32(img, d + ENTRY);
    wr32(img, d + ENTRY, (v0 & ~(u32)PSX_TAG_ADDR_MASK) | (h & (u32)PSX_TAG_ADDR_MASK));
}

/* the same effect by the description, for the cases whose words do not overlap */
static void construct(u8 *img, u8 b, u32 d) {
    u32 o = OFF_BIG + ((u32)b << 14), h = o + 0x3FFC;
    u32 old_link = rd32(img, d + ENTRY) & (u32)PSX_TAG_ADDR_MASK;
    u32 tag_top = rd32(img, o) & ~(u32)PSX_TAG_ADDR_MASK, entry_top = rd32(img, d + ENTRY) & ~(u32)PSX_TAG_ADDR_MASK;

    wr32(img, o, tag_top | old_link);
    wr32(img, d + ENTRY, entry_top | h);
}

static int overlap(u8 b, u32 d) {
    u32 o = OFF_BIG + ((u32)b << 14), h = o + HEAD, e = d + ENTRY;

    return e == o || e == h || OFF_PTR == o || OFF_PTR == e || OFF_PTR == h || (o >= OFF_PTR - 3 && o <= OFF_PTR + 3) || (e >= OFF_PTR - 3 && e <= OFF_PTR + 3) ||
           (h >= OFF_PTR - 3 && h <= OFF_PTR + 3) || (e + 3 >= o && e <= o + 3) || (e + 3 >= h && e <= h + 3);
}

static unsigned g_cases, g_overlap, g_constructed;
static int tabidx[NTAB];

static u32 fixture(const Case *c, int k) {
    return 0xC0DE0000u + (c->tag << 4) + (u32)k;
}

static int run_case(const Case *c, int controls) {
    u32 o = OFF_BIG + ((u32)c->buf << 14), h = o + HEAD;
    u8 mid_sc[PS1_SCRATCH_SIZE];
    int ok = 1, k;

    memcpy(ps1ram, base, PS1_RAM_SIZE);
    memset(g_scratch, 0x5A, PS1_SCRATCH_SIZE);
    g_scratch[PS1_SCRATCH_SIZE - 1] = (u8)c->tag;
    wr32(ps1ram, c->db + ENTRY, c->words[0]);
    wr32(ps1ram, o, c->words[1]);
    wr32(ps1ram, h, c->words[1] ^ 0x5A5A5A5Au);
    for (k = 0; k < NTAB; k++)
        tabidx[k] = (k + (int)c->rot) & 3; /* entry j leads to handler (j + rot) & 3, so a neighbouring entry runs another one */
    tabidx[c->sel] = c->ha & 3;
    tabidx[c->selb + 3] = c->selb + 3 == c->sel ? (c->ha & 3) : (c->hb & 3); /* the tables overlap: one entry can be both */
    for (k = 0; k < NTAB; k++)
        wr32(ps1ram, OFF_TAB + 4u * (u32)k, HADDR((u32)tabidx[k]));
    wr32(ps1ram, OFF_HSEL, 0xA5A5A500u | c->sel);
    wr32(ps1ram, OFF_HSELB, 0x5A5A5A00u | c->selb);
    /* Scene_view_draw's inputs: the words Support_view_focus_x ... Support_view_pitch, all different from each other and from case to case. They lie inside the handler table (entries 30..36): add() keeps the
     * selectors away from those entries, and these words are written after the table */
    for (k = 0; k < 7; k++)
        wr32(ps1ram, OFF_VEC + 4u * (u32)k, fixture(c, k));
    put_inputs((u8)(c->buf ^ 1), POISON_DB[0]);
    memcpy(sc_before, g_scratch, PS1_SCRATCH_SIZE);

    /* the model: the stand-ins' final inputs on the image, then the asm */
    memcpy(shadow, ps1ram, PS1_RAM_SIZE);
    memcpy(mid_sc, g_scratch, PS1_SCRATCH_SIZE);
    mid_sc[0] = c->buf;
    wr32(shadow, OFF_PTR, PS1_KSEG0_BASE | c->db);
    asm_model(shadow, mid_sc, sc_want, controls);
    memcpy(sc_want, mid_sc, PS1_SCRATCH_SIZE);

    if (!controls && !overlap(c->buf, c->db)) {
        static u8 img2[PS1_RAM_SIZE];

        memcpy(img2, ps1ram, PS1_RAM_SIZE);
        wr32(img2, OFF_PTR, PS1_KSEG0_BASE | c->db);
        construct(img2, c->buf, c->db);
        if (memcmp(img2, shadow, PS1_RAM_SIZE) != 0) {
            fprintf(stderr, "support Support_draw_frame: case %u: the construction and the asm model differ\n", c->tag);
            ok = 0;
        }
        g_constructed++;
    }

    cur = c;
    log_n = 0;
    hid[0] = hid[1] = -1;
    hn = 0;
    hook_n = 0;
    bad_arg = 0;
    memset(&f23728, 0, sizeof(f23728));
    ft_gen_hook = gen_hook;
    __real_support__Support_draw_frame();
    ft_gen_hook = NULL;
    if (log_n != 5 || hook_n != 2 || bad_arg != 0 || hid[0] != tabidx[c->sel + (g_wrong == 7 ? 1 : 0)] || hid[1] != tabidx[c->selb + 3 + (g_wrong == 8 ? 1 : 0)])
        ok = 0;
    /* Scene_view_draw's arguments, from the asm of Support_draw_view: a0 = the address 0x801DC214, a1, a2, a3 = the words at 0x801DC224, 0x801DC228, 0x801DC22C (as the fixtures above set them).
     * The controls are expectations of the wrong shape: the pointer taken from Support_view_distance, a1 and a2 swapped, a3 zero. */
    {
        u32 exp_a1 = fixture(c, g_wrong == 10 ? 5 : 4), exp_a2 = fixture(c, g_wrong == 10 ? 4 : 5), exp_a3 = g_wrong == 11 ? 0 : fixture(c, 6);
        const s32 *exp_vec = (const s32 *)(ps1ram + (g_wrong == 9 ? OFF_A1 : OFF_VEC));

        if (f23728.n != 1 || f23728.vec != exp_vec || (u32)f23728.a1 != exp_a1 || (u32)f23728.a2 != exp_a2 || (u32)f23728.a3 != exp_a3)
            ok = 0;
    }
    for (k = 0; k < log_n && k < 5; k++)
        if (log_v[k] != (g_wrong == 6 && k < 2 ? 2 - k : k + 1))
            ok = 0;
    if (memcmp(ps1ram, shadow, PS1_RAM_SIZE) != 0 || memcmp(g_scratch, sc_want, PS1_SCRATCH_SIZE) != 0)
        ok = 0;
    if (!ok && !controls)
        fprintf(stderr, "support Support_draw_frame: case %u (buf %u db 0x%X): failed\n", c->tag, c->buf, c->db);
    return ok;
}

#define MAXCASE 4000
static Case cases[MAXCASE];
static unsigned ncase;
static u32 seed = 0x12345u;
static u32 rnd(void) {
    seed = seed * 1664525u + 1013904223u;
    return seed >> 8;
}

static void add(u8 buf, u32 db) {
    Case *c = &cases[ncase];

    c->buf = buf;
    c->db = db;
    c->words[0] = (rnd() << 8) ^ rnd();
    c->words[1] = (rnd() << 8) ^ rnd();
    c->sel = (u8)rnd();
    c->selb = (u8)rnd();
    if (c->sel >= 30 && c->sel <= 36)
        c->sel = (u8)(c->sel + 10); /* entries 30..36 of the table are Scene_view_draw's input words */
    if (c->selb + 3 >= 30 && c->selb + 3 <= 36)
        c->selb = (u8)(c->selb + 10);
    if (((ncase + 1) & 7u) == 0 && c->sel >= 3)
        c->selb = (u8)(c->sel - 3); /* the same table entry for both */
    c->rot = (u8)rnd();
    c->ha = (u8)rnd();
    c->hb = (u8)rnd();
    c->tag = ++ncase;
}

void functest_support_Support_draw_frame(void) {
    /* the real buffer numbers only: Main_ordering_tables is two tables of 0x1000 words (include/support.h), and the scratchpad byte 0 is only ever 0
     * (Game_system_init) or toggled by `^= 1` (the frame loops), so 1 is the last valid index: its head H = Main_ordering_tables[0x1FFF] is the object's last word */
    static const u8 BUFS[] = {0, 1};
    static u8 keep[PS1_RAM_SIZE], keep_sc[PS1_SCRATCH_SIZE];
    unsigned i, j, w, bad = 0;

    memcpy(keep, ps1ram, PS1_RAM_SIZE);
    memcpy(keep_sc, g_scratch, PS1_SCRATCH_SIZE);
    ft_hook_Scene_view_draw = stand_in_80023728;
    for (i = 0; i < PS1_RAM_SIZE; i++)
        base[i] = (u8)(rnd() >> 3);
    /* the real display buffers (0x800C0C48, and the second 0x90 after), the odd addresses, and a spread over the image */
    for (i = 0; i < sizeof(BUFS); i++) {
        add(BUFS[i], 0x000C0C48u);
        add(BUFS[i], 0x000C0C48u + 0x90u);
        for (j = 0; j < 180; j++)
            add(BUFS[i], 0x00100000u + (rnd() & 0x7FFF0u));
    }
    /* the overlapping words: the entry is the table's first word or last word, the buffer pointer variable is the entry, the table or the head sits on the variable */
    for (i = 0; i < 2 * sizeof(BUFS); i++) { /* each placement twice (other words and selectors): two buffers only, so twice the old rounds */
        u32 o = OFF_BIG + ((u32)BUFS[i % sizeof(BUFS)] << 14);

        add(BUFS[i % sizeof(BUFS)], o - ENTRY);
        add(BUFS[i % sizeof(BUFS)], o + HEAD - ENTRY); /* for buffer 1: the entry is the last word of the whole object, Main_ordering_tables[0x1FFF] */
        add(BUFS[i % sizeof(BUFS)], OFF_PTR - ENTRY);
        add(BUFS[i % sizeof(BUFS)], o - ENTRY + 4u);
        add(BUFS[i % sizeof(BUFS)], o + HEAD - ENTRY - 4u);
    }
    FT_CHECK(ncase <= MAXCASE);

    pc_r4_install(&r4_t);
    for (w = 1; w <= 11; w++) {
        unsigned rejected = 0;

        for (i = 0; i < ncase && (!rejected || getenv("FT_COUNTS") != NULL); i++) {
            g_wrong = w;
            if (!run_case(&cases[i], 1))
                rejected++;
            g_wrong = 0;
        }
        if (getenv("FT_COUNTS") != NULL)
            fprintf(stderr, "support Support_draw_frame: wrong model %u rejected in %u of %u cases\n", w, rejected, ncase);
        if (rejected == 0)
            fprintf(stderr, "support Support_draw_frame: the wrong model %u is not rejected\n", w);
        FT_CHECK(rejected > 0);
    }
    for (i = 0; i < ncase; i++) {
        g_cases++;
        if (!run_case(&cases[i], 0))
            bad++;
    }
    FT_CHECK(bad == 0);
    for (i = 0; i < ncase; i++)
        if (overlap(cases[i].buf, cases[i].db))
            g_overlap++;
    pc_r4_install(NULL);
    ft_hook_Scene_view_draw = NULL;
    memcpy(ps1ram, keep, PS1_RAM_SIZE);
    memcpy(g_scratch, keep_sc, PS1_SCRATCH_SIZE);
    if (getenv("FT_COUNTS") != NULL)
        fprintf(stderr, "support Support_draw_frame: %u cases (%u constructed, %u overlapping)\n", g_cases, g_constructed, g_overlap);
    FT_CHECK(g_constructed > 300 && g_overlap > 10);
}
