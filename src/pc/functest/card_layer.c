/* The interim end-to-end check of the card layer in C (docs/pc-card.md, "T7: card layer in C"; design note 5 item 4): the game's own call sequences on
 * the real HLE, once through the production C of src/main/game_80064060.c (Card_init the boot, Group A: Card_ready_check ready, Card_probe
 * present?, Card_free_blocks free blocks, Card_file_write save, Card_file_read load, Card_format format, Save_header_build the save header frame) and once
 * through the model (cardfix.c: the same functions written from the asm as a client of the BIOS calls; the counterpart of the test-only client of
 * pc_cardtest part 2, `src/pc/cardtest/model_test.c`, which stays the independent reference of the HLE's rows). It lives in pc_functest and not in
 * pc_cardtest because the C card layer is in libgame.a, which pc_functest links and pc_cardtest does not (it links libpcrt.a only).
 *
 * Each scenario below runs on both layers from the same fresh world and the two observations are compared whole (cardfix.h CfObs: every return, the
 * event records, the clock, the card model's state, both images, all of ps1ram), and the scenario states absolute expectations of its own (the
 * returns, the file bytes, the directory sizes, the free blocks, the ready events left), as the cardtest client's did. Scenarios:
 *   1 ready (the plain one, the NEW branch after a swap, no card, unformatted -> 4, present?)
 *   2 save and load of 0x1F00 bytes under the five names BASLUS-00603-DASH00..04 on both cards, free blocks after each
 *   3 a full card: save of a new name 2, load of a missing name 2
 *   4 list: five load sequences of 0x180 bytes in a row, three names saved, state carried, nothing drained between
 *   5 format: an unformatted card (ready 4, format, ready 0), a card with a file (gone), no card (-1)
 *   6 the NEW branch inside a save (the card swapped between two calls) and a stale software TIMEOUT before present?
 *   7 the edges of save and load: the block count of the sizes 1, 0x2000, 0x2001, 0x4000, 0x6001 (rounded up to 8 KiB), a read past the end of the
 *     file (3, the descriptor left open), a write past it (-1, the descriptor left open), a name the card refuses (-1 with room left)
 * and the save header frame (Save_header_build) against its layout by formula. */
#include "functest.h"

#include <stdio.h>
#include <string.h>

#include "cardfix.h"
#include "clock.h"
#include "pc_card.h"
#include "psyq/libcard.h"
#include "runtime.h"

void Save_header_build(u8 *buf, u8 *title);

static void name_of(char *dst, size_t n, int idx) {
    snprintf(dst, n, "BASLUS-00603-DASH%02d", idx);
}

static void fill_pattern(uint8_t *p, int n, int seed) {
    int i;

    for (i = 0; i < n; i++) {
        p[i] = (uint8_t)(i * 7 + (i >> 8) + seed);
    }
}

static int all_equal(const uint8_t *p, uint8_t v, size_t n) {
    size_t i;

    for (i = 0; i < n; i++) {
        if (p[i] != v) {
            return 0;
        }
    }
    return 1;
}

/* the file the game made, found by the test's own reading of the directory */
static const uint8_t *file_bytes(const uint8_t *img, int idx, McdEntry *e) {
    char name[32];

    name_of(name, sizeof(name), idx);
    if (mcd_find(img, name, e) != MCD_OK) {
        return NULL;
    }
    return img + (size_t)e->block * 8192;
}

#define NOTE(o, v) cf_note((o), (int64_t)(v))

static uint8_t save[5][0x1F00], got[0x1F00], other[0x180 * 5];

enum { SC_READY, SC_SAVELOAD, SC_FULL, SC_LIST, SC_FORMAT, SC_SWAP, SC_EDGE, SC_COUNT };

static void sc_ready(const CfLayer *L, CfObs *o) {
    u32 vb;

    /* a card the BIOS has seen: 0, the load's hardware IOE is what is left, 72 vblanks */
    cf_world(1, 0);
    cf_drain();
    vb = pc_clock_vblanks();
    NOTE(o, L->ready(0));
    FT_CHECK(pc_clock_vblanks() - vb >= 72);
    NOTE(o, cf_drain());
    FT_CHECK(o->v[o->n - 1] == CF_HW(CM_EV_IOE));
    /* slot 2 is empty: 1 */
    NOTE(o, L->ready(1));
    NOTE(o, cf_drain());
    FT_CHECK(o->v[o->n - 1] == CF_HW(CM_EV_TIMEOUT));
    FT_CHECK(o->v[o->n - 2] == 1);
    /* the NEW branch: a swap after the boot; sector 63 holds the 128 bytes at RAM 0; the flag is down; ready 0 */
    cf_world(1, 0);
    cf_drain();
    memset(ps1ram, 0x3C, 128);
    pc_card_attach(0, cf_img0);
    NOTE(o, L->ready(0));
    FT_CHECK(o->v[o->n - 1] == 0);
    FT_CHECK(memcmp(cf_img0 + 63 * 128, ps1ram, 128) == 0 && pc_card_model()->slot[0].changed == 0);
    NOTE(o, cf_drain());
    /* an unformatted card: 4; the format flow then gives 0 on the second ready */
    cf_world(1, 0);
    memset(cf_img0, 0, MCD_SIZE);
    NOTE(o, L->ready(0));
    FT_CHECK(o->v[o->n - 1] == 4 && !mcd_formatted(cf_img0));
    NOTE(o, L->format(0));
    FT_CHECK(o->v[o->n - 1] == 0 && mcd_formatted(cf_img0));
    /* present?: slot 1 holds a card (0.. "TIMEOUT 0, NEW 1, IOE 1"); the empty slot answers 0 */
    cf_world(1, 0);
    cf_drain();
    NOTE(o, L->present(0));
    NOTE(o, L->present(1));
    FT_CHECK(o->v[o->n - 2] == 1 && o->v[o->n - 1] == 0);
    cf_capture(o);
}

static void sc_saveload(const CfLayer *L, CfObs *o) {
    McdEntry e;
    const uint8_t *f;
    char name[32];
    int i;

    for (i = 0; i < 5; i++) {
        fill_pattern(save[i], 0x1F00, 11 * i + 1);
    }
    cf_world(1, 1);
    NOTE(o, L->free_blocks(0));
    FT_CHECK(o->v[o->n - 1] == 15);
    /* save the first slot: ready, free blocks (15), open for write -> -1, create 1 block, close, open for write, write 0x1F00, close */
    name_of(name, sizeof(name), 0);
    NOTE(o, L->save(0, name, save[0], 0x1F00));
    FT_CHECK(o->v[o->n - 1] == 0);
    f = file_bytes(cf_img0, 0, &e);
    FT_CHECK(f != NULL && e.size == 0x2000 && memcmp(f, save[0], 0x1F00) == 0);
    NOTE(o, L->free_blocks(0));
    NOTE(o, L->free_blocks(1));
    FT_CHECK(o->v[o->n - 2] == 14 && o->v[o->n - 1] == 15);
    NOTE(o, cf_drain());
    FT_CHECK(o->v[o->n - 1] == CF_HW(CM_EV_IOE));
    /* load it back: the same bytes, nothing beyond them touched */
    memset(got, 0xEE, sizeof(got));
    NOTE(o, L->load(0, name, got, 0x1F00));
    FT_CHECK(o->v[o->n - 1] == 0 && memcmp(got, save[0], 0x1F00) == 0);
    /* another name is not there: -1 while there is room */
    name_of(name, sizeof(name), 3);
    NOTE(o, L->load(0, name, got, 0x1F00));
    FT_CHECK(o->v[o->n - 1] == -1);
    /* saving over the file: the first open (write) finds it, no create */
    name_of(name, sizeof(name), 0);
    NOTE(o, L->save(0, name, save[1], 0x1F00));
    f = file_bytes(cf_img0, 0, &e);
    FT_CHECK(o->v[o->n - 1] == 0 && f != NULL && memcmp(f, save[1], 0x1F00) == 0);
    NOTE(o, L->free_blocks(0));
    FT_CHECK(o->v[o->n - 1] == 14);
    /* all five names, on both cards */
    for (i = 0; i < 5; i++) {
        name_of(name, sizeof(name), i);
        NOTE(o, L->save(0, name, save[i], 0x1F00));
        NOTE(o, L->save(1, name, save[4 - i], 0x1F00));
        FT_CHECK(o->v[o->n - 2] == 0 && o->v[o->n - 1] == 0);
    }
    NOTE(o, L->free_blocks(0));
    NOTE(o, L->free_blocks(1));
    FT_CHECK(o->v[o->n - 2] == 10 && o->v[o->n - 1] == 10);
    for (i = 0; i < 5; i++) {
        name_of(name, sizeof(name), i);
        memset(got, 0, sizeof(got));
        NOTE(o, L->load(0, name, got, 0x1F00));
        FT_CHECK(o->v[o->n - 1] == 0 && memcmp(got, save[i], 0x1F00) == 0);
        memset(got, 0, sizeof(got));
        NOTE(o, L->load(1, name, got, 0x1F00));
        FT_CHECK(o->v[o->n - 1] == 0 && memcmp(got, save[4 - i], 0x1F00) == 0);
    }
    cf_capture(o);
}

static void sc_full(const CfLayer *L, CfObs *o) {
    char name[32];
    int i;
    uint32_t first;

    cf_world(1, 0);
    for (i = 0; i < 15; i++) {
        snprintf(name, sizeof(name), "X%d", i);
        FT_CHECK(mcd_create(cf_img0, name, 1, &first) == MCD_OK);
    }
    NOTE(o, L->free_blocks(0));
    FT_CHECK(o->v[o->n - 1] == 0);
    name_of(name, sizeof(name), 0);
    fill_pattern(save[0], 0x1F00, 1);
    NOTE(o, L->save(0, name, save[0], 0x1F00));
    NOTE(o, L->load(0, name, got, 0x1F00));
    FT_CHECK(o->v[o->n - 2] == 2 && o->v[o->n - 1] == 2);
    cf_capture(o);
}

static void sc_list(const CfLayer *L, CfObs *o) {
    char name[32];
    int i;
    u32 vb;
    static const int want[5] = {0, 0, -1, 0, -1};

    for (i = 0; i < 5; i++) {
        fill_pattern(save[i], 0x1F00, 11 * i + 1);
    }
    cf_world(1, 0);
    for (i = 0; i < 5; i++) {
        if (i != 2 && i != 4) {
            name_of(name, sizeof(name), i);
            NOTE(o, L->save(0, name, save[i], 0x1F00));
            FT_CHECK(o->v[o->n - 1] == 0);
        }
    }
    memset(other, 0, sizeof(other));
    cf_nrec = 0;
    vb = pc_clock_vblanks();
    for (i = 0; i < 5; i++) {
        name_of(name, sizeof(name), i);
        NOTE(o, L->load(0, name, other + 0x180 * i, 0x180));
        FT_CHECK(o->v[o->n - 1] == want[i]);
    }
    FT_CHECK(pc_clock_vblanks() - vb >= 5 * 72);
    for (i = 0; i < 5; i++) {
        if (want[i] == 0) {
            FT_CHECK(memcmp(other + 0x180 * i, save[i], 0x180) == 0);
        } else {
            FT_CHECK(all_equal(other + 0x180 * i, 0, 0x180));
        }
    }
    NOTE(o, cf_drain());
    FT_CHECK(o->v[o->n - 1] == CF_HW(CM_EV_IOE));
    NOTE(o, L->free_blocks(0));
    FT_CHECK(o->v[o->n - 1] == 12);
    cf_capture(o);
}

static void sc_format(const CfLayer *L, CfObs *o) {
    uint32_t first;
    McdEntry e;

    /* format: ready, format("bu00:") (return ignored), ready again: everything is gone, the card answers 0 */
    cf_world(1, 0);
    FT_CHECK(mcd_create(cf_img0, "KEEP", 2, &first) == MCD_OK);
    NOTE(o, L->format(0));
    FT_CHECK(o->v[o->n - 1] == 0 && mcd_find(cf_img0, "KEEP", &e) != MCD_OK);
    NOTE(o, L->free_blocks(0));
    NOTE(o, L->ready(0));
    FT_CHECK(o->v[o->n - 2] == 15 && o->v[o->n - 1] == 0);
    NOTE(o, cf_drain());
    FT_CHECK(o->v[o->n - 1] == CF_HW(CM_EV_IOE));
    /* no card (slot 2): -1 without a format call (no vector traffic) */
    cf_nrec = 0;
    NOTE(o, L->format(1));
    FT_CHECK(o->v[o->n - 1] == -1);
    cf_capture(o);
}

static void sc_swap(const CfLayer *L, CfObs *o) {
    char name[32];

    /* a save, a swap of the same card (the change flag), a load: the load's ready takes the NEW branch and still returns 0, sector 63 written */
    cf_world(1, 0);
    name_of(name, sizeof(name), 1);
    fill_pattern(save[1], 0x1F00, 5);
    NOTE(o, L->save(0, name, save[1], 0x1F00));
    FT_CHECK(o->v[o->n - 1] == 0);
    memset(ps1ram, 0x6B, 128);
    pc_card_attach(0, cf_img0);
    memset(got, 0, sizeof(got));
    NOTE(o, L->load(0, name, got, 0x1F00));
    FT_CHECK(o->v[o->n - 1] == 0 && memcmp(got, save[1], 0x1F00) == 0);
    FT_CHECK(memcmp(cf_img0 + 63 * 128, ps1ram, 128) == 0);
    /* present?: no flush before its _card_info, so a stale software TIMEOUT of an earlier call is visible */
    cf_world(1, 0);
    cf_drain();
    NOTE(o, L->present(0));
    NOTE(o, L->present(1));
    FT_CHECK(o->v[o->n - 2] == 1 && o->v[o->n - 1] == 0);
    cf_set_ready(CF_SW(CM_EV_TIMEOUT));          /* SW TIMEOUT ready, nobody waits */
    NOTE(o, L->present(0));                      /* the wait's order puts IOE before TIMEOUT: present ... */
    NOTE(o, cf_drain());                         /* ... and the stale TIMEOUT stays */
    FT_CHECK(o->v[o->n - 2] == 1 && o->v[o->n - 1] == (CF_SW(CM_EV_TIMEOUT) | CF_HW(CM_EV_IOE)));
    cf_capture(o);
}

static void sc_edge(const CfLayer *L, CfObs *o) {
    static const int size[5] = {1, 0x2000, 0x2001, 0x4000, 0x6001};
    static const int blocks[5] = {1, 1, 2, 2, 4};
    static uint8_t big[0x8000], rbuf[0x8000];
    char name[32], longname[40];
    McdEntry e;
    int i, fd_open;

    fill_pattern(big, sizeof(big), 3);
    /* the block count: the file made is that many 8 KiB blocks, whatever its size */
    for (i = 0; i < 5; i++) {
        cf_world(1, 0);
        name_of(name, sizeof(name), 0);
        NOTE(o, L->save(0, name, big, size[i]));
        FT_CHECK(o->v[o->n - 1] == 0);
        FT_CHECK(mcd_find(cf_img0, name, &e) == MCD_OK && e.size == (uint32_t)blocks[i] * 0x2000);
        NOTE(o, L->free_blocks(0));
        FT_CHECK(o->v[o->n - 1] == 15 - blocks[i]);
    }
    /* a read past the end of a one-block file is refused: 3, and the descriptor stays open */
    cf_world(1, 0);
    name_of(name, sizeof(name), 1);
    NOTE(o, L->save(0, name, big, 0x1F00));
    fd_open = pc_card_model()->fd[2].used;
    NOTE(o, L->load(0, name, rbuf, 0x4000));
    FT_CHECK(o->v[o->n - 1] == 3 && fd_open == 0 && pc_card_model()->fd[2].used == 1);
    /* the descriptor as the failed read left it: descriptor 2, slot 0, the file's first block (the directory's frame), position 0 (a refused read
     * moves nothing), opened for reading (mode 1); no other descriptor, no search */
    {
        const CardModel *cm = pc_card_model();
        int k;

        FT_CHECK(mcd_find(cf_img0, name, &e) == MCD_OK);
        FT_CHECK(cm->fd[2].slot == 0 && cm->fd[2].first_block == e.block && cm->fd[2].pos == 0 && cm->fd[2].mode == 1);
        for (k = 0; k < (int)CARD_FDS; k++) {
            FT_CHECK(k == 2 || !cm->fd[k].used);
        }
        FT_CHECK(!cm->iter_active);
    }
    /* a write past the end of it: -1, the descriptor stays open */
    cf_world(1, 0);
    NOTE(o, L->save(0, name, big, 0x1F00));
    NOTE(o, L->save(0, name, big, 0x4000));
    FT_CHECK(o->v[o->n - 1] == -1 && pc_card_model()->fd[2].used == 1);
    /* the descriptor as the failed write left it (it bypasses the close): descriptor 2, slot 0, the file's first block, position 0 (the refused
     * write moved nothing, and the earlier save closed its own descriptor), opened for writing (mode 2); no other descriptor, no search */
    {
        const CardModel *cm = pc_card_model();
        int k;

        FT_CHECK(mcd_find(cf_img0, name, &e) == MCD_OK);
        FT_CHECK(cm->fd[2].slot == 0 && cm->fd[2].first_block == e.block && cm->fd[2].pos == 0 && cm->fd[2].mode == 2);
        for (k = 0; k < (int)CARD_FDS; k++) {
            FT_CHECK(k == 2 || !cm->fd[k].used);
        }
        FT_CHECK(!cm->iter_active);
    }
    /* a name the card refuses (21 characters; the C keeps the path in 32 bytes, "bu00:" and the 19-character names of the game fit): -1 with room left */
    memset(longname, 'N', 21);
    longname[21] = 0;
    cf_world(1, 0);
    NOTE(o, L->save(0, longname, big, 0x1F00));
    NOTE(o, L->load(0, longname, rbuf, 0x1F00));
    FT_CHECK(o->v[o->n - 2] == -1 && o->v[o->n - 1] == -1);
    cf_capture(o);
}

static void sc(const CfLayer *L, CfObs *o, unsigned arg) {
    switch (arg) {
    case SC_READY: sc_ready(L, o); break;
    case SC_SAVELOAD: sc_saveload(L, o); break;
    case SC_FULL: sc_full(L, o); break;
    case SC_LIST: sc_list(L, o); break;
    case SC_FORMAT: sc_format(L, o); break;
    case SC_EDGE: sc_edge(L, o); break;
    default: sc_swap(L, o); break;
    }
}

static CfObs obs_c, obs_m;

/* the save header frame (Save_header_build), against its layout: "SC", 0x11, 1, the 64-byte title at +4, 28 zero bytes, the palette (0x20 bytes) at +0x60,
 * the icon (0x80 bytes) at +0x80; nothing beyond +0x100, nothing before +0 touched */
static void header_frame(void) {
    static u8 frame[0x120], title[0x40], want[0x120];
    unsigned i;

    cf_world(1, 0);
    for (i = 0; i < sizeof(title); i++) {
        title[i] = (u8)(0x40 + i);
    }
    memset(frame, 0xCC, sizeof(frame));
    memcpy(want, frame, sizeof(want));
    want[0] = 0x53;
    want[1] = 0x43;
    want[2] = 0x11;
    want[3] = 1;
    memcpy(want + 4, title, 0x40);
    memset(want + 0x44, 0, 28);
    for (i = 0; i < 0x20; i++) {
        want[0x60 + i] = (u8)(0xA0 + i * 3);
    }
    for (i = 0; i < 0x80; i++) {
        want[0x80 + i] = (u8)(i * 5 + 3);
    }
    Save_header_build(frame, title);
    FT_CHECK(memcmp(frame, want, sizeof(want)) == 0);
}

void functest_card_layer(void) {
    unsigned a;
    const char *d;

    cf_obs_selftest();
    cf_obs_init(&obs_c);
    cf_obs_init(&obs_m);
    cf_wrong = 0;
    for (a = 0; a < SC_COUNT; a++) {
        d = cf_run_both(sc, a, &obs_c, &obs_m);
        if (d != NULL) {
            fprintf(stderr, "card_layer: scenario %u: %s\n", a, d);
        }
        FT_CHECK(d == NULL);
    }
    header_frame();

    cf_obs_free(&obs_c);
    cf_obs_free(&obs_m);
}
