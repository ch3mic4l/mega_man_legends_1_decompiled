/* DATA-OK: synthetic fixtures. Family 936 (176 B, MATCHING, two copies in one unit: st06 St06_step_message_38_actor_cue_a and St06_step_message_38_actor_cue_b;
 * both bodies changed in m7-stgunblock5 r1's formlint repair: the (u8) cast on the `f00 | 2` store dropped). The model is
 * written from the st06 asm with the record's asm offsets (PS1-layout), never from the C:
 *   lw +0x10 == 1: sb lbu [lw +0x24] | 2 at [lw +0x24]. lw +0x10 (reloaded) == 0x10: sb 8 at [lw +0x24] + 0x0E, sb 1 at
 *   [lw +0x24 (reloaded)] + 0x0D, Moji_start_stage_message(0, 0x38). lw +0x10 (reloaded after the call) >= 0x20 (signed) and
 *   (lw D_80098A58 & 0x08000000) == 0: Scene_advance_script_record().
 * Moji_start_stage_message and Scene_advance_script_record are the recording doubles FTG_53A08 / FTG_F158 (the log holds each call's arguments and
 * a hash of the two records); the FTG_53A08 double rewrites +0x10, so the last test must reload it. */
#include "functest.h"
#include "wraps.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

void st06__St06_step_message_38_actor_cue_a(StgHdlRec *);
void st06__St06_step_message_38_actor_cue_b(StgHdlRec *);

#define MC_REC 0x150000u
#define MC_TGT 0x151000u
#define MC_LEN 0x40u
#define MC_FLG 0x00098A58u /* D_80098A58 */

typedef struct {
    int kind;
    long long a, b;
    u32 h;
} McCall;
static McCall mc_want[4], mc_got[4], *mc_log;
static unsigned mc_n_want, mc_n_got, *mc_n;
static u8 *mc_ram;
static unsigned mc_case;

static void w32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static u32 r32(const u8 *p) { u32 x; memcpy(&x, p, 4); return x; }

static u32 mc_hash(const u8 *ram) {
    u32 h = 2166136261u, k;
    for (k = 0; k < MC_LEN; k++) h = (h ^ ram[MC_REC + k]) * 16777619u;
    for (k = 0; k < MC_LEN; k++) h = (h ^ ram[MC_TGT + k]) * 16777619u;
    return h;
}

static long long mc_gen(int kind, long long a, long long b, long long c) {
    unsigned k = *mc_n;
    McCall *e = &mc_log[k < 4 ? k : 3];
    (void)c;
    FT_CHECK(kind == FTG_53A08 || kind == FTG_F158);
    (*mc_n)++;
    e->kind = kind;
    e->a = kind == FTG_53A08 ? a : 0;
    e->b = kind == FTG_53A08 ? b : 0;
    e->h = mc_hash(mc_ram);
    /* PS1-layout: the word +0x10 of the handler record */
    if (kind == FTG_53A08) w32(mc_ram + MC_REC + 0x10, (mc_case & 2) ? 0x20u + mc_case : 0x1Fu);
    return 0;
}

static void model(u8 *ram) {
    u8 *r = ram + MC_REC;
    /* PS1-layout: the record's asm offsets (the header comment lists them) */
    if (r32(r + 0x10) == 1) { u8 *t = ram + (r32(r + 0x24) - PS1_KSEG0_BASE); t[0] = (u8)(t[0] | 2); } /* PS1-layout */
    if (r32(r + 0x10) == 0x10) { /* PS1-layout */
        ram[r32(r + 0x24) - PS1_KSEG0_BASE + 0x0E] = 8; /* PS1-layout */
        ram[r32(r + 0x24) - PS1_KSEG0_BASE + 0x0D] = 1; /* PS1-layout */
        mc_gen(FTG_53A08, 0, 0x38, 0);
    }
    if ((s32)r32(r + 0x10) >= 0x20 && (r32(ram + MC_FLG) & 0x08000000u) == 0) mc_gen(FTG_F158, 0, 0, 0); /* PS1-layout */
}

static void run(void (*fn)(StgHdlRec *)) {
    static const u32 f10s[] = {1, 0x10, 0x1F, 0x20, 0x21, 0x7FFFFFFFu, 0xFFFFFFFFu, 1u << 31, 0, 2, 0x110, 0x101};
    static const u32 flgs[] = {0, 0x08000000u, 0xF7FFFFFFu, 0xFFFFFFFFu};
    u8 *keep = malloc(PS1_RAM_SIZE), *want = malloc(PS1_RAM_SIZE);
    FT_CHECK(keep && want);
    if (!keep || !want) { free(keep); free(want); return; }
    memcpy(keep, ps1ram, PS1_RAM_SIZE);
    for (mc_case = 0; mc_case < 96; mc_case++) {
        unsigned j;
        for (j = 0; j < MC_LEN; j++) {
            ps1ram[MC_REC + j] = (u8)(j * 67 + mc_case * 23 + 11);
            ps1ram[MC_TGT + j] = (u8)(j * 41 + mc_case * 7 + 3);
        }
        /* PS1-layout: the words +0x10 and +0x24 of the handler record */
        w32(ps1ram + MC_REC + 0x10, f10s[mc_case % 12]);
        w32(ps1ram + MC_REC + 0x24, PS1_KSEG0_BASE + MC_TGT);
        w32(ps1ram + MC_FLG, flgs[(mc_case / 12) % 4] ^ (mc_case & 0x10 ? 0x00010000u : 0));
        memcpy(want, ps1ram, PS1_RAM_SIZE);
        memset(mc_want, 0, sizeof mc_want);
        memset(mc_got, 0, sizeof mc_got);
        mc_n_want = mc_n_got = 0;
        mc_ram = want; mc_log = mc_want; mc_n = &mc_n_want;
        model(want);
        mc_ram = ps1ram; mc_log = mc_got; mc_n = &mc_n_got;
        fn((StgHdlRec *)(ps1ram + MC_REC));
        FT_CHECK(memcmp(ps1ram, want, PS1_RAM_SIZE) == 0);
        FT_CHECK(mc_n_got == mc_n_want);
        FT_CHECK(memcmp(mc_got, mc_want, sizeof mc_got) == 0);
    }
    memcpy(ps1ram, keep, PS1_RAM_SIZE);
    free(keep);
    free(want);
}

void functest_st06_St06_step_message_38_actor_cue_a(void) {
    FtGenHook *old_gen = ft_gen_hook;
    ft_gen_hook = mc_gen;
    run(st06__St06_step_message_38_actor_cue_a);
    run(st06__St06_step_message_38_actor_cue_b);
    ft_gen_hook = old_gen;
}
