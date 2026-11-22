/* DATA-OK: test fixtures, not game data. The hex literals are hand-derived layout offsets, scratchpad offsets, GTE command words and masks of the asm.
 * Shared by the equivalence tests of the five renderers of src/main/game_8001F23C.c whose primitive link was fixed to the asm's whole-word stores (pattern T of the
 * ptrorder audit): Model_draw_jointed_block, Model_draw_billboard, Mesh_draw_textured, Shadow_draw_queued_quad and Effect_draw_queued_sprites. The stage21 fixture rule, in one place:
 *   - an image is every byte the function can touch (the regions a test lists: the ordering table and primitive buffer, the input records, the scratchpad, the tables it
 *     reads), taken before the call, after the asm model, after the C, plus all 64 GTE registers; and everything outside the regions (the 2 MiB of `ps1ram`, the whole
 *     scratchpad) must equal the snapshot after both;
 *   - a literal image is built by the test from the row's own numbers (the closed-form GTE of meshtest.h plus `RtSpec` below: DPCS and MVMVA on top of it, written from
 *     psx-spx, never calling the C or the model): the snapshot plus the words each drawn primitive changes, so every colour, uv, corner and link word is named;
 *   - the model is the asm, instruction by instruction, over the same memory and the GTE interface; it runs on the snapshot, everything is restored, the C runs on the
 *     same input, and model, C and literal image must be equal;
 *   - controls: the collateral store (a stray byte applied alike to both results: they agree with each other, the literal image must reject them), the old-form control
 *     (`setlen`/`addPrim`: the model with RT_MUT_OLD must differ from the literal image exactly on a dirty row with a link), and one model mutation per store the test lists
 *     (the model with that store deleted must differ from the literal image in at least one row: the runner catches a missing colour, uv or corner store);
 *   - bounded seeded random sweeps compare model and C only (no literal image). */
#ifndef RENDTEST_H
#define RENDTEST_H

#include "linktest.h"
#include "meshtest.h"

#define RT_SP 0x40000000u /* region / image address marker: a scratchpad offset */
#define RT_MAXREG 12
#define RT_IMG_MAX 0x4000u
#define RT_MAXMUT 64
#define RT_MUT_OLD 1

typedef struct {
    const char *name;
    u32 addr; /* a `ps1ram` offset, or RT_SP | a scratchpad offset */
    u32 len;
} RtReg;
typedef struct {
    u8 b[RT_IMG_MAX];
    u32 gte[64];
} RtImg;

static const RtReg *rt_regs;
static int rt_nregs;
static unsigned rt_fail;               /* literal-comparison and builder failures */
static int rt_oob;                     /* a model store would leave its region: the case is dropped */
static int rt_mut;                     /* the model's active mutation (0 = the asm as it is) */
static u32 rt_caught[RT_MAXMUT];       /* rows in which mutation k changed the image */
static u32 rt_oldcaught, rt_oldclean;  /* dirty rows with a link that told the old form apart / clean rows where it equalled */
static u32 rt_oob_count;

static inline void rt_use(const RtReg *r, int n) {
    u32 k, tot = 0;

    rt_regs = r;
    rt_nregs = n;
    for (k = 0; k < (u32)n; k++)
        tot += r[k].len;
    FT_CHECK(tot <= RT_IMG_MAX);
}
static inline u8 *rt_host(u32 addr) {
    return (addr & RT_SP) ? g_scratch + (addr & ~RT_SP) : ps1ram + addr;
}
static inline void rt_grab(RtImg *m) {
    u32 o = 0;
    int k;

    for (k = 0; k < rt_nregs; k++) {
        memcpy(m->b + o, rt_host(rt_regs[k].addr), rt_regs[k].len);
        o += rt_regs[k].len;
    }
    pc_gte_get_regs(m->gte);
}
static inline void rt_put(const RtImg *m) {
    u32 o = 0;
    int k;

    for (k = 0; k < rt_nregs; k++) {
        memcpy(rt_host(rt_regs[k].addr), m->b + o, rt_regs[k].len);
        o += rt_regs[k].len;
    }
    pc_gte_set_regs(m->gte);
}
/* the bytes of `addr` (n of them) inside the image; an address outside every region is a builder failure */
static inline u8 *rt_at(RtImg *m, u32 addr, u32 n) {
    static u8 dummy[16];
    u32 o = 0;
    int k;

    for (k = 0; k < rt_nregs; k++) {
        if (addr >= rt_regs[k].addr && addr + n <= rt_regs[k].addr + rt_regs[k].len)
            return m->b + o + (addr - rt_regs[k].addr);
        o += rt_regs[k].len;
    }
    fprintf(stderr, "builder: address 0x%X (+%u) lies in no region\n", addr, n);
    rt_fail++;
    return dummy;
}
static inline u32 rt_r32(RtImg *m, u32 a) {
    u32 v;

    memcpy(&v, rt_at(m, a, 4), 4);
    return v;
}
static inline u32 rt_r16(RtImg *m, u32 a) {
    u16 v;

    memcpy(&v, rt_at(m, a, 2), 2);
    return v;
}
static inline void rt_w32(RtImg *m, u32 a, u32 v) {
    memcpy(rt_at(m, a, 4), &v, 4);
}
static inline void rt_w16(RtImg *m, u32 a, u32 v) {
    u16 h = (u16)v;

    memcpy(rt_at(m, a, 2), &h, 2);
}
static inline void rt_w8(RtImg *m, u32 a, u32 v) {
    *rt_at(m, a, 1) = (u8)v;
}
static inline u32 rt_total(void) {
    u32 k, t = 0;

    for (k = 0; k < (u32)rt_nregs; k++)
        t += rt_regs[k].len;
    return t;
}

static inline const char *rt_diff(const RtImg *a, const RtImg *b) {
    static char buf[96];
    u32 o = 0, k;
    int r;

    for (r = 0; r < rt_nregs; r++) {
        for (k = 0; k < rt_regs[r].len; k++)
            if (a->b[o + k] != b->b[o + k]) {
                snprintf(buf, sizeof(buf), "%s +0x%X (0x%X: 0x%02X vs 0x%02X)", rt_regs[r].name, k, rt_regs[r].addr + k, a->b[o + k], b->b[o + k]);
                return buf;
            }
        o += rt_regs[r].len;
    }
    for (k = 0; k < 64; k++)
        if (a->gte[k] != b->gte[k]) {
            snprintf(buf, sizeof(buf), "GTE register %u (0x%08X vs 0x%08X)", k, a->gte[k], b->gte[k]);
            return buf;
        }
    return NULL;
}

/* ---- the whole of `ps1ram` and the scratchpad outside the regions: snapshotted once per test (the scenes write only into the regions), compared after every case ---- */
static u8 rt_ram_snap[PS1_RAM_SIZE], rt_spad_snap[PS1_SCRATCH_SIZE];

static inline void rt_snap_outside(void) {
    memcpy(rt_ram_snap, ps1ram, PS1_RAM_SIZE);
    memcpy(rt_spad_snap, g_scratch, PS1_SCRATCH_SIZE);
}
/* 1 when every byte of one address space (sp: the scratchpad) outside the regions (sorted by address in each space) equals the snapshot */
static inline int rt_gaps_same(const u8 *snap, const u8 *live, u32 size, int sp, const char *what, const char *which) {
    u32 pos = 0, k;
    int r;

    for (r = 0; r <= rt_nregs; r++) {
        u32 end = size, next = size;

        if (r < rt_nregs) {
            if (((rt_regs[r].addr & RT_SP) != 0) != (sp != 0))
                continue;
            end = rt_regs[r].addr & ~RT_SP;
            next = end + rt_regs[r].len;
        }
        if (end > pos && memcmp(snap + pos, live + pos, end - pos) != 0) {
            for (k = pos; k < end; k++)
                if (snap[k] != live[k]) {
                    fprintf(stderr, "%s: %s wrote outside the regions at %s 0x%X\n", what, which, sp ? "scratchpad" : "ps1ram", k);
                    break;
                }
            return 0;
        }
        pos = next;
    }
    return 1;
}
static inline int rt_outside_same(const char *what, const char *which) {
    int a = rt_gaps_same(rt_ram_snap, ps1ram, PS1_RAM_SIZE, 0, what, which);
    int b = rt_gaps_same(rt_spad_snap, g_scratch, PS1_SCRATCH_SIZE, 1, what, which);

    return a && b;
}

/* ---- the model's memory interface (PS1 addresses as the asm has them; the scratchpad by offset) ---- */
static inline u32 mr32(u32 a) {
    return mt_rd32(ps1ram + (a & 0x1FFFFFu));
}
static inline u32 mr16(u32 a) { /* lhu */
    u16 h;

    memcpy(&h, ps1ram + (a & 0x1FFFFFu), 2);
    return h;
}
static inline s32 mr16s(u32 a) { /* lh */
    return (s16)mr16(a);
}
static inline u32 mr8(u32 a) {
    return ps1ram[a & 0x1FFFFFu];
}
static inline void mw32(u32 a, u32 v) {
    mt_wr32(ps1ram + (a & 0x1FFFFFu), 0, v);
}
static inline void mw16(u32 a, u32 v) {
    mt_wr16(ps1ram + (a & 0x1FFFFFu), 0, v);
}
static inline void mw8(u32 a, u32 v) {
    ps1ram[a & 0x1FFFFFu] = (u8)v;
}
static inline u32 sr32(u32 off) {
    return mt_rd32(g_scratch + off);
}
static inline u32 sr16(u32 off) {
    u16 h;

    memcpy(&h, g_scratch + off, 2);
    return h;
}
static inline void sw32(u32 off, u32 v) {
    mt_wr32(g_scratch, off, v);
}
static inline void sw16(u32 off, u32 v) {
    mt_wr16(g_scratch, off, v);
}
/* lwc2 / swc2 at a PS1 address (ps1ram) or a scratchpad offset */
static inline void m_lwc2(u32 n, u32 a) {
    pc_gte_lwc2(n, ps1ram + (a & 0x1FFFFFu));
}
static inline void m_swc2(u32 n, u32 a) {
    pc_gte_swc2(n, ps1ram + (a & 0x1FFFFFu));
}
static inline void s_lwc2(u32 n, u32 off) {
    pc_gte_lwc2(n, g_scratch + off);
}
static inline void s_swc2(u32 n, u32 off) {
    pc_gte_swc2(n, g_scratch + off);
}
/* the model's stack words: swc2 into / lwc2 from a local word */
static inline u32 l_swc2(u32 n) {
    u32 v = 0;

    pc_gte_swc2(n, &v);
    return v;
}

/* the asm's link: the tag word of `tagp` first, = length << 24 | the slot's old word, then the slot = the link's low 24 bits (the top byte cleared). With RT_MUT_OLD the
 * old `setlen` / `addPrim` form instead (the tag keeps exactly `len` over the slot's 24-bit link, the slot keeps its own top byte) */
static inline void rt_link(u32 slot, u32 tagp, u32 linkp, u32 len) {
    u32 old = mr32(slot);

    if (rt_mut == RT_MUT_OLD) {
        mw32(tagp, (len << 24) | (old & 0xFFFFFFu));
        mw32(slot, (linkp & 0xFFFFFFu) | (old & 0xFF000000u));
    } else {
        mw32(tagp, (len << 24) | old);
        mw32(slot, linkp & 0xFFFFFFu);
    }
}
/* the model's guard: an ordering-table slot address must lie in the window's table, a primitive in its buffer; else the case is dropped */
static inline int rt_slot_ok(u32 slot) {
    u32 o = slot & 0x1FFFFFu;

    return o >= LT_WIN && o < LT_WIN + LT_OT_LEN && (o & 3) == 0;
}
static inline int rt_prim_ok(u32 p, u32 n) {
    u32 o = p & 0x1FFFFFu;

    return o >= LT_PRIM && o + n <= LT_PRIM + LT_PRIM_LEN;
}

/* the GTE command words the asm has (read off the disassembly) */
#define RT_RTPS MT_RTPS
#define RT_RTPT MT_RTPT
#define RT_NCLIP MT_NCLIP
#define RT_AVSZ3 MT_AVSZ3
#define RT_AVSZ4 MT_AVSZ4
#define RT_DPCS 0x4A780010u
#define RT_MVMVA 0x4A480012u /* mvmva 1, 0, 0, 0, 0: sf 1, the rotation matrix, V0, the translation, lm 0 */

/* ---- the closed-form GTE, continued: what the five functions add to meshtest.h's RTPS / RTPT / NCLIP / AVSZ ---- */
typedef struct {
    MtSpec m;
    u32 rgbc, rgb[3]; /* registers 6, 20..22 */
    s32 far[3];       /* control 21..23 */
    u32 ctrl[32];     /* the control words 32.. as they stand */
    const u32 *init;
} RtSpec;

static inline void rt_sp_load(RtSpec *s, const u32 *g) {
    u32 k;

    memset(s, 0, sizeof(*s));
    mt_sp_load(&s->m, g);
    s->init = g;
    s->rgbc = g[6];
    for (k = 0; k < 3; k++) {
        s->rgb[k] = g[20 + k];
        s->far[k] = (s32)g[32 + 21 + k];
    }
    for (k = 0; k < 32; k++)
        s->ctrl[k] = g[32 + k];
}
/* ctc2 0..4 and 5..7 (the rotation words, the translation words) */
static inline void rt_sp_rot(RtSpec *s, const u32 *w) {
    u32 k;

    for (k = 0; k < 5; k++)
        s->ctrl[k] = w[k];
    for (k = 0; k < 4; k++) {
        s->m.rt[2 * k] = (s16)w[k];
        s->m.rt[2 * k + 1] = (s16)(w[k] >> 16);
    }
    s->m.rt[8] = (s16)w[4];
}
static inline void rt_sp_tr(RtSpec *s, const u32 *w) {
    u32 k;

    for (k = 0; k < 3; k++) {
        s->ctrl[5 + k] = w[k];
        s->m.tr[k] = (s32)w[k];
    }
}
static inline void rt_sp_ctrl(RtSpec *s, u32 n, u32 v) { /* any other control register */
    s->ctrl[n] = v;
    if (n == 24)
        s->m.ofx = (s32)v;
    else if (n == 25)
        s->m.ofy = (s32)v;
    else if (n >= 21 && n <= 23)
        s->far[n - 21] = (s32)v;
}
/* lwc2 0 / 1: V0 as loaded (the word's low half is VZ, sign-extended) */
static inline void rt_sp_v(RtSpec *s, int n, u32 xy, u32 z) {
    s->m.v[n][0] = (s16)xy;
    s->m.v[n][1] = (s16)(xy >> 16);
    s->m.v[n][2] = (s16)z;
}
/* mtc2 12..14 (SXY0..2) and 16..19 (SZ0..3): written as they are, no shift */
static inline void rt_sp_sxy(RtSpec *s, int n, u32 w) {
    s->m.sx[n] = (s16)w;
    s->m.sy[n] = (s16)(w >> 16);
}
static inline void rt_sp_sz(RtSpec *s, int n, u32 v) {
    s->m.sz[n] = (s32)(v & 0xFFFFu);
}
/* RTPS of the loaded V0 with the loaded matrix */
static inline void rt_sp_rtps0(RtSpec *s) {
    mt_sp_rtp(&s->m, 0, s->m.v[0][0], s->m.v[0][1], s->m.v[0][2]);
}
/* MVMVA sf 1, RT, V0, TR, lm 0: MAC1..3 = (TR * 0x1000 + RT * V0) >> 12, IR1..3 = MAC1..3 (no saturation in the rows); nothing else changes */
static inline void rt_sp_mvmva(RtSpec *s) {
    MtSpec *m = &s->m;
    s32 x = m->v[0][0], y = m->v[0][1], z = m->v[0][2];

    m->mac[1] = mt_sp_sar12((int64_t)m->tr[0] * 0x1000 + (int64_t)m->rt[0] * x + (int64_t)m->rt[1] * y + (int64_t)m->rt[2] * z);
    m->mac[2] = mt_sp_sar12((int64_t)m->tr[1] * 0x1000 + (int64_t)m->rt[3] * x + (int64_t)m->rt[4] * y + (int64_t)m->rt[5] * z);
    m->mac[3] = mt_sp_sar12((int64_t)m->tr[2] * 0x1000 + (int64_t)m->rt[6] * x + (int64_t)m->rt[7] * y + (int64_t)m->rt[8] * z);
    if (m->mac[1] < -0x8000 || m->mac[1] > 0x7FFF || m->mac[2] < -0x8000 || m->mac[2] > 0x7FFF || m->mac[3] < -0x8000 || m->mac[3] > 0x7FFF)
        mt_sp_fail(m, "an MVMVA result out of range");
    m->ir[1] = m->mac[1];
    m->ir[2] = m->mac[2];
    m->ir[3] = m->mac[3];
}
/* DPCS sf 1, lm 0 (psx-spx): MAC = colour << 16; IR = ((FC << 12) - MAC) >> 12 (saturated, lm ignored); MAC = (IR * IR0 + MAC) >> 12; the colour FIFO takes
 * (MAC >> 4 clamped to 0..0xFF) and the code byte; IR1..3 = MAC (lm 0). The rows keep every step inside its range (asserted). */
static inline void rt_sp_dpcs(RtSpec *s) {
    MtSpec *m = &s->m;
    u32 c, out = 0;

    for (c = 0; c < 3; c++) {
        s32 col = (s32)((s->rgbc >> (8 * c)) & 0xFF), irx, mac;
        int64_t t = ((int64_t)s->far[c] << 12) - ((int64_t)col << 16);

        irx = (s32)(t >> 12);
        if (irx < -0x8000 || irx > 0x7FFF)
            mt_sp_fail(m, "DPCS: the far-colour step saturates");
        mac = (s32)((((int64_t)irx * m->ir[0]) + ((int64_t)col << 16)) >> 12);
        if ((mac >> 4) < 0 || (mac >> 4) > 0xFF || mac < -0x8000 || mac > 0x7FFF)
            mt_sp_fail(m, "DPCS: the result leaves its range");
        m->mac[1 + c] = mac;
        m->ir[1 + c] = mac;
        out |= (u32)(mac >> 4) << (8 * c);
    }
    s->rgb[0] = s->rgb[1];
    s->rgb[1] = s->rgb[2];
    s->rgb[2] = out | (s->rgbc & 0xFF000000u);
}
/* the 64 registers after the commands */
static inline void rt_sp_regs(const RtSpec *s, u32 *out) {
    u32 k;

    mt_sp_regs(&s->m, s->init, out);
    out[6] = s->rgbc;
    for (k = 0; k < 3; k++)
        out[20 + k] = s->rgb[k];
    for (k = 0; k < 31; k++)
        out[32 + k] = s->ctrl[k];
}
static inline void rt_sp_check(const RtSpec *s, const char *name) {
    if (!s->m.ok) {
        fprintf(stderr, "%s: the closed-form GTE does not apply: %s\n", name, s->m.why);
        rt_fail++;
    }
}

/* ---- the runner ---- */
typedef void RtFn(void);
typedef struct {
    RtFn *model;
    RtFn *cfn;
    int nmut; /* mutations 2..nmut are the test's own stores; 1 is RT_MUT_OLD */
} RtTest;

/* One case on the live state. `want` (not NULL): the literal image; `dirty` / `links`: the row's ordering-table slots carry a top byte / the row links at least one
 * primitive. Returns 0 when the model dropped the case (a store outside its region: a sweep scene), else 1. */
static inline int rt_run(const RtTest *t, const char *what, const RtImg *want, int dirty, int links) {
    static RtImg before, vm, vc, tm;
    const char *d;
    int k;

    rt_grab(&before);
    rt_oob = 0;
    rt_mut = 0;
    t->model();
    if (rt_oob) {
        rt_put(&before);
        rt_oob = 0;
        rt_oob_count++;
        return 0;
    }
    rt_grab(&vm);
    FT_CHECK(rt_outside_same(what, "the model"));
    rt_put(&before);
    t->cfn();
    rt_grab(&vc);
    FT_CHECK(rt_outside_same(what, "the C"));
    d = rt_diff(&vc, &vm);
    if (d != NULL)
        fprintf(stderr, "%s: C and model differ: %s\n", what, d);
    FT_CHECK(d == NULL);
    if (want != NULL) {
        const char *d1 = rt_diff(&vm, want), *e1 = rt_diff(&vc, want);

        if (d1) {
            fprintf(stderr, "%s: asm model vs the literal image: %s\n", what, d1);
            rt_fail++;
        }
        if (e1) {
            fprintf(stderr, "%s: C vs the literal image: %s\n", what, e1);
            rt_fail++;
        }
        FT_CHECK(!d1);
        FT_CHECK(!e1);
        for (k = 0; k < 3; k++) { /* the collateral-store control: a stray store alike in the model's and the C's result */
            static RtImg cm, cc;

            cm = vm;
            cc = vc;
            if (k == 0)
                cm.b[0x10] ^= 0x5A, cc.b[0x10] ^= 0x5A;
            else if (k == 1)
                cm.b[(rt_total() - 8) & (RT_IMG_MAX - 1)] ^= 0x5A, cc.b[(rt_total() - 8) & (RT_IMG_MAX - 1)] ^= 0x5A;
            else
                cm.gte[20] ^= 0x5A, cc.gte[20] ^= 0x5A;
            FT_CHECK(rt_diff(&cm, &cc) == NULL);
            FT_CHECK(rt_diff(&cm, want) != NULL);
            FT_CHECK(rt_diff(&cc, want) != NULL);
        }
        for (k = 1; k <= t->nmut && k < RT_MAXMUT; k++) { /* the model with one store deleted (or the old link form) must be told apart */
            rt_put(&before);
            rt_mut = k;
            t->model();
            rt_mut = 0;
            rt_oob = 0;
            rt_grab(&tm);
            if (k == RT_MUT_OLD) {
                int differs = rt_diff(&tm, want) != NULL;

                if (dirty && links) {
                    FT_CHECK(differs); /* the old form leaves another image on a dirty row with a link */
                    rt_oldcaught += differs;
                } else {
                    FT_CHECK(!differs); /* and the same one where no slot has a top byte, or nothing is linked */
                    rt_oldclean++;
                }
            } else if (rt_diff(&tm, want) != NULL) {
                rt_caught[k]++;
            }
        }
    }
    return 1;
}
/* after every row: each model mutation was caught by at least one row, the old form by a dirty row, and equalled on a clean one */
static inline void rt_controls_done(const RtTest *t, const char *const *names) {
    int k;

    FT_CHECK(rt_oldcaught > 0 && rt_oldclean > 0);
    for (k = 2; k <= t->nmut && k < RT_MAXMUT; k++) {
        if (rt_caught[k] == 0)
            fprintf(stderr, "the mutation \"%s\" was not caught by any row\n", names[k]);
        FT_CHECK(rt_caught[k] > 0);
    }
}
static inline void rt_reset_controls(void) {
    memset(rt_caught, 0, sizeof(rt_caught));
    rt_oldcaught = rt_oldclean = 0;
    rt_oob_count = 0;
    rt_fail = 0;
}

/* the expected link of the builder: the tag first from the slot's old word, then the slot (the asm), or with `old` the old form */
static inline void rt_apply_link(RtImg *w, u32 slot, u32 tagp, u32 linkp, u32 len, int old) {
    u32 o = rt_r32(w, slot);

    if (old) {
        rt_w32(w, tagp, (len << 24) | (o & 0xFFFFFFu));
        rt_w32(w, slot, (linkp & 0xFFFFFFu) | (o & 0xFF000000u));
    } else {
        rt_w32(w, tagp, (len << 24) | o);
        rt_w32(w, slot, linkp & 0xFFFFFFu);
    }
}

#endif
