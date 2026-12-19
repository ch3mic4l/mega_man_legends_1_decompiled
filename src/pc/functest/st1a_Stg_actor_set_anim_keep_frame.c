/* DATA-OK: synthetic fixtures. Family 1066 (92 B, MATCHING, two copies: st13 Stg_actor_set_anim_keep_frame, st1a Stg_actor_set_anim_keep_frame; the
 * st1a body changed in m7-stgunblock4 r1's formlint repair). The model is written from the st1a asm (PS1-layout
 * offsets), never from the C: lbu r+0xAD == anim: Actor_anim_tick_b(r). Else Actor_anim_select_yaw_pose(r, anim, lbu r+0xA4), then
 * sb lbu r+0x0A + 1 (a reload after the call; 0xFF wraps to 0) at r+0x0A. */
#include "functest.h"
#include "wraps.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

void __real_st13__Stg_actor_set_anim_keep_frame(StgRec *, s32); /* the production bodies: the plain names are test doubles (FTG_D) */
void __real_st1a__Stg_actor_set_anim_keep_frame(StgRec *, s32);

#define KF_REC 0x150000u
typedef struct {
    long long kind, a, b, c;
    u8 rec[0xB0];
} KfCall;
static KfCall kf_want[2], kf_got[2], *kf_log;
static unsigned kf_n_want, kf_n_got, *kf_n;
static u8 *kf_ram;
static unsigned kf_case;

/* Actor_anim_select_yaw_pose and Actor_anim_tick_b (the generic hook): logged with the record; each rewrites the state byte so the
 * increment must reload it. */
static long long kf_gen(int kind, long long a, long long b, long long c) {
    KfCall *e = &kf_log[*kf_n < 2 ? *kf_n : 1];
    (*kf_n)++;
    e->kind = kind; e->a = (long long)((u8 *)(intptr_t)a - kf_ram); e->b = b; e->c = c;
    memcpy(e->rec, kf_ram + KF_REC, sizeof e->rec);
    kf_ram[KF_REC + 0x0A] /* PS1-layout */ = (u8)(kf_case % 3 == 0 ? 0xFF : kf_case * 7);
    return 0;
}

static void model(s32 anim) {
    u8 *r = kf_ram + KF_REC;
    if ((s32)r[0xAD] /* PS1-layout */ == anim) {
        kf_gen(FTG_2488, (long long)(intptr_t)r, 0, 0);
        return;
    }
    kf_gen(FTG_22A8, (long long)(intptr_t)r, anim, r[0xA4] /* PS1-layout */);
    r[0x0A] /* PS1-layout */ = (u8)(r[0x0A] /* PS1-layout */ + 1);
}

static void run(void (*fn)(StgRec *, s32)) {
    u8 *keep = malloc(PS1_RAM_SIZE), *want = malloc(PS1_RAM_SIZE);
    static const s32 anims[] = {0, 1, 0x0D, 0xFF, 0x100, -1, 0x80};
    unsigned j;
    FT_CHECK(keep && want);
    if (!keep || !want) { free(keep); free(want); return; }
    memcpy(keep, ps1ram, PS1_RAM_SIZE);
    for (kf_case = 0; kf_case < 84; kf_case++) {
        s32 anim = anims[kf_case % 7];
        for (j = 0; j < 0xB0; j++) ps1ram[KF_REC + j] = (u8)(j * 43 + kf_case * 19 + 7);
        if (kf_case % 2 == 0) ps1ram[KF_REC + 0xAD] /* PS1-layout */ = (u8)anim;
        memcpy(want, ps1ram, PS1_RAM_SIZE);
        memset(kf_want, 0, sizeof kf_want);
        memset(kf_got, 0, sizeof kf_got);
        kf_n_want = kf_n_got = 0;
        kf_ram = want; kf_log = kf_want; kf_n = &kf_n_want;
        model(anim);
        kf_ram = ps1ram; kf_log = kf_got; kf_n = &kf_n_got;
        fn((StgRec *)(ps1ram + KF_REC), anim);
        FT_CHECK(memcmp(ps1ram, want, PS1_RAM_SIZE) == 0);
        FT_CHECK(kf_n_got == kf_n_want);
        FT_CHECK(memcmp(kf_got, kf_want, sizeof kf_got) == 0);
    }
    memcpy(ps1ram, keep, PS1_RAM_SIZE);
    free(keep);
    free(want);
}

void functest_st1a_Stg_actor_set_anim_keep_frame(void) {
    FtGenHook *old = ft_gen_hook;
    ft_gen_hook = kf_gen;
    run(__real_st13__Stg_actor_set_anim_keep_frame);
    run(__real_st1a__Stg_actor_set_anim_keep_frame);
    ft_gen_hook = old;
}
