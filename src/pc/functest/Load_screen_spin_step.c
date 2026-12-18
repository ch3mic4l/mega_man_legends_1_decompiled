/* DATA-OK: synthetic points, corner indices, colour and page words, quads and ordering-table words.
 * Model: main/game_80017618/Load_screen_spin_step.s (796 bytes). b = scratchpad byte 0, step = (s8)Fade_ctl_counter, pic = (s8)Fade_ctl_substep; Frame_skip_draw_otag = 0 (word);
 * colour = word Load_screen_picture_colours[pic * 2 + ((step & 3) != 0)], page = word Load_screen_picture_pages[pic]; Load_screen_transform_points(0xA0, 0x78, pic == 1 ? 0 : step << 5,
 * (s16)(step * 200 + 0x100)); then ten 40-byte quads from Load_screen_quads + b * 400: tag word 0x09000000, word +4 = the colour, +0x16 = (+0x16 & 0x7F) | page,
 * +0xE = GetClut(0, 0x1F0), the corners (+8/+A, +0x10/+0x12, +0x18/+0x1A, +0x20/+0x22) = the x and y halfwords of Load_screen_points[idx] for the quad's four
 * index bytes of D_80082194, the quad linked into the word at +0x78 of the buffer D_80098934 points to (24-bit links, length bytes kept). Then the step
 * byte + 1 is stored; if it is >= 0x40 as s8: Fade_overlay_enable = 1 (halfword), Fade_ctl = 0, Fade_ctl_substep = 0, Fade_overlay_colour = 0xFF (halfword), Fade_ctl_step + 1.
 * The model makes the asm's calls itself (the real Load_screen_transform_points and GetClut, both pure on ps1ram), so the points come out the same only if the angle and
 * the scale agree; the whole RAM and scratchpad must equal the model's. The buffer byte is 0 or 1 (the game's two buffers: larger values make the quads
 * overlap Load_screen_points, which the asm and the C then read in different states). Model-only controls (each must differ from the asm on at least three
 * cases): the two colour words swapped, no turn for any picture, the scale step 100, corners 1 and 2 swapped, the page mask 0xFF, the link without the
 * 24-bit mask, the threshold 0x3F, Fade_ctl_step not incremented, Frame_skip_draw_otag left alone, the no-turn picture taken as 0.
 * The calls are also logged (doubles of Load_screen_transform_points and GetClut that forward to the real ones): the model's log and the function's must agree in
 * number, order, arguments and the state at each call (see log_call), so a call with an angle the sine table folds back, or one made twice, fails. */
#include "functest.h"
#include "runtime.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "psyq/libgpu.h"
#include <math.h>
#include <string.h>
void Load_screen_spin_step(void);
void Load_screen_transform_points(s16 cx, s16 cy, s16 angle, s16 scale);
void __real_Load_screen_transform_points(s16 cx, s16 cy, s16 angle, s16 scale);
u16 __real_GetClut(s32 x, s32 y);
u16 __wrap_GetClut(s32 x, s32 y);
_Static_assert(FT_SAME_TYPE(__real_Load_screen_transform_points, Load_screen_transform_points), "__real_Load_screen_transform_points vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_GetClut, GetClut), "__wrap_GetClut vs libgpu.h");
_Static_assert(FT_SAME_TYPE(__real_GetClut, GetClut), "__real_GetClut vs libgpu.h");
#define NFLAW 10
#define DB 0x120000u /* the display buffer D_80098934 points to */
#define SINE 0x92348u /* libgte's quarter-wave table (D_80092348): rsin / rcos read it, and it is zero in the test's RAM until filled */
static s16 sine[1025];
static u8 saved[PS1_RAM_SIZE], start_img[PS1_RAM_SIZE], expected[PS1_RAM_SIZE];
static u8 saved_s[PS1_SCRATCH_SIZE], start_s[PS1_SCRATCH_SIZE], expected_s[PS1_SCRATCH_SIZE];
static u32 rd32(u32 o) { u32 v; memcpy(&v, ps1ram + o, 4); return v; }
static u16 rd16(u32 o) { u16 v; memcpy(&v, ps1ram + o, 2); return v; }
static void wr32(u32 o, u32 v) { memcpy(ps1ram + o, &v, 4); }
static void wr16(u32 o, u16 v) { memcpy(ps1ram + o, &v, 2); }
/* the call log: the transform and the GetClut calls in order, each with its arguments and the state the asm has at the call (the buffer's quad set,
 * Load_screen_points, the bytes Fade_ctl..D_80098A77, Frame_skip_draw_otag, the OT head word, the buffer byte). At a GetClut call the current quad's tag keeps only its
 * length byte: the asm stores the whole word 0x09000000 there, the PC C only the length (setlen) until addPrim writes the link. */
#define NCALL 16
typedef struct {
    u32 kind; /* 1 Load_screen_transform_points, 2 GetClut */
    s32 a[4];
    u8 quads[400], pts[72], state[16];
    u32 w98810, ot_head, sb;
} FtCall;
typedef struct {
    unsigned n, cluts;
    FtCall c[NCALL];
} FtLog;
static FtLog want_log, got_log, *g_log; /* g_log NULL: the doubles only forward */
static void log_call(u32 kind, s32 a0, s32 a1, s32 a2, s32 a3) {
    FtCall *c;
    u32 b = g_scratch[0] & 1u;

    if (!g_log) return;
    if (g_log->n >= NCALL) { g_log->n++; return; }
    c = &g_log->c[g_log->n++];
    memset(c, 0, sizeof(*c));
    c->kind = kind;
    c->a[0] = a0; c->a[1] = a1; c->a[2] = a2; c->a[3] = a3;
    memcpy(c->quads, ps1ram + 0x98E70u + b * 400u, sizeof(c->quads));
    if (kind == 2 && g_log->cluts < 10) memset(c->quads + g_log->cluts * 40u, 0, 3); /* the current quad's link bits */
    memcpy(c->pts, ps1ram + 0x99190u, sizeof(c->pts));
    memcpy(c->state, ps1ram + 0x98A68u, sizeof(c->state));
    c->w98810 = rd32(0x98810);
    c->ot_head = rd32((rd32(0x98934) & PS1_RAM_MASK) + 0x78);
    c->sb = g_scratch[0];
    if (kind == 2) g_log->cluts++;
}
/* the doubles: Load_screen_transform_points (weakened in its unit's functest copy) and GetClut (ld --wrap) log, then run the real function */
void Load_screen_transform_points(s16 cx, s16 cy, s16 angle, s16 scale) {
    log_call(1, cx, cy, angle, scale);
    __real_Load_screen_transform_points(cx, cy, angle, scale);
}
u16 __wrap_GetClut(s32 x, s32 y) {
    log_call(2, x, y, 0, 0);
    return __real_GetClut(x, y);
}
static void log_start(FtLog *l) {
    memset(l, 0, sizeof(*l));
    g_log = l;
}
/* an OT tag word with its link replaced, through libgpu.h's accessor on a local copy (the link math is the header's, C6) */
static u32 tag_with_link(u32 w, u32 link) {
    setaddr(&w, link);
    return w;
}
/* the asm's loads, stores and calls on ps1ram; flaw 0 is the asm, 1.. the model-only controls */
static void model(unsigned flaw) {
    u32 b = g_scratch[0], q = 0x98E70u + b * 400u, col, page, db, ot, i, k;
    s32 step = (s8)ps1ram[0x98A6C], pic = (s8)ps1ram[0x98A6B];
    static const u32 corner[4] = {8, 0x10, 0x18, 0x20};
    u8 v;

    if (flaw != 9) wr32(0x98810, 0);
    col = rd32(0x97A60u + (u32)pic * 8u + ((((step & 3) != 0) ^ (flaw == 1)) ? 4u : 0u));
    page = rd32(0x97A78u + (u32)pic * 4u);
    if ((pic == (flaw == 10 ? 0 : 1)) || flaw == 2)
        Load_screen_transform_points(0xA0, 0x78, 0, (s16)(step * (flaw == 3 ? 100 : 200) + 0x100));
    else
        Load_screen_transform_points(0xA0, 0x78, (s16)(step * 32), (s16)(step * (flaw == 3 ? 100 : 200) + 0x100));
    for (i = 0; i < 10; i++, q += 40) {
        u16 tp = rd16(q + 0x16);
        wr32(q, 0x09000000u);
        wr32(q + 4, col);
        wr16(q + 0x16, (u16)((tp & (flaw == 5 ? 0xFF : 0x7F)) | page));
        wr16(q + 0xE, GetClut(0, 0x1F0));
        for (k = 0; k < 4; k++) {
            u32 kk = flaw == 4 && k == 1 ? 2 : flaw == 4 && k == 2 ? 1 : k;
            u32 idx = ps1ram[0x82194u + i * 4 + kk];
            wr16(q + corner[k], rd16(0x99190u + idx * 4));
            idx = ps1ram[0x82194u + i * 4 + kk];
            wr16(q + corner[k] + 2, rd16(0x99192u + idx * 4));
        }
        db = rd32(0x98934) & PS1_RAM_MASK;
        ot = rd32(db + 0x78);
        wr32(q, tag_with_link(rd32(q), ot) | (flaw == 6 ? ot >> 24 << 24 : 0)); /* flaw 6: the old head's top byte kept in the link */
        wr32(db + 0x78, tag_with_link(rd32(db + 0x78), PS1_KSEG0_BASE + q));
    }
    v = (u8)(ps1ram[0x98A6C] + 1);
    ps1ram[0x98A6C] = v;
    if ((s8)v >= (flaw == 7 ? 0x3F : 0x40)) {
        u8 a = ps1ram[0x98A6A];
        wr16(0x98A70, 1);
        ps1ram[0x98A68] = 0;
        ps1ram[0x98A6B] = 0;
        wr16(0x98A76, 0xFF);
        if (flaw != 8) ps1ram[0x98A6A] = (u8)(a + 1);
    }
}
static void reset(void) {
    memcpy(ps1ram, start_img, PS1_RAM_SIZE);
    memcpy(g_scratch, start_s, PS1_SCRATCH_SIZE);
}
static int same(void) {
    return memcmp(ps1ram, expected, PS1_RAM_SIZE) == 0 && memcmp(g_scratch, expected_s, PS1_SCRATCH_SIZE) == 0;
}
void functest_Load_screen_spin_step(void) {
    static const s8 steps[] = {0, 1, 2, 3, 4, 7, 0x3E, 0x3F, 0x40, 0x7F, -1, -100};
    static const s8 pics[] = {0, 1, 2, 3};
    unsigned st, pc, b, r, i, flaw, seen[NFLAW + 1] = {0};
    u32 s = 0x18534u;

#define RND() (s = s * 1664525u + 1013904223u, s >> 8)
    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    memcpy(saved_s, g_scratch, PS1_SCRATCH_SIZE);
    for (i = 0; i <= 1024; i++) sine[i] = (s16)lround(4096.0 * sin((double)i * 2.0 * M_PI / 4096.0));
    for (st = 0; st < sizeof(steps); st++) for (pc = 0; pc < 4; pc++) for (b = 0; b < 2; b++) for (r = 0; r < 2; r++) {
        memcpy(ps1ram, saved, PS1_RAM_SIZE);
        memcpy(g_scratch, saved_s, PS1_SCRATCH_SIZE);
        g_scratch[0] = (u8)b;
        memcpy(ps1ram + SINE, sine, sizeof(sine));
        for (i = 0; i < 18; i++) { wr16(0x8214Cu + i * 4, (u16)(0xA0 + (s32)(RND() % 401) - 200)); wr16(0x8214Eu + i * 4, (u16)(0x78 + (s32)(RND() % 301) - 150)); }
        for (i = 0; i < 40; i++) ps1ram[0x82194u + i] = (u8)(RND() % 18);
        for (i = 0; i < 0x18; i += 4) { u32 lo = RND(); wr32(0x97A60u + i, lo ^ (RND() << 24)); } /* the colour pairs, then the page words */
        for (i = 0; i < 0x10; i += 4) wr32(0x97A78u + i, RND() & (r ? 0xFFFFu : 0x1FFu));
        for (i = 0; i < 800; i++) ps1ram[0x98E70u + i] = (u8)RND(); /* both quad sets */
        for (i = 0; i < 72; i++) ps1ram[0x99190u + i] = (u8)RND();
        for (i = 0; i < 0x10; i++) ps1ram[0x98A68u + i] = (u8)RND();
        wr32(0x98810, RND() | 1);
        wr32(0x98934, PS1_KSEG0_BASE + DB);
        for (i = 0; i < 0x80; i++) ps1ram[DB + i] = (u8)RND();
        ps1ram[0x98A6C] = (u8)steps[st];
        ps1ram[0x98A6B] = (u8)pics[pc];
        memcpy(start_img, ps1ram, PS1_RAM_SIZE);
        memcpy(start_s, g_scratch, PS1_SCRATCH_SIZE);

        reset();
        log_start(&want_log);
        model(0);
        g_log = NULL;
        memcpy(expected, ps1ram, PS1_RAM_SIZE);
        memcpy(expected_s, g_scratch, PS1_SCRATCH_SIZE);
        FT_CHECK((expected[0x98A76] == 0xFF && expected[0x98A6B] == 0) || (s8)(steps[st] + 1) < 0x40);
        for (flaw = 1; flaw <= NFLAW; flaw++) {
            reset();
            model(flaw);
            if (!same()) seen[flaw]++;
        }
        reset();
        log_start(&got_log);
        Load_screen_spin_step();
        g_log = NULL;
        FT_CHECK(same());
        FT_CHECK(want_log.n == 11 && want_log.c[0].kind == 1); /* one transform, then ten GetClut */
        FT_CHECK(got_log.n == want_log.n);
        for (i = 0; i < want_log.n && i < NCALL; i++) FT_CHECK(memcmp(&got_log.c[i], &want_log.c[i], sizeof(FtCall)) == 0);
    }
    for (flaw = 1; flaw <= NFLAW; flaw++) FT_CHECK(seen[flaw] >= 3);
    memcpy(ps1ram, saved, PS1_RAM_SIZE);
    memcpy(g_scratch, saved_s, PS1_SCRATCH_SIZE);
#undef RND
}
