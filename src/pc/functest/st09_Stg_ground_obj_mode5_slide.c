/* DATA-OK: synthetic fixtures. Family 488 (284 B, MATCHING, three copies: st09 Stg_ground_obj_mode5_slide, st13 Stg_ground_obj_mode5_slide,
 * st1a Stg_ground_obj_mode5_slide; the st09 and st1a bodies changed in m7-stgunblock5 r1's formlint repair: the D12 identical
 * if/else arms replaced by the st13 copy's plain form). The model is written from the st09 asm with the record's
 * asm offsets (PS1-layout), never from the C:
 *   v = rsin(lw +0x354 + 0x800); sh lhu +0x14 + (v * 5 >> 12) at +0x14; v = rcos(lw +0x354 + 0x800);
 *   sh lhu +0x18 + (v * 5 >> 12) at +0x18. lb +0xA7 >= 0: return. lh +0x6E != 0: sb (lhu +0x348 & 8 ? 0xF : 0xC)
 *   at +0xAC, sh 0 at +0x34C, sb lbu +0x09 + 1 at +0x09. Else p = Pool_take_class80_object(); p != 0: sb 5 at p+0, 0x80 at p+2,
 *   0x41 at p+3, the 8 bytes +0x14..+0x1B to p+0x38; then sb 7 at +0x08, sb 0 at +0x09. */
#include "functest.h"
#include "wraps.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

void st09__Stg_ground_obj_mode5_slide(StgRec *);
void st13__Stg_ground_obj_mode5_slide(StgRec *);
void st1a__Stg_ground_obj_mode5_slide(StgRec *);

#define MS_REC 0x150000u
#define MS_FX 0x152000u
#define MS_LEN 0x360u
#define MS_FXLEN 0x60u
typedef struct {
    int kind;
    s32 a;
} MsCall;
static MsCall ms_want[4], ms_got[4], *ms_log;
static unsigned ms_n_want, ms_n_got, *ms_n;
static u8 *ms_ram;
static unsigned ms_case;

static void w16(u8 *p, u32 v) { u16 x = (u16)v; memcpy(p, &x, 2); }
static u32 r16(const u8 *p) { u16 x; memcpy(&x, p, 2); return x; }
static s32 r32(const u8 *p) { s32 x; memcpy(&x, p, 4); return x; }

static void ms_record(int kind, s32 a) {
    unsigned k = *ms_n;
    MsCall *e = &ms_log[k < 4 ? k : 3];
    (*ms_n)++;
    e->kind = kind;
    e->a = a;
}

/* rsin / rcos: a value table by case so that sign, magnitude and the >> 12 rounding vary; Pool_take_class80_object: no
 * object on every third case, else the fixed effect slot. */
static long long ms_hook(int kind, long long a, long long b, long long c) {
    static const s32 trig[] = {0, 0x1000, -0x1000, 0x7FF, -0x7FF, 0xCCD, -0x333, 1, -1, 0x999, -0xFFF, 0x334};
    (void)b; (void)c;
    switch (kind) {
    case FTG_RSIN:
        ms_record(kind, (s32)a);
        return trig[ms_case % 12];
    case FTG_RCOS:
        ms_record(kind, (s32)a);
        return trig[(ms_case * 7 + 3) % 12];
    case FTG_31618:
        ms_record(kind, 0);
        return ms_case % 3 == 2 ? 0 : (long long)(intptr_t)(ms_ram + MS_FX);
    }
    FT_CHECK(0);
    return 0;
}

static void model(void) {
    u8 *r = ms_ram + MS_REC;
    s32 v;
    v = (s32)ms_hook(FTG_RSIN, r32(r + 0x354 /* PS1-layout */) + 0x800, 0, 0);
    w16(r + 0x14 /* PS1-layout */, r16(r + 0x14 /* PS1-layout */) + (u32)((v * 5) >> 12));
    v = (s32)ms_hook(FTG_RCOS, r32(r + 0x354 /* PS1-layout */) + 0x800, 0, 0);
    w16(r + 0x18 /* PS1-layout */, r16(r + 0x18 /* PS1-layout */) + (u32)((v * 5) >> 12));
    if ((s8)r[0xA7] /* PS1-layout */ >= 0) return;
    if (r16(r + 0x6E /* PS1-layout */) != 0) {
        r[0xAC] /* PS1-layout */ = (r16(r + 0x348 /* PS1-layout */) & 8) ? 0xF : 0xC;
        w16(r + 0x34C /* PS1-layout */, 0);
        r[0x09] /* PS1-layout */ = (u8)(r[0x09] /* PS1-layout */ + 1);
        return;
    }
    {
        u8 *p = (u8 *)(intptr_t)ms_hook(FTG_31618, 0, 0, 0);
        if (p != NULL) {
            /* PS1-layout: the effect record's asm offsets +0, +2, +3 and +0x38 */
            p[0] = 5;
            p[2] = 0x80;
            p[3] = 0x41;
            memcpy(p + 0x38, r + 0x14 /* PS1-layout */, 8);
        }
    }
    r[0x08] /* PS1-layout */ = 7;
    r[0x09] /* PS1-layout */ = 0;
}

static void run(void (*fn)(StgRec *)) {
    u8 *keep = malloc(PS1_RAM_SIZE), *want = malloc(PS1_RAM_SIZE);
    FT_CHECK(keep && want);
    if (!keep || !want) { free(keep); free(want); return; }
    memcpy(keep, ps1ram, PS1_RAM_SIZE);
    for (ms_case = 0; ms_case < 144; ms_case++) {
        unsigned j;
        u8 *r = ps1ram + MS_REC, *fx = ps1ram + MS_FX;
        for (j = 0; j < MS_LEN; j++) r[j] = (u8)(j * 67 + ms_case * 23 + 11);
        for (j = 0; j < MS_FXLEN; j++) fx[j] = (u8)(j * 29 + ms_case * 5 + 3);
        /* fA7 sign, f6E zero or not (each half byte), sub flags mask 0x08 */
        r[0xA7] /* PS1-layout */ = (u8)((ms_case / 3) % 2 ? 0x80 + ms_case : ms_case & 0x7F);
        w16(r + 0x6E /* PS1-layout */, (ms_case / 6) % 3 == 0 ? 0 : (ms_case / 6) % 3 == 1 ? 0x100 : 1);
        w16(r + 0x348 /* PS1-layout */, (ms_case / 18) % 2 ? 0xFFF7u ^ (ms_case << 4) : 0x0008u | (ms_case << 5));
        memcpy(want, ps1ram, PS1_RAM_SIZE);
        memset(ms_want, 0, sizeof ms_want);
        memset(ms_got, 0, sizeof ms_got);
        ms_n_want = ms_n_got = 0;
        ms_ram = want; ms_log = ms_want; ms_n = &ms_n_want;
        model();
        ms_ram = ps1ram; ms_log = ms_got; ms_n = &ms_n_got;
        fn((StgRec *)(ps1ram + MS_REC));
        FT_CHECK(memcmp(ps1ram, want, PS1_RAM_SIZE) == 0);
        FT_CHECK(ms_n_got == ms_n_want);
        FT_CHECK(memcmp(ms_got, ms_want, sizeof ms_got) == 0);
    }
    memcpy(ps1ram, keep, PS1_RAM_SIZE);
    free(keep);
    free(want);
}

void functest_st09_Stg_ground_obj_mode5_slide(void) {
    FtGenHook *old = ft_hook_debris;
    ft_hook_debris = ms_hook;
    run(st09__Stg_ground_obj_mode5_slide);
    run(st13__Stg_ground_obj_mode5_slide);
    run(st1a__Stg_ground_obj_mode5_slide);
    ft_hook_debris = old;
}
