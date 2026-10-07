/* Equivalence test of the FUNCTIONAL `func_80064A7C` (src/main/game_80064060.c): the memory-card "ready" check of the game, on the real HLE
 * (src/pc/psyq/libcard.c over card_model.c and the image core mcd.c, formula images, no game data). The expectation is the asm's sequence, read
 * from func_80064A7C.s of the matching build's split block by block:
 *
 *   VSync(0); a3c: func_800649EC (the four software events flushed), _card_info(slot << 4), the software wait func_8006491C (0 IOE, 1 TIMEOUT,
 *   2 NEW, 3 ERROR): 3 returns 3, 1 returns 1, 2 runs the NEW branch (func_80064A34 the hardware flush, _card_clear, a result other than 1 starts
 *   again at a3c, func_80064984 the hardware wait whose nonzero result returns 3), anything else falls to aa4: func_800649EC, _card_load(slot << 4),
 *   VSync(72), the software wait again: NEW (2) returns 4, IOE (0) returns 0, TIMEOUT or ERROR returns 3. The returns of _card_info and _card_load
 *   are not read.
 *
 * The functest model (cardfix.c, `m_ready`) is that sequence written block by block (goto labels at the asm's targets) as a client of the BIOS
 * calls; the C under test is the production function. (1) Hand-derived rows with absolute expectations (the returns, the number of internal resets
 * per card call, the ready events left, the sector the clear writes, the clock). (2) A seeded sweep of worlds, C against the model: card present,
 * absent, unformatted, swapped after the boot (the change flag), stale ready events from an earlier call, a fault (a delivery replaced by another
 * spec of its class: the way ERROR and the other waits' results are reached, which the HLE never produces itself), one to three calls in a row; every
 * return, every event record, the clock, the model's state, both images and all of ps1ram are compared. (3) Path counters of the model: every branch
 * the HLE can reach ran; the one it cannot (`_card_clear` returning other than 1: the HLE always returns 1) is counted as zero and said so.
 * (4) Flawed-model controls (`cf_wrong` 1..14): each is rejected by the sweep; a stray store into ps1ram and a changed event record are rejected by the
 * comparison. */
#include "functest.h"

#include <stdio.h>
#include <string.h>

#include "cardfix.h"
#include "clock.h"
#include "pc_card.h"
#include "psyq/libcard.h"
#include "runtime.h"

s32 func_80064A7C(s32 slot);

static int count_kind(int kind) {
    int i, n = 0;

    for (i = 0; i < cf_nrec; i++) {
        n += cf_rec[i].kind == kind;
    }
    return n;
}

/* ---- (1) the hand-derived rows --------------------------------------------------------------------------------------------------------- */

static void rows(void) {
    u32 v0;

    /* ready, a card the BIOS has seen: flush, _card_info -> IOE, wait 0, flush, _card_load, VSync(72), wait 0: two card calls (four internal
     * resets each, none through the vector); the load's hardware IOE is left; the call ends 72 vblanks after it began */
    cf_world(1, 0);
    cf_drain();
    cf_nrec = 0;
    v0 = pc_clock_vblanks();
    FT_CHECK(func_80064A7C(0) == 0);
    FT_CHECK(pc_clock_vblanks() - v0 >= 72);
    FT_CHECK(count_kind(2) == 8 && count_kind(1) == 0);
    FT_CHECK(cf_drain() == CF_HW(CM_EV_IOE));

    /* slot 2 is empty: _card_info -> TIMEOUT in both classes, the wait takes the software one and ready ends 1 without a load (one call) */
    cf_nrec = 0;
    FT_CHECK(func_80064A7C(1) == 1);
    FT_CHECK(count_kind(2) == 4);
    FT_CHECK(cf_drain() == CF_HW(CM_EV_TIMEOUT));

    /* the boot left hardware TIMEOUT ready (slot 2 empty): the first ready of a formatted slot 1 does not care, _card_info resets it */
    cf_world(1, 0);
    FT_CHECK(cf_drain() == CF_HW(CM_EV_TIMEOUT));
    cf_world(1, 0);
    FT_CHECK(func_80064A7C(0) == 0);
    FT_CHECK(cf_drain() == CF_HW(CM_EV_IOE));

    /* the NEW branch exactly: a card swapped in after the boot (the change flag set): flush, _card_info -> NEW both classes, wait 2, hardware flush,
     * _card_clear (returns 1), hardware wait 0, flush, _card_load, VSync(72), wait 0. Three card calls (the clear is two model steps but one call),
     * no second _card_info: 12 internal resets and no vector call; sector 63 holds the 128 bytes at RAM address 0; the flag is down; ready 0 */
    cf_world(1, 0);
    cf_drain();
    memset(ps1ram, 0x3C, 128);
    pc_card_attach(0, cf_img0);
    FT_CHECK(pc_card_model()->slot[0].changed == 1);
    cf_nrec = 0;
    v0 = pc_clock_vblanks();
    FT_CHECK(func_80064A7C(0) == 0);
    FT_CHECK(pc_clock_vblanks() - v0 >= 72);
    FT_CHECK(count_kind(2) == 12 && count_kind(1) == 0);
    FT_CHECK(pc_card_model()->slot[0].changed == 0);
    FT_CHECK(memcmp(cf_img0 + 63 * 128, ps1ram, 128) == 0);
    FT_CHECK(cf_drain() == CF_HW(CM_EV_IOE));
    /* the next ready is the plain one: two calls */
    memset(ps1ram, 0, 128);
    cf_nrec = 0;
    FT_CHECK(func_80064A7C(0) == 0);
    FT_CHECK(count_kind(2) == 8);

    /* an unformatted card takes the NEW branch and the load says NEW again: 4 (card changed); the image is not formatted by ready */
    cf_world(1, 0);
    memset(cf_img0, 0, MCD_SIZE);
    FT_CHECK(func_80064A7C(0) == 4);
    FT_CHECK(mcd_formatted(cf_img0) == 0);

    /* the faults: ERROR where the software wait looks first for IOE/TIMEOUT/NEW is not reachable, so the delivery is replaced */
    cf_world(1, 0);
    cf_fault_set(0, 1);                          /* software IOE of _card_info arrives as ERROR: 3, no load */
    cf_nrec = 0;
    FT_CHECK(func_80064A7C(0) == 3);
    FT_CHECK(count_kind(2) == 4);
    cf_world(1, 0);
    cf_fault_set(0, 3);                          /* ... as TIMEOUT: 1 */
    FT_CHECK(func_80064A7C(0) == 1);
    /* the NEW branch with the clear's hardware IOE replaced: TIMEOUT, ERROR or NEW all return 3 at once, before the load */
    {
        int to;

        for (to = 1; to < 4; to++) {
            cf_world(1, 0);
            cf_drain();
            pc_card_attach(0, cf_img0);
            cf_fault_set(4, 4 + to);
            cf_nrec = 0;
            FT_CHECK(func_80064A7C(0) == 3);
            FT_CHECK(count_kind(2) == 8);        /* _card_info and _card_clear: the load never ran */
        }
    }
}

/* ---- (2) the sweep ---------------------------------------------------------------------------------------------------------------------- */

static unsigned rng_state;
static unsigned rnd(void) {
    rng_state = rng_state * 1103515245u + 12345u;
    return rng_state >> 8;
}

enum { C_ABSENT, C_FRESH, C_UNFMT, C_SWAPPED, C_UNFMT_SWAPPED, C_STATES };

/* the world of one case, from `arg` (a seed): per slot a card state, stale events, a fault, one to three calls */
static void sc_ready(const CfLayer *layer, CfObs *o, unsigned arg) {
    int st[2], i, calls, slot;
    unsigned stale = 0;

    rng_state = arg * 2654435761u + 1;
    st[0] = (int)(rnd() % C_STATES);
    st[1] = (int)(rnd() % C_STATES);
    cf_world(st[0] != C_ABSENT, st[1] != C_ABSENT);
    for (i = 0; i < 2; i++) {
        uint8_t *img = i ? cf_img1 : cf_img0;

        if (st[i] == C_UNFMT || st[i] == C_UNFMT_SWAPPED) {
            memset(img, 0, MCD_SIZE);
        }
        if (st[i] == C_SWAPPED || st[i] == C_UNFMT_SWAPPED) {
            pc_card_attach((uint32_t)i, img);
        }
    }
    if (rnd() % 2) {
        stale = rnd() & 0xFF;
        cf_set_ready(stale);
    }
    if (rnd() % 3 == 0) {
        int from = (int)(rnd() % 8), to = (int)(rnd() % 8);

        cf_fault_set(from, to);
    }
    if (rnd() % 4 == 0) {
        cf_fault_dup((int)(rnd() % 8), (int)(rnd() % 8));
    }
    memset(ps1ram, (int)(rnd() & 0xFF), 128);   /* the frame the clear writes is the first 128 bytes of RAM */
    cf_nrec = 0;
    calls = 1 + (int)(rnd() % 3);
    for (i = 0; i < calls; i++) {
        slot = (int)(rnd() % 2);
        cf_note(o, layer->ready(slot));
        cf_note(o, pc_clock_vblanks());
    }
    cf_capture(o);
}

static CfObs obs_c, obs_m;

static int sweep(unsigned first, unsigned count, int expect_equal) {
    unsigned a;
    int ndiff = 0;
    const char *d;

    for (a = first; a < first + count; a++) {
        d = cf_run_both(sc_ready, a, &obs_c, &obs_m);
        if (d != NULL) {
            ndiff++;
            if (expect_equal) {
                fprintf(stderr, "func_80064A7C: case %u: %s\n", a, d);
            }
        }
    }
    return ndiff;
}

void functest_func_80064A7C(void) {
    int k;

    cf_obs_init(&obs_c);
    cf_obs_init(&obs_m);
    rows();

    memset(cf_cov, 0, sizeof(cf_cov));
    cf_wrong = 0;
    FT_CHECK(sweep(0, 6000, 1) == 0);
    FT_CHECK(cf_cov[CF_COV_INFO_ERROR] > 0 && cf_cov[CF_COV_INFO_TIMEOUT] > 0 && cf_cov[CF_COV_INFO_IOE] > 0 && cf_cov[CF_COV_INFO_NEW] > 0);
    FT_CHECK(cf_cov[CF_COV_HW_IOE] > 0 && cf_cov[CF_COV_HW_NONZERO + 1] > 0 && cf_cov[CF_COV_HW_NONZERO + 2] > 0 && cf_cov[CF_COV_HW_NONZERO + 3] > 0);
    FT_CHECK(cf_cov[CF_COV_LOAD_IOE] > 0 && cf_cov[CF_COV_LOAD_NEW] > 0 && cf_cov[CF_COV_LOAD_OTHER] > 0 && cf_cov[CF_COV_LOAD_OTHER + 1] > 0);
    FT_CHECK(cf_cov[CF_COV_RESTART] == 0);       /* _card_clear returns 1 on the HLE for any channel: the restart is not reachable, see the header */
    printf("func_80064A7C: paths info ERROR %u TIMEOUT %u IOE %u NEW %u; hw wait IOE %u / TIMEOUT %u ERROR %u NEW %u; load IOE %u NEW %u TIMEOUT %u ERROR %u; restart %u\n",
           cf_cov[CF_COV_INFO_ERROR], cf_cov[CF_COV_INFO_TIMEOUT], cf_cov[CF_COV_INFO_IOE], cf_cov[CF_COV_INFO_NEW], cf_cov[CF_COV_HW_IOE],
           cf_cov[CF_COV_HW_NONZERO + 1], cf_cov[CF_COV_HW_NONZERO + 2], cf_cov[CF_COV_HW_NONZERO + 3], cf_cov[CF_COV_LOAD_IOE],
           cf_cov[CF_COV_LOAD_NEW], cf_cov[CF_COV_LOAD_OTHER], cf_cov[CF_COV_LOAD_OTHER + 1], cf_cov[CF_COV_RESTART]);

    /* (4) the flawed models: each must be rejected within the first 600 cases, except the two flushes that precede a call whose own resets clear
     * the same events (the hardware flush before _card_clear, the software flush before _card_load): leaving them out changes nothing the HLE can
     * show, and the test pins that (they stay equal), so a later HLE that does show it fails here */
    for (k = 1; k <= CF_WRONG_MAX; k++) {
        int unobservable = k == 2 || k == 8;

        cf_wrong = (unsigned)k;
        if ((sweep(0, 600, 0) != 0) == unobservable) {
            fprintf(stderr, "func_80064A7C: flawed model %d was %s\n", k, unobservable ? "rejected" : "not rejected");
            FT_CHECK(!"a flawed model is judged as expected");
        }
    }
    cf_wrong = 0;

    /* a stray store into ps1ram and a changed event record are found by the comparison */
    (void)cf_run_both(sc_ready, 7, &obs_c, &obs_m);
    FT_CHECK(cf_obs_diff(&obs_c, &obs_m) == NULL);
    obs_c.ram[0x1234] ^= 1;
    FT_CHECK(cf_obs_diff(&obs_c, &obs_m) != NULL);
    obs_c.ram[0x1234] ^= 1;
    if (obs_c.nrec > 0) {
        obs_c.rec[0].spec ^= 1;
        FT_CHECK(cf_obs_diff(&obs_c, &obs_m) != NULL);
        obs_c.rec[0].spec ^= 1;
    }
    obs_c.img0[100] ^= 1;
    FT_CHECK(cf_obs_diff(&obs_c, &obs_m) != NULL);
    obs_c.img0[100] ^= 1;
    obs_c.vblanks++;
    FT_CHECK(cf_obs_diff(&obs_c, &obs_m) != NULL);
    obs_c.vblanks--;
    FT_CHECK(cf_obs_diff(&obs_c, &obs_m) == NULL);

    cf_obs_free(&obs_c);
    cf_obs_free(&obs_m);
}
