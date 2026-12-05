/* DATA-OK: synthetic record and table bytes. The shared body of the tests of the two "run the state handler, then clear a halfword
 * pair" copies whose word clear became STG_SET_HALF_PAIR in 4f60c57e4c (m7-stgapply55fix r1): st0c Stg_run_state_clear_f48 (pair
 * +0x48/+0x4A, table St0c_hold_marker_handlers) and st11 Stg_run_state_clear_f35C (pair +0x35C/+0x35E, table D_80109C1C). ASM of both (76 B): s0 = a0 (the
 * record); lbu f08 (+0x8); lw the table word at table + f08 * 4; jalr it with a0 still the record; then one sw zero at the pair's
 * offset through s0; return. So: the handler the table holds at index f08 (any byte: no bound) runs first, on the record as it
 * came in, and only after it returns are both halves zero, whatever the handler left there; nothing else in the record changes.
 * The test fills every table slot but f08's with a slot that fails, starts every byte of the record nonzero (both halves too), has
 * the handler check the whole image (nothing cleared yet), then write new nonzero values into both halves, their neighbours and
 * f08, and checks the final image: both halves zero, the neighbours and f08 as the handler left them. Negative controls: models
 * of a body that clears only the low half, only the high half, or clears before the call, must each differ from the C's image. */
#ifndef FUNCTEST_RUN_STATE_CLEAR_H
#define FUNCTEST_RUN_STATE_CLEAR_H

#include "functest.h"
#include "objhdr.h"
#include "ovl/stgrec.h"
#include "r4.h"
#include "runtime.h"
#include <string.h>

#define RSC_REC 0x140000u
#define RSC_WIN 0x400u
#define RSC_GOOD 0x71000u
#define RSC_BAD 0x71004u
#define RSC_SLOTS 256u

static u8 rsc_expected[RSC_WIN];
static unsigned rsc_off, rsc_calls, rsc_mode, rsc_seed;
static u8 rsc_written[4];

/* the handler at index f08: the record is unchanged so far (the clear comes after the call), then it writes the pair, its neighbours
 * and f08 (mode 1) or leaves the record as it is (mode 0) */
static void rsc_handler(u8 *rec) {
    unsigned i;

    FT_CHECK(rsc_calls == 0 && rec == ps1ram + RSC_REC);
    FT_CHECK(memcmp(rec, rsc_expected, RSC_WIN) == 0);
    FT_CHECK(rec[rsc_off] != 0 && rec[rsc_off + 1] != 0 && rec[rsc_off + 2] != 0 && rec[rsc_off + 3] != 0);
    if (rsc_mode == 1) {
        for (i = 0; i < 4; i++) {
            rsc_written[i] = (u8)((rsc_seed * 29 + i * 71 + 0x35) | 0x81); /* nonzero */
            rec[rsc_off + i] = rsc_written[i];
        }
        rec[rsc_off - 1] = (u8)(rec[rsc_off - 1] ^ 0x5A);
        rec[rsc_off + 4] = (u8)(rec[rsc_off + 4] ^ 0xA5);
        rec[8] = (u8)(rec[8] ^ 0x3C);
    } else {
        memcpy(rsc_written, rec + rsc_off, 4);
    }
    memcpy(rsc_expected, rec, RSC_WIN);
    rsc_calls++;
}
static void rsc_handler_rec(StgRec *rec) { rsc_handler((u8 *)rec); } /* st0c calls through StgFn */
static void rsc_handler_u8(u8 *rec) { rsc_handler(rec); }             /* st11 calls through U8Fn */
static void rsc_wrong_rec(StgRec *rec) { (void)rec; FT_CHECK(0); }
static void rsc_wrong_u8(u8 *rec) { (void)rec; FT_CHECK(0); }

/* runs `fn` (the production function) for every f08, two seeds and both handler modes */
static void rsc_run(void (*fn)(ObjHdr *), u32 *table, unsigned off, int stgfn) {
    static Ps1FnEntry entries[2];
    static const char *const names[] = {"the f08 slot", "another slot"};
    static const Ps1FnTable r4_t = {entries, names, 2, NULL, 0};
    u8 saved[RSC_WIN], alt[RSC_WIN];
    u32 saved_tab[RSC_SLOTS];
    unsigned n, s, m, i, controls = 0;
    u8 *rec = ps1ram + RSC_REC;

    entries[0].addr = RSC_GOOD;
    entries[0].fn = stgfn ? (void (*)(void))rsc_handler_rec : (void (*)(void))rsc_handler_u8;
    entries[1].addr = RSC_BAD;
    entries[1].fn = stgfn ? (void (*)(void))rsc_wrong_rec : (void (*)(void))rsc_wrong_u8;
    rsc_off = off;
    memcpy(saved, rec, RSC_WIN);
    memcpy(saved_tab, table, sizeof saved_tab);
    pc_r4_install(&r4_t);
    for (n = 0; n < RSC_SLOTS; n++)
    for (s = 0; s < 2; s++)
    for (m = 0; m < 2; m++) {
        rsc_seed = n * 2 + s; rsc_mode = m; rsc_calls = 0;
        for (i = 0; i < RSC_SLOTS; i++) table[i] = RSC_BAD;
        table[n] = RSC_GOOD;
        for (i = 0; i < RSC_WIN; i++) rec[i] = (u8)((i * 37 + rsc_seed * 11 + 1) | 1); /* every byte nonzero: a stray clear shows */
        rec[8] = (u8)n;
        memcpy(rsc_expected, rec, RSC_WIN);
        fn((ObjHdr *)rec);
        FT_CHECK(rsc_calls == 1);
        for (i = 0; i < 4; i++) rsc_expected[off + i] = 0;
        FT_CHECK(memcmp(rec, rsc_expected, RSC_WIN) == 0);
        FT_CHECK(rec[off] == 0 && rec[off + 1] == 0 && rec[off + 2] == 0 && rec[off + 3] == 0);
        for (i = 0; i < RSC_SLOTS; i++) FT_CHECK(table[i] == (i == n ? RSC_GOOD : RSC_BAD));
        /* negative controls: the image of a body that clears one half only, or clears before the call */
        memcpy(alt, rsc_expected, RSC_WIN);
        alt[off + 2] = rsc_written[2]; alt[off + 3] = rsc_written[3]; /* low half only */
        FT_CHECK(memcmp(rec, alt, RSC_WIN) != 0); controls++;
        memcpy(alt, rsc_expected, RSC_WIN);
        alt[off] = rsc_written[0]; alt[off + 1] = rsc_written[1];     /* high half only */
        FT_CHECK(memcmp(rec, alt, RSC_WIN) != 0); controls++;
        if (m == 1) {
            memcpy(alt, rsc_expected, RSC_WIN);
            memcpy(alt + off, rsc_written, 4);                        /* the clear before the call: the handler's values stay */
            FT_CHECK(memcmp(rec, alt, RSC_WIN) != 0); controls++;
        }
    }
    FT_CHECK(controls == RSC_SLOTS * 2 * 5);
    pc_r4_install(NULL);
    memcpy(table, saved_tab, sizeof saved_tab);
    memcpy(rec, saved, RSC_WIN);
}

#endif
