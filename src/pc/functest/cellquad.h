/* DATA-OK: test fixtures, not game data. The hex literals are RAM placements, masks and expected words derived by hand from the asm. */
/* Shared engine of the equivalence tests of the START screen's two cell draws, Start_bar_draw and Start_buster_bar_draw (src/main/game_8005ECE0.c, FUNCTIONAL, m7-userpath39): each makes two textured
 * quads (and, in some cases, a sprite) from the scratchpad's packet pointer (word at scratchpad +0x70) and links the chain into the ordering table of the display buffer D_80098934 points at.
 * The tail is the same in both asm routines, in this order of access:
 *
 *   - tag = [end - 0x28] (the last packet's tag word); db = D_80098934; the scratchpad word +0x70 = end; ot = [db + 0x78];
 *   - [end - 0x28] = (tag & 0xFF000000) | (ot & 0xFFFFFF); ot = [db + 0x78] again; [db + 0x78] = (ot & 0xFF000000) | (start & 0xFFFFFF).
 *
 * A test supplies the asm's packet stores (`model`), in their order, over the live RAM through cq_w; the engine runs the model and the C on the same entry image (a pattern fill, so that a stray
 * store of any constant shows), compares the complete RAM and scratchpad after each, checks the literal rows (the entry image plus exactly the row's words, derived by hand) against the C and the
 * model with the far-store controls (RAM +0x1F0010, scratchpad +0x1F00), runs seeded random cases (every placement of the ordering table word: apart, on the chain's last tag, on its first tag,
 * on its middle tag, so that the order of the tail's reads and stores is observed), and the flawed models (each reads, stores or tests the way a careless reading would): each must differ from the
 * C on at least three runs. */
#ifndef CELLQUAD_H
#define CELLQUAD_H

#include "chain.h"
#include "fullmem.h"

#include "memmap.h"
#include "startscr.h"
#include "tagword.h"

#define CQ_DBP 0x00098934u /* D_80098934 */
#define CQ_OT 0x78u        /* the ordering table word of the display buffer */
#define CQ_SCR 0x70u       /* the scratchpad's packet pointer */
#define CQ_MAXLOG 160u
#define CQ_MAXCLASS 12u

#define PS1(off) ((u32)PS1_KSEG0_BASE | (off))
#define RO(addr) ((addr) & 0x1FFFFFu)

/* the literal rows' building blocks (the POLY_FT4 / SPRT layouts of libgpu): a quad is 16 words and halfwords from `b`, a sprite 6 */
#define CQ_H(a, v) {0, (a), 2, (v)}
#define CQ_W(a, v) {0, (a), 4, (v)}
#define CQ_QUAD(b, tag, x0, y0, uv0, x1, y1, uv1, x2, y2, uv2, x3, y3, uv3)                                                                                  \
    CQ_W((b) + 0x00, tag), CQ_W((b) + 0x04, 0x2C808080), CQ_H((b) + 0x08, x0), CQ_H((b) + 0x0A, y0), CQ_H((b) + 0x0C, uv0), CQ_H((b) + 0x0E, 0x3E83), CQ_H((b) + 0x10, x1), \
    CQ_H((b) + 0x12, y1), CQ_H((b) + 0x14, uv1), CQ_H((b) + 0x16, 0x000C), CQ_H((b) + 0x18, x2), CQ_H((b) + 0x1A, y2), CQ_H((b) + 0x1C, uv2), CQ_H((b) + 0x20, x3),   \
    CQ_H((b) + 0x22, y3), CQ_H((b) + 0x24, uv3)
#define CQ_SPR(b, tag, x, y, uvclut, wh) CQ_W((b) + 0x00, tag), CQ_W((b) + 0x04, 0x64808080), CQ_H((b) + 0x08, x), CQ_H((b) + 0x0A, y), CQ_W((b) + 0x0C, uvclut), CQ_W((b) + 0x10, wh)
#define CQ_SCRP(v) {1, CQ_SCR, 4, (v)}
#define CQ_OTW(db, v) CQ_W((db) + CQ_OT, v)
#define CQ_N(a) ((unsigned)(sizeof(a) / sizeof((a)[0])))

typedef struct {
    s32 a[4];   /* the four arguments */
    u32 start;  /* RAM offset of the chain */
    u32 db;     /* RAM offset of the display buffer */
    u32 ot0;    /* the ordering table word at entry */
    int place;  /* 0 the buffer apart, 1 its table word is the chain's last tag word, 2 the first, 3 the second */
} CqCase;

typedef struct {
    unsigned scr; /* 1: the scratchpad */
    u32 off, size, val;
} CqW;

typedef struct {
    const char *name;
    CqCase c;
    const CqW *w; /* the words the call must change (hand-derived) */
    unsigned nw;
} CqRow;

typedef struct {
    const char *name;
    void (*call)(const CqCase *);
    void (*model)(const CqCase *, int flaw, unsigned *cls); /* the asm over the live image; cls collects the class bits of the case */
    u32 (*chain_bytes)(const CqCase *);
    void (*pick)(CqCase *);
    int nflaw;
    const char *const *flawname;
    unsigned nclass;
    const char *const *classname;
    unsigned minclass[CQ_MAXCLASS];
} CqSpec;

typedef struct {
    int scr;
    u32 off, size, old;
} CqUndo;

static CqUndo cq_ulog[CQ_MAXLOG], cq_good[CQ_MAXLOG];
static unsigned cq_un, cq_ngood;
static int cq_logon;
static FmImg cq_base, cq_entry, cq_c, cq_m, cq_want, cq_saved;

CH_UNUSED static u8 *cq_ptr(int scr, u32 off) {
    return scr ? g_scratch + off : ps1ram + off;
}
CH_UNUSED static u32 cq_rd(int scr, u32 off, u32 size) {
    u32 v = 0;

    memcpy(&v, cq_ptr(scr, off), size);
    return v;
}
CH_UNUSED static u32 cq_r32(u32 off) {
    return cq_rd(0, off, 4);
}
CH_UNUSED static u32 cq_rs32(u32 off) {
    return cq_rd(1, off, 4);
}
/* a store of the model: logged with the old contents so that a flawed run can be undone without reloading the image */
CH_UNUSED static void cq_wr(int scr, u32 off, u32 size, u32 v) {
    if (cq_logon) {
        FT_CHECK(cq_un < CQ_MAXLOG);
        if (cq_un < CQ_MAXLOG) {
            cq_ulog[cq_un].scr = scr;
            cq_ulog[cq_un].off = off;
            cq_ulog[cq_un].size = size;
            cq_ulog[cq_un].old = cq_rd(scr, off, size);
            cq_un++;
        }
    }
    memcpy(cq_ptr(scr, off), &v, size);
}
CH_UNUSED static void cq_w32(u32 off, u32 v) {
    cq_wr(0, off, 4, v);
}
CH_UNUSED static void cq_w16(u32 off, u32 v) {
    cq_wr(0, off, 2, v & 0xFFFFu);
}
CH_UNUSED static void cq_undo(void) {
    while (cq_un > 0) {
        cq_un--;
        memcpy(cq_ptr(cq_ulog[cq_un].scr, cq_ulog[cq_un].off), &cq_ulog[cq_un].old, cq_ulog[cq_un].size);
    }
}

/* the asm's tail over the live image: `start` is the PS1 address of the chain, `end` the PS1 address after the last packet, `tag_early` the last tag word as it was before the packet stores.
 * Flaw numbers 1 .. CQ_F_TAIL of every test are the tail's own. (The second read of the table word is not observable: when the word is the last tag itself, the first store writes it back
 * unchanged, so a model need not repeat it.) */
enum { CQ_F_OT_END = 1, CQ_F_SCR_START, CQ_F_TAG_EARLY, CQ_F_LINK_START, CQ_F_HEAD_RAW, CQ_F_TAIL = CQ_F_HEAD_RAW };

CH_UNUSED static void cq_tail(u32 start, u32 end, int flaw, u32 tag_early) {
    u32 tag = flaw == CQ_F_TAG_EARLY ? tag_early : cq_r32(RO(end - 0x28));
    u32 db = cq_r32(CQ_DBP);
    u32 ot;

    cq_wr(1, CQ_SCR, 4, flaw == CQ_F_SCR_START ? start : end);
    ot = cq_r32(RO(db) + CQ_OT);
    cq_w32(RO(end - 0x28), flaw == CQ_F_LINK_START ? tw_link_to(tag, start) : tw_relink(tag, ot));
    ot = cq_r32(RO(db) + CQ_OT);
    cq_w32(RO(db) + CQ_OT, flaw == CQ_F_HEAD_RAW ? start : tw_link_to(ot, flaw == CQ_F_OT_END ? end : start));
}

/* the entry state of a case: the pattern image with the display buffer pointer, the packet pointer and the table word */
CH_UNUSED static void cq_setup(const CqCase *c) {
    u32 v;

    fm_load(&cq_base);
    v = PS1(c->db);
    memcpy(ps1ram + CQ_DBP, &v, 4);
    v = PS1(c->start);
    memcpy(g_scratch + CQ_SCR, &v, 4);
    memcpy(ps1ram + c->db + CQ_OT, &c->ot0, 4);
}

CH_UNUSED static void cq_apply(FmImg *im, const CqW *w, unsigned nw) {
    unsigned k;

    for (k = 0; k < nw; k++)
        memcpy(w[k].scr ? im->scr + w[k].off : im->ram + w[k].off, &w[k].val, w[k].size);
}

static unsigned cq_fail, cq_rej[24], cq_runs[24], cq_far, cq_far_ok, cq_cases, cq_bad, cq_class[CQ_MAXCLASS];

CH_UNUSED static int cq_row(const CqSpec *sp, const CqRow *r, unsigned idx) {
    int ok;
    unsigned cls = 0;

    cq_setup(&r->c);
    fm_save(&cq_entry);
    sp->call(&r->c);
    fm_save(&cq_c);
    fm_copy(&cq_want, &cq_entry);
    cq_apply(&cq_want, r->w, r->nw);
    ok = !fm_cmp(r->name, "the C", &cq_want, &cq_c);
    if (!ok) {
        cq_fail++;
        fprintf(stderr, "%s: row %u (%s) failed\n", sp->name, idx + 1, r->name);
    }
    FT_CHECK(ok);
    fm_load(&cq_entry);
    cq_logon = 0;
    sp->model(&r->c, 0, &cls);
    fm_save(&cq_m);
    FT_CHECK(!fm_cmp(r->name, "the model", &cq_want, &cq_m));
    cq_far_ok += (unsigned)(fm_far_controls(&cq_want, &cq_c, &cq_m, &cq_far) == 2);
    return ok;
}

CH_UNUSED static void cq_finish_case(const CqSpec *sp, CqCase *c) {
    u32 end;

    c->start = 0x100000u + (rng() % (0xC0000u / 4)) * 4;
    c->db = 0x1E0000u + (rng() % 0x1F0u) * 4;
    c->ot0 = rng();
    c->place = rng() % 10 < 6 ? 0 : (int)(1 + rng() % 3);
    sp->pick(c);
    end = c->start + sp->chain_bytes(c);
    if (c->place == 1)
        c->db = end - 0x28 - CQ_OT;
    else if (c->place == 2)
        c->db = c->start - CQ_OT;
    else if (c->place == 3)
        c->db = c->start + 0x28 - CQ_OT;
}

CH_UNUSED static void cq_case(const CqSpec *sp, int whole_images) {
    CqCase c;
    unsigned cls = 0, k, f;
    int ok;

    memset(&c, 0, sizeof(c));
    cq_finish_case(sp, &c);
    cq_setup(&c);
    fm_save(&cq_entry);
    cq_un = 0;
    cq_logon = 1;
    sp->model(&c, 0, &cls);
    cq_logon = 0;
    fm_save(&cq_m);
    memcpy(cq_good, cq_ulog, sizeof(CqUndo) * cq_un);
    cq_ngood = cq_un;
    cq_un = 0;
    fm_load(&cq_entry);
    sp->call(&c);
    fm_save(&cq_c);
    ok = fm_equal(&cq_m, &cq_c);
    (void)whole_images;
    if (!ok) {
        fprintf(stderr, "%s: random case %u (%d, %d, %d, %d; place %d) differs from the model\n", sp->name, cq_cases, c.a[0], c.a[1], c.a[2], c.a[3], c.place);
        cq_bad++;
    }
    FT_CHECK(ok);
    for (k = 0; k < sp->nclass; k++)
        cq_class[k] += (cls >> k) & 1u;
    cq_class[sp->nclass] += (unsigned)(c.place != 0);
    for (f = 1; f <= (unsigned)sp->nflaw; f++) {
        int diff = 0;
        unsigned junk = 0;

        fm_load(&cq_entry);
        cq_un = 0;
        cq_logon = 1;
        sp->model(&c, (int)f, &junk);
        cq_logon = 0;
        for (k = 0; k < cq_un && !diff; k++) {
            u32 live = cq_rd(cq_ulog[k].scr, cq_ulog[k].off, cq_ulog[k].size);
            u32 want = 0;

            memcpy(&want, cq_ulog[k].scr ? cq_c.scr + cq_ulog[k].off : cq_c.ram + cq_ulog[k].off, cq_ulog[k].size);
            diff = live != want;
        }
        for (k = 0; k < cq_ngood && !diff; k++) {
            u32 live = cq_rd(cq_good[k].scr, cq_good[k].off, cq_good[k].size);
            u32 want = 0;

            memcpy(&want, cq_good[k].scr ? cq_c.scr + cq_good[k].off : cq_c.ram + cq_good[k].off, cq_good[k].size);
            diff = live != want;
        }
        cq_undo();
        cq_runs[f]++;
        cq_rej[f] += (unsigned)diff;
    }
    cq_cases++;
}

/* the whole test: rows, 4000 random cases, the flawed models */
CH_UNUSED static void cq_run(const CqSpec *sp, const CqRow *rows, unsigned nrows, u32 seed) {
    unsigned i, k;
    int f;

    fm_save(&cq_saved);
    fm_pattern();
    fm_save(&cq_base);
    for (i = 0; i < nrows; i++)
        (void)cq_row(sp, &rows[i], i);
    FT_CHECK(cq_fail == 0);
    FT_CHECK(cq_far == 2 * nrows && cq_far_ok == nrows);
    ch_seed(seed);
    for (i = 0; i < 4000; i++)
        cq_case(sp, i % 20 == 0);
    if (getenv("FT_COUNTS") != NULL) {
        fprintf(stderr, "%s counts: cases %u placed %u", sp->name, cq_cases, cq_class[sp->nclass]);
        for (k = 0; k < sp->nclass; k++)
            fprintf(stderr, " %s %u", sp->classname[k], cq_class[k]);
        fprintf(stderr, "\n");
    }
    FT_CHECK(cq_bad == 0);
    FT_CHECK(cq_class[sp->nclass] > 1000);
    for (k = 0; k < sp->nclass; k++) {
        if (cq_class[k] < sp->minclass[k])
            fprintf(stderr, "%s: class %s reached only %u times\n", sp->name, sp->classname[k], cq_class[k]);
        FT_CHECK(cq_class[k] >= sp->minclass[k]);
    }
    for (f = 1; f <= sp->nflaw; f++) {
        if (cq_rej[f] < 3)
            fprintf(stderr, "%s: the flawed model %d (%s) was rejected only %u times in %u runs\n", sp->name, f, sp->flawname[f], cq_rej[f], cq_runs[f]);
        FT_CHECK(cq_rej[f] >= 3);
    }
    printf("%s: %u rows + %u cases; %u far-store controls; flawed models rejected:", sp->name, nrows, cq_cases, cq_far);
    for (f = 1; f <= sp->nflaw; f++)
        printf(" %u/%u", cq_rej[f], cq_runs[f]);
    printf("\n");
    fm_load(&cq_saved);
}

#endif
