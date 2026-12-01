/* DATA-OK: synthetic fixtures, expected calls derived from the asm. Family 1083 Stg_floater_collect (84 B, MATCHING,
 * two copies: st05 (was func_80123094), st0e (was func_80105FA0); the st05 body changed in m7-stgunblock6 r1's
 * formlint repair: the (u8) cast on the state increment dropped, the st0e copy's form). The model is written from
 * the st05 asm with the record's asm offsets (PS1-layout), never from the C:
 *   lbu +0x0A; nonzero -> return. Else jal Pool_defer_class60_free (a0 = the record); jal func_8001DA8C with a0 = 0x611 in its
 *   delay slot; then lbu +0x0A again, + 1, sb at +0x0A.
 * So the state byte is read again after the two calls: the pool double writes a marker into it in half the cases
 * (the result is the marker + 1). Both callees are recording doubles (ft_hook_pool FTP_18D8, ft_gen_hook FTG_DA8C);
 * any other generic call is logged too and fails the order check. */
#include "functest.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include "wraps.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

void st05__Stg_floater_collect(StgRec *);
void st0e__Stg_floater_collect(StgRec *);

#define FC_REC 0x150000u
#define FC_LEN 0x110u

static struct { int n; int kind[8]; long long a[8]; } fc_log;
static int fc_mark; /* the value the pool double stores into the state byte, or -1 */

static void fc_pool(int kind, long long a) {
    if (fc_log.n < 8) { fc_log.kind[fc_log.n] = 1000 + kind; fc_log.a[fc_log.n] = a; fc_log.n++; }
    if (fc_mark >= 0) (ps1ram + FC_REC)[0x0A] = (u8)fc_mark; /* PS1-layout: the state byte */
}

static long long fc_gen(int kind, long long a, long long b, long long c) {
    (void)b; (void)c;
    if (fc_log.n < 8) { fc_log.kind[fc_log.n] = kind; fc_log.a[fc_log.n] = a; fc_log.n++; }
    return 0;
}

static void run(void (*fn)(StgRec *)) {
    static const u8 states[] = {0, 1, 2, 0xFF, 0, 0x80, 0, 0x7F};
    u8 *keep = malloc(PS1_RAM_SIZE), *want = malloc(PS1_RAM_SIZE);
    FtGenHook *og = ft_gen_hook;
    FtPoolHook *op = ft_hook_pool;
    unsigned c;
    FT_CHECK(keep && want);
    if (!keep || !want) { free(keep); free(want); return; }
    memcpy(keep, ps1ram, PS1_RAM_SIZE);
    ft_gen_hook = fc_gen;
    ft_hook_pool = fc_pool;
    for (c = 0; c < 32; c++) {
        unsigned j;
        u8 *r = ps1ram + FC_REC;
        u8 st = states[c % 8];
        for (j = 0; j < FC_LEN; j++) r[j] = (u8)(j * 41 + c * 13 + 5);
        r[0x0A] = st; /* PS1-layout: the state byte */
        fc_mark = (c / 8) % 2 ? (int)((c * 37 + 9) & 0xFF) : -1;
        memset(&fc_log, 0, sizeof fc_log);
        memcpy(want, ps1ram, PS1_RAM_SIZE);
        if (st == 0) /* PS1-layout: the state byte */
            want[FC_REC + 0x0A] = (u8)((fc_mark >= 0 ? fc_mark : 0) + 1);
        fn((StgRec *)r);
        FT_CHECK(memcmp(ps1ram, want, PS1_RAM_SIZE) == 0);
        if (st == 0) {
            FT_CHECK(fc_log.n == 2);
            FT_CHECK(fc_log.kind[0] == 1000 + FTP_18D8 && fc_log.a[0] == (long long)(intptr_t)r);
            FT_CHECK(fc_log.kind[1] == FTG_DA8C && fc_log.a[1] == 0x611);
        } else {
            FT_CHECK(fc_log.n == 0);
        }
    }
    ft_gen_hook = og;
    ft_hook_pool = op;
    memcpy(ps1ram, keep, PS1_RAM_SIZE);
    free(keep);
    free(want);
}

void functest_st05_Stg_floater_collect(void) {
    run(st05__Stg_floater_collect);
    run(st0e__Stg_floater_collect);
}
