/* DATA-OK: synthetic fixtures. Family 930 (184 B, MATCHING, two copies: st1a Stg_gunner_run, st1d Stg_gunner_run; the st1d
 * body changed in m7-stgunblock5 r1's formlint repair: the (s16) cast on rand() dropped). The model is written from the
 * st1d asm with the record's asm offsets (PS1-layout), never from the C:
 *   the 8 bytes +0x14..+0x1B to +0x2C..+0x33 (unaligned); the words +0x1C..+0x28 to +0x34..+0x40; the 8 bytes
 *   +0x54..+0x5B to +0x5C..+0x63; sh 0x4210 at +0x15E; sh rand() at +0x3B2; jalr the word at table + lbu +0x08 * 4 with
 *   the record (the table is st1a D_80131F14, st1d Subcity_gunner_handlers); sw 0 at +0x350.
 * rand is the recording double FTG_RAND (values wider than 16 bits); every table entry is a recording handler that
 * snapshots the record as it finds it (the stores before the call show there), then dirties +0x08 and +0x350..+0x353
 * (the clear after the call must still land). The handler's code address comes from a private R4 table (as in
 * st05_St05_step_chase_mode). */
#include "functest.h"
#include "wraps.h"
#include "objhdr.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include "r4.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

void st1a__Stg_gunner_run(ObjHdr *);
void st1d__Stg_gunner_run(ObjHdr *);

#define GR_REC 0x150000u
#define GR_LEN 0x400u
#define GR_TAB_1A 0x00131F14u /* st1a D_80131F14 */
#define GR_TAB_1D 0x00114DC0u /* st1d Subcity_gunner_handlers */

static u8 *gr_ram, *gr_seen;
static unsigned gr_case, gr_calls, gr_rands;
static u8 gr_seen_want[GR_LEN], gr_seen_got[GR_LEN];
static long long gr_rec_arg;

static void w16(u8 *p, u32 v) { u16 x = (u16)v; memcpy(p, &x, 2); }
static void w32(u8 *p, u32 v) { memcpy(p, &v, 4); }

static s32 gr_rand_value(void) { return (s32)(0x13570000u + gr_case * 0x1F3Bu + 0x8000u * (gr_case & 1)); }

static long long gr_gen(int kind, long long a, long long b, long long c) {
    (void)a; (void)b; (void)c;
    FT_CHECK(kind == FTG_RAND);
    gr_rands++;
    return gr_rand_value();
}

static void gr_handler(StgRec *rec) {
    u8 *r = gr_ram + GR_REC;
    gr_calls++;
    gr_rec_arg = (long long)((u8 *)rec - gr_ram);
    memcpy(gr_seen, r, GR_LEN);
    /* PS1-layout: dirties the byte +0x08 and the word +0x350 */
    r[0x08] = (u8)(r[0x08] ^ 0x5A);
    w32(r + 0x350, 0xDEADBEEFu ^ gr_case);
}

#define GR_FN_ADDR (PS1_KSEG0_BASE + 0x11000u)
static const Ps1FnEntry gr_r4_e[1] = {{GR_FN_ADDR, (void (*)(void))gr_handler}};
static const char *const gr_r4_n[1] = {"gr_handler"};
static const Ps1FnTable gr_r4_t = {gr_r4_e, gr_r4_n, 1, NULL, 0};

static void model(u8 *r) {
    /* PS1-layout: the record's asm offsets (the header comment lists them) */
    memmove(r + 0x2C, r + 0x14, 8);
    memmove(r + 0x34, r + 0x1C, 16);
    memmove(r + 0x5C, r + 0x54, 8);
    w16(r + 0x15E, 0x4210);
    gr_rands++;
    w16(r + 0x3B2, (u32)gr_rand_value());
    gr_handler((StgRec *)r);
    w32(r + 0x350, 0);
}

static void run(void (*fn)(ObjHdr *), u32 tab) {
    u8 *keep = malloc(PS1_RAM_SIZE), *want = malloc(PS1_RAM_SIZE);
    FT_CHECK(keep && want);
    if (!keep || !want) { free(keep); free(want); return; }
    memcpy(keep, ps1ram, PS1_RAM_SIZE);
    for (gr_case = 0; gr_case < 96; gr_case++) {
        unsigned j, n_want, r_want;
        long long a_want;
        u8 *r = ps1ram + GR_REC;
        for (j = 0; j < GR_LEN; j++) r[j] = (u8)(j * 67 + gr_case * 23 + 11);
        r[0x08] /* PS1-layout */ = (u8)(gr_case % 12);
        for (j = 0; j < 12; j++) w32(ps1ram + tab + 4 * j, GR_FN_ADDR);
        memcpy(want, ps1ram, PS1_RAM_SIZE);
        gr_ram = want; gr_seen = gr_seen_want; gr_calls = gr_rands = 0;
        model(want + GR_REC);
        n_want = gr_calls; r_want = gr_rands; a_want = gr_rec_arg;
        gr_ram = ps1ram; gr_seen = gr_seen_got; gr_calls = gr_rands = 0; gr_rec_arg = -1;
        fn((ObjHdr *)(ps1ram + GR_REC));
        FT_CHECK(memcmp(ps1ram, want, PS1_RAM_SIZE) == 0);
        FT_CHECK(gr_calls == n_want && gr_rands == r_want && gr_rec_arg == a_want);
        FT_CHECK(memcmp(gr_seen_got, gr_seen_want, GR_LEN) == 0);
    }
    memcpy(ps1ram, keep, PS1_RAM_SIZE);
    free(keep);
    free(want);
}

void functest_st1a_Stg_gunner_run(void) {
    FtGenHook *old_gen = ft_gen_hook;
    ft_gen_hook = gr_gen;
    pc_r4_install(&gr_r4_t);
    run(st1a__Stg_gunner_run, GR_TAB_1A);
    run(st1d__Stg_gunner_run, GR_TAB_1D);
    pc_r4_install(NULL);
    ft_gen_hook = old_gen;
}
