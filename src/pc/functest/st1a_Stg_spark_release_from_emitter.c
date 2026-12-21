/* DATA-OK: synthetic fixtures. Family 1118 (68 B, MATCHING, two copies: st13 Stg_spark_release_from_emitter, st1a Stg_spark_release_from_emitter; the
 * st1a body changed in m7-stgunblock4 r1's formlint repair). The model is written from the st1a asm (PS1-layout
 * offsets), never from the C: o = Nearobj_lookup_id(lb r+0x0C); sb lbu o+0x0C - 1 at o+0x0C (a byte: 0 wraps to 0xFF);
 * Pool_release_small_effect(r). */
#include "functest.h"
#include "wraps.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

void st13__Stg_spark_release_from_emitter(StgRec *);
void st1a__Stg_spark_release_from_emitter(StgRec *);

#define SR_REC 0x150000u
#define SR_OBJ 0x150100u
typedef struct {
    long long kind, a;
    u8 rec[0x10], obj[0x10];
} SrCall;
static SrCall sr_want[3], sr_got[3], *sr_log;
static unsigned sr_n_want, sr_n_got, *sr_n;
static u8 *sr_ram;

static SrCall *sr_next(long long kind, long long a) {
    SrCall *e = &sr_log[*sr_n < 3 ? *sr_n : 2];
    (*sr_n)++;
    e->kind = kind; e->a = a;
    memcpy(e->rec, sr_ram + SR_REC, sizeof e->rec);
    memcpy(e->obj, sr_ram + SR_OBJ, sizeof e->obj);
    return e;
}
static u8 *sr_lookup(s32 id) { sr_next(1000, id); return sr_ram + SR_OBJ; }
static void sr_pool(int kind, long long a) { sr_next(kind, (long long)((u8 *)(intptr_t)a - sr_ram)); }

static void model(void) {
    u8 *r = sr_ram + SR_REC, *o = sr_lookup((s8)r[0x0C] /* PS1-layout */);
    o[0x0C] /* PS1-layout */ = (u8)(o[0x0C] /* PS1-layout */ - 1);
    sr_pool(FTP_1988, (long long)(intptr_t)r);
}

static void run(void (*fn)(StgRec *)) {
    u8 *keep = malloc(PS1_RAM_SIZE), *want = malloc(PS1_RAM_SIZE);
    unsigned c, j;
    FT_CHECK(keep && want);
    if (!keep || !want) { free(keep); free(want); return; }
    memcpy(keep, ps1ram, PS1_RAM_SIZE);
    for (c = 0; c < 64; c++) {
        for (j = 0; j < 0x10; j++) { ps1ram[SR_REC + j] = (u8)(j * 7 + c * 11); ps1ram[SR_OBJ + j] = (u8)(j * 5 + c * 3); }
        ps1ram[SR_REC + 0x0C] /* PS1-layout */ = (u8)(c * 9 + 0x7C);
        ps1ram[SR_OBJ + 0x0C] /* PS1-layout */ = (u8)(c % 4 == 0 ? 0 : c * 13);
        memcpy(want, ps1ram, PS1_RAM_SIZE);
        memset(sr_want, 0, sizeof sr_want);
        memset(sr_got, 0, sizeof sr_got);
        sr_n_want = sr_n_got = 0;
        sr_ram = want; sr_log = sr_want; sr_n = &sr_n_want;
        model();
        sr_ram = ps1ram; sr_log = sr_got; sr_n = &sr_n_got;
        fn((StgRec *)(ps1ram + SR_REC));
        FT_CHECK(memcmp(ps1ram, want, PS1_RAM_SIZE) == 0);
        FT_CHECK(sr_n_got == sr_n_want);
        FT_CHECK(memcmp(sr_got, sr_want, sizeof sr_got) == 0);
    }
    memcpy(ps1ram, keep, PS1_RAM_SIZE);
    free(keep);
    free(want);
}

void functest_st1a_Stg_spark_release_from_emitter(void) {
    FtObjectLookup *old_lookup = ft_hook_Nearobj_lookup_id;
    FtPoolHook *old_pool = ft_hook_pool;
    ft_hook_Nearobj_lookup_id = sr_lookup;
    ft_hook_pool = sr_pool;
    run(st13__Stg_spark_release_from_emitter);
    run(st1a__Stg_spark_release_from_emitter);
    ft_hook_Nearobj_lookup_id = old_lookup;
    ft_hook_pool = old_pool;
}
