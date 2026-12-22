/* DATA-OK: synthetic fixture; offsets and call order transcribed from the PS1 asm (st0e/stage_entry_and_cutscene/Stg_title_controller_run.s, the
 * same asm as st14 Stg_title_controller_run, the 116 B family: a copy of that one's test with the st0e table and callee).
 * The handler selected by unsigned byte +9 runs first; signed byte +D is read AFTER
 * it returns. Zero calls 80032488; 10D8 always receives (record, record+500).
 * Recording doubles also change bytes, making the reread and call order observable.
 * Compare the complete RAM image, scratchpad, arguments and entry snapshots. */
#include "functest.h"
#include "wraps.h"
#include "objhdr.h"
#include "ovl/stgrec.h"
#include "memmap.h"
#include "r4.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>

void st0e__Stg_title_controller_run(ObjHdr *);
void __real_st0e__Stg_step_model_row_sequence_pair(void *, void *);

#define TAB 0x110150u /* St0e_title_controller_phases */
#define SIZE 0x540u
#define HANDLER (PS1_KSEG0_BASE + 0x12340u)
typedef struct { u32 kind, a, b; u8 rec[SIZE]; } Call;
typedef struct { unsigned n; Call c[3]; } Log;
static u8 saved[PS1_RAM_SIZE], image[PS1_RAM_SIZE], initial[PS1_RAM_SIZE];
static u8 scratch[PS1_SCRATCH_SIZE];
static Log actual, expected;
static u32 rec;
static u8 after;
static int active;

static void record(Log *log, u8 *ram, u32 kind, u32 a, u32 b) {
    if (log->n < 3) {
        Call *c = &log->c[log->n];
        c->kind = kind; c->a = a; c->b = b;
        memcpy(c->rec, ram + rec, SIZE);
    }
    ++log->n;
}
/* Exact type of the dispatch table call: void(StgRec *). */
static void handler(StgRec *r) {
    record(&actual, ps1ram, 1, (u32)((u8 *)r - ps1ram), 0);
    ((u8 *)r)[0xD] = after; /* PS1-layout */
    ((u8 *)r)[9] ^= 1; /* PS1-layout */
}
static StgFn *const typed_handler = handler;
static const Ps1FnEntry entries[] = {{HANDLER, (void (*)(void))handler}};
static const char *const names[] = {"fakematch3_st0e_handler"};
static const Ps1FnTable table = {entries, names, 1, NULL, 0};
static long long hook(int kind, long long a, long long b, long long c) {
    (void)b; (void)c;
    record(&actual, ps1ram, kind == FTG_2488 ? 2 : 99,
           (u32)((u8 *)(intptr_t)a - ps1ram), 0);
    ps1ram[rec + 0x510] ^= 0x5A;
    return 0;
}
/* Fixture-gated same-overlay double; every other fixture calls the real callee. */
void st0e__Stg_step_model_row_sequence_pair(void *r, void *sub) {
    if (!active) { __real_st0e__Stg_step_model_row_sequence_pair(r, sub); return; }
    record(&actual, ps1ram, 3, (u32)((u8 *)r - ps1ram), (u32)((u8 *)sub - ps1ram));
    ps1ram[rec + 0x511] ^= 0xA5;
}
static void model(unsigned flaw) {
    u8 old = image[rec + 0xD];
    record(&expected, image, 1, rec, 0);
    image[rec + 0xD] = after;
    image[rec + 9] ^= 1;
    if ((flaw == 1 ? old : after) == 0) {
        record(&expected, image, 2, rec, 0);
        image[rec + 0x510] ^= 0x5A;
    }
    record(&expected, image, 3, rec, rec + (flaw == 2 ? 0x504u : 0x500u));
    image[rec + 0x511] ^= 0xA5;
}
void functest_st0e_Stg_title_controller_run(void) {
    static const u8 values[] = {0, 1, 0x80, 0xFF};
    unsigned p, idx, before, next, i, flaw, kills[3] = {0};
    FtGenHook *old_hook = ft_gen_hook;
    memcpy(saved, ps1ram, sizeof saved);
    memcpy(scratch, g_scratch, sizeof scratch);
    FT_CHECK(FT_SAME_TYPE(typed_handler, (StgFn *)0));
    pc_r4_install(&table);
    ft_gen_hook = hook; active = 1;
    for (p = 0; p < 2; ++p) for (idx = 0; idx < 6; ++idx)
    for (before = 0; before < 4; ++before) for (next = 0; next < 4; ++next) {
        rec = 0x1E0000u + p * 0x2000u; after = values[next];
        /* Different entries carry different valid code addresses, so a wrong index aborts. */
        memset(ps1ram, 0x6D, PS1_RAM_SIZE);
        for (i = 0; i < 6; ++i) {
            u32 addr = i == idx ? HANDLER : (PS1_KSEG0_BASE + 0x12344u);
            memcpy(ps1ram + TAB + 4 * i, &addr, 4);
        }
        ps1ram[rec + 9] = (u8)idx;
        ps1ram[rec + 0xD] = values[before];
        memcpy(initial, ps1ram, sizeof initial);
        memset(&actual, 0, sizeof actual); memset(&expected, 0, sizeof expected);
        memcpy(image, initial, sizeof image); model(0);
        st0e__Stg_title_controller_run((ObjHdr *)(ps1ram + rec));
        FT_CHECK(actual.n == (after == 0 ? 3u : 2u));
        FT_CHECK(actual.c[0].kind == 1 && actual.c[actual.n - 1].kind == 3);
        FT_CHECK(memcmp(&actual, &expected, sizeof actual) == 0);
        FT_CHECK(memcmp(ps1ram, image, sizeof image) == 0);
        FT_CHECK(memcmp(g_scratch, scratch, sizeof scratch) == 0);
        for (flaw = 1; flaw <= 2; ++flaw) {
            memcpy(image, initial, sizeof image); memset(&expected, 0, sizeof expected);
            model(flaw);
            if (memcmp(&actual, &expected, sizeof actual) || memcmp(ps1ram, image, sizeof image)) ++kills[flaw];
        }
    }
    FT_CHECK(kills[1] > 0 && kills[2] > 0);
    active = 0; ft_gen_hook = old_hook; pc_r4_install(NULL);
    memcpy(ps1ram, saved, sizeof saved); memcpy(g_scratch, scratch, sizeof scratch);
}
