/* DATA-OK: test fixtures, not game data. Synthetic RAM, record and scene words.
 * Independent asm model of st19 St19_step_group_0B_actor_cues (a scene-script step, the twin of St19_step_group_09_actor_cues): the three
 * position copies and the fAC byte copy, the f08 == 0 set-up (stores in asm order,
 * Table_lookup_entry_stage first, the two sub-record inits, f08 reloaded after them), the
 * dispatch call, the switch on D_800C4C50 read after it (jtbl_80100514: every case
 * arm, the word at +0x10 of the scene record reloaded after each call) and the tail
 * call before the increment of the sub-record's first halfword. Every call is logged
 * with a snapshot of the record and the scene words. All raw offsets are
 * PS1-layout accesses into complete synthetic RAM. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "memmap.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "st19_scriptcur_real.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
void st19__St19_step_group_0B_actor_cues(ObjHdr *);
void __real_st19__Stg_start_first_script_cursor_b(void *, St19ScriptCur *, s32);
void __real_st19__Stg_start_second_script_cursor_b(void *, St19ScriptCur *, s32);
void __real_st19__Stg_step_model_row_script_pair_2A_40(StgRec *, St19ScriptCur *);
extern u32 St19_first_script_cursor_scripts_b[], St19_second_script_cursor_scripts_b[]; /* the initialisers' tables, in the synthetic RAM */
#define TABA 0x11A378u        /* St19_first_script_cursor_scripts_b, the first script's table */
#define TABB 0x11A308u        /* St19_second_script_cursor_scripts_b, the second script's */
#define NTABA 12
/* the stepper's sound ids (first, second script) and Math_pack_divmod_scaled's constant arguments */
static const u32 SNDK[5] = {0x110010, 0x130012, 0x2A, 0x40, 6};
#define NTABB 28
#define ACT 0x1B0000u            /* the record; its sub-record at +0x4E0 */
#define SUB (ACT + 0x4E0u)
#define SCENE 0x000C4C48u        /* D_800C4C48 */
#define SEL (SCENE + 8u)         /* D_800C4C50, the switch byte */
#define W (SCENE + 0x10u)        /* the compared scene word */
#define KA FTG_ST19_6060         /* Stg_start_first_script_cursor_b(h, sub, index) */
#define KB FTG_ST19_6038         /* Stg_start_second_script_cursor_b(h, sub, index) */
#define KDISP FTG_ST19_5888
#define KEND FTG_ST19_6088
#define NFLAW 10
#define NLOG 24
typedef struct { u32 cmp; int n; int k[2]; u32 idx[2]; } Arm;
typedef struct { u32 sel; int narm; Arm arm[10]; } Case;
/* jtbl_80100514's arms, read from the asm (selectors 0..0x11; the others go to the tail) */
static const Case cases[] = {
    {0, 10, {{1, 1, {KA}, {0}}, {0x32, 1, {KB}, {0}}, {0x46, 1, {KB}, {0}}, {0x5A, 1, {KB}, {0}}, {0x6E, 1, {KB}, {0}},
             {0x82, 1, {KB}, {0}}, {0x96, 1, {KB}, {0}}, {0xD2, 1, {KB}, {0}}, {0xE6, 1, {KB}, {0}}, {0xFA, 1, {KB}, {0}}}},
    {1, 3, {{1, 1, {KB}, {0}}, {0xA, 1, {KB}, {0}}, {0x1E, 2, {KB, KA}, {1, 2}}}},
    {3, 1, {{1, 2, {KA, KB}, {3, 2}}}},
    {4, 3, {{1, 2, {KB, KA}, {2, 3}}, {0xA, 1, {KB}, {3}}, {0x14, 2, {KB, KA}, {4, 4}}}},
    {6, 8, {{1, 1, {KA}, {5}}, {0x14, 1, {KB}, {6}}, {0x3C, 1, {KB}, {0x11}}, {0x5A, 1, {KB}, {0x11}}, {0xC8, 1, {KB}, {0x12}},
            {0x118, 1, {KB}, {0x12}}, {0x145, 1, {KB}, {0x13}}, {0x186, 1, {KB}, {0x14}}}},
    {7, 2, {{1, 1, {KA}, {3}}, {5, 1, {KB}, {2}}}},
    {8, 8, {{1, 1, {KA}, {6}}, {5, 1, {KB}, {7}}, {0x14, 1, {KB}, {8}}, {0x46, 1, {KB}, {0x15}}, {0xAA, 1, {KB}, {0x16}},
            {0xFA, 1, {KB}, {0x17}}, {0x12C, 1, {KB}, {0x17}}, {0x17C, 1, {KB}, {0x18}}}},
    {9, 4, {{1, 2, {KB, KA}, {9, 7}}, {0xA, 1, {KB}, {0xA}}, {0x20, 2, {KB, KA}, {0xC, 8}}, {0x32, 2, {KB, KA}, {0xD, 9}}}},
    {15, 4, {{1, 2, {KB, KA}, {0xC, 7}}, {0x28, 2, {KB, KA}, {0xE, 0xA}}, {0x46, 1, {KB}, {0xE}}, {0x6E, 1, {KB}, {0x1A}}}},
    {17, 2, {{1, 2, {KB, KA}, {0xF, 0xB}}, {0xE6, 1, {KB}, {5}}}},
};
#define NCASE (int)(sizeof cases / sizeof cases[0])
static u8 initial[PS1_RAM_SIZE], expected[PS1_RAM_SIZE], flawed[PS1_RAM_SIZE];
static u8 scratch_expected[PS1_SCRATCH_SIZE], *ram;
static u32 seed = 0x58C4;
static u32 rnd(void) { seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5; return seed; }
static u16 h(u32 o) { u16 v; memcpy(&v, ram + o, 2); return v; }
static u32 w(u32 o) { u32 v; memcpy(&v, ram + o, 4); return v; }
static void sh(u32 o, u32 v) { u16 a = (u16)v; memcpy(ram + o, &a, 2); }
static void sw(u32 o, u32 v) { memcpy(ram + o, &v, 4); }
static void cp(u32 dst, u32 src, u32 n) { memcpy(ram + dst, ram + src, n); }
static u32 hoff(long long p) { return p ? (u32)((const u8 *)(intptr_t)p - ps1ram) : 0; }
static u32 hash(void) { u32 a = 0, i; for (i = 0; i < 0x500; i++) a = a * 33 + ram[ACT + i]; for (i = 0; i < 0x20; i++) a = a * 33 + ram[SCENE + i]; return a; }
typedef struct { int kind; u32 a, b, c, hash; } Event;
static Event logs[3][NLOG];
static int which, nlog;
static u32 wseq[16], wpos, sel_after;
static int hits[NCASE][10], init_hits, none_hits; /* model(0) coverage: every arm, the set-up, no case */
/* The log entry, then the double's side effect (the same in the model and the run): an
 * init call sets a new scene word and changes f08, the dispatch sets the switch byte and
 * the word, the tail call changes the halfword the function increments after it. */
static int real; /* 1: the real-callee mode (real_cases) */
static void real_callee(int kind, u32 a, u32 b, u32 c);
static void call(int kind, u32 a, u32 b, u32 c) {
    Event ev = {kind, a, b, c, hash()};
    if (nlog < NLOG) logs[which][nlog] = ev;
    nlog++;
    if (real && (kind == KA || kind == KB || kind == KEND)) { real_callee(kind, a, b, c); return; }
    if (kind == KA || kind == KB) { sw(W, wseq[wpos++ & 15]); ram[ACT + 8] += 0x35; }
    else if (kind == KDISP) { ram[SEL] = (u8)sel_after; sw(W, wseq[wpos++ & 15]); }
    else if (kind == KEND) sh(SUB, h(SUB) * 5u + 0x1234u);
}
static long long hook(int kind, long long a, long long b, long long c) { call(kind, hoff(a), hoff(b), (u32)c); return 0; }
/* The asm, store by store; flaw > 0 is a control that must be caught. */
static void model(int flaw) {
    u32 sel, wv, idx; int c, a, j;
    cp(ACT + 0x2C, ACT + 0x14, 8);
    cp(ACT + 0x34, ACT + 0x1C, 0x10);
    cp(ACT + 0x5C, ACT + 0x54, 8);
    if (flaw != 8) ram[ACT + 0xAD] = ram[ACT + 0xAC];
    if (ram[ACT + 8] == 0) {
        if (!flaw) init_hits++;
        if (flaw != 1) call(FTG_F9C4, ACT, 0, 0);
        sw(ACT + 0x158, 0x02000200u);
        if (flaw == 1) call(FTG_F9C4, ACT, 0, 0);
        if (flaw == 2) { sh(ACT + 0x15E, 0x4210); sw(ACT + 0x15C, 0x200); }
        else { sw(ACT + 0x15C, 0x200); sh(ACT + 0x15E, 0x4210); }
        sw(ACT + 0x78, 0); ram[ACT + 0xAC] = 0; ram[ACT + 0xAD] = 0xFF;
        sh(ACT + 0x4E2, 0); sh(ACT + 0x4E0, 0);
        if (flaw == 4) ram[ACT + 8]++;
        if (flaw == 3) { call(KB, ACT, SUB, 0x1B); call(KA, ACT, SUB, 0); }
        else { call(KA, ACT, SUB, 0); call(KB, ACT, SUB, 0x1B); }
        if (flaw != 4) ram[ACT + 8]++;
    }
    sel = ram[SEL];
    call(KDISP, ACT, 0, 0);
    if (flaw != 10) sel = ram[SEL];
    wv = w(W);
    for (c = 0; c < NCASE; c++) if (cases[c].sel == sel && !(flaw == 9 && sel == 17)) break;
    if (c == NCASE && !flaw) none_hits++;
    if (c < NCASE)
        for (a = 0; a < cases[c].narm; a++)
            if ((flaw == 5 ? wv : w(W)) == cases[c].arm[a].cmp) {
                if (!flaw) hits[c][a]++;
                for (j = 0; j < cases[c].arm[a].n; j++) {
                    idx = cases[c].arm[a].idx[j];
                    if (flaw == 6 && sel == 8 && a == 6) idx = 0x18;
                    call(cases[c].arm[a].k[j], ACT, SUB, idx);
                }
            }
    if (flaw == 7) { sh(SUB, h(SUB) + 1); call(KEND, ACT, SUB, 0); }
    else { call(KEND, ACT, SUB, 0); sh(SUB, h(SUB) + 1); }
}
static void fixture(u32 i) {
    static const u8 others[] = {2, 5, 10, 11, 12, 13, 14, 16};
    u32 j, m; int c;
    ram = initial;
    for (j = 0; j < PS1_RAM_SIZE; j++) ram[j] = (u8)(j * 29u + i * 7u);
    for (j = 0; j < 0x500; j++) ram[ACT + j] = (u8)rnd();
    for (j = 0; j < 0x20; j++) ram[SCENE + j] = (u8)rnd();
    ram[ACT + 8] = i % 2 ? (u8)(rnd() | 1) : 0;
    m = i % 14;
    if (m < 10) sel_after = cases[m].sel;
    else if (m == 10) sel_after = others[rnd() % sizeof others];
    else if (m == 11) sel_after = 0x12 + rnd() % 0xEE;
    else if (m == 12) sel_after = 0x12;
    else sel_after = cases[rnd() % NCASE].sel;
    if (ram[SEL] == sel_after) ram[SEL] ^= 0x40;
    for (c = 0; c < NCASE && cases[c].sel != sel_after; c++) {}
    for (j = 0; j < 16; j++) {
        if (c < NCASE && rnd() % 2) wseq[j] = cases[c].arm[(i / 7 + j) % cases[c].narm].cmp; /* walk the arms in order */
        else if (c < NCASE && rnd() % 4) wseq[j] = cases[c].arm[rnd() % cases[c].narm].cmp;
        else if (rnd() % 2) wseq[j] = rnd();
        else wseq[j] = cases[rnd() % NCASE].arm[0].cmp;
    }
}
/* The real-callee mode (m7-incview1fix2): the run forwards the initialisers and the stepper to their production bodies,
 * the model runs st19_scriptcur_real.h's; several frames per fixture on the same RAM, so the cursors walk their scripts. */
static void real_callee(int kind, u32 a, u32 b, u32 c) {
    rc_which = which;
    if (which == 1) {
        if (kind == KA) __real_st19__Stg_start_first_script_cursor_b(ps1ram + a, (St19ScriptCur *)(ps1ram + b), (s32)c);
        else if (kind == KB) __real_st19__Stg_start_second_script_cursor_b(ps1ram + a, (St19ScriptCur *)(ps1ram + b), (s32)c);
        else __real_st19__Stg_step_model_row_script_pair_2A_40((StgRec *)(ps1ram + a), (St19ScriptCur *)(ps1ram + b));
    } else if (kind == KA) rc_init(ram, b, 0, TABA, c);
    else if (kind == KB) rc_init(ram, b, 1, TABB, c);
    else rc_step(ram, a, b, SNDK);
}
#define NFRAME 12
#define NRFLAW 4
static void real_fixture(u32 i) {
    fixture(i);
    rc_scripts(initial, rnd, TABA, NTABA, TABB, NTABB);
    if (ram[ACT + 8] != 0) rc_cursor(initial, SUB, rnd);
}
/* One frame of the model (which 0 or 2) or of the run (which 1). */
static void real_frame(int w) {
    which = w; rc_which = w; nlog = 0;
    if (w == 1) {
        ram = ps1ram; ft_gen_hook = hook; ft_hook_anim = rc_anim;
        st19__St19_step_group_0B_actor_cues((ObjHdr *)(ps1ram + ACT));
        ft_gen_hook = NULL; ft_hook_anim = NULL;
    } else model(0);
}
static void real_cases(void) {
    u32 i, k, w0, w1; int fr, f, want, seen[NRFLAW + 1] = {0};
    real = 1;
    for (i = 0; i < 240; i++) {
        real_fixture(i);
        memcpy(expected, initial, PS1_RAM_SIZE); memcpy(ps1ram, initial, PS1_RAM_SIZE);
        memset(rc_alog, 0, sizeof rc_alog); memset(rc_nalog, 0, sizeof rc_nalog); rc_flaw = 0; wpos = 0;
        for (fr = 0; fr < NFRAME; fr++) {
            memset(logs, 0, sizeof logs);
            w0 = wpos; ram = expected; real_frame(0); want = nlog; w1 = wpos;
            wpos = w0; real_frame(1);
            FT_CHECK(want <= NLOG); FT_CHECK(nlog == want); FT_CHECK(wpos == w1); FT_CHECK(memcmp(logs[0], logs[1], sizeof logs[0]) == 0);
            FT_CHECK(rc_nalog[0] <= RC_NALOG); FT_CHECK(rc_nalog[1] == rc_nalog[0]); FT_CHECK(memcmp(rc_alog[0], rc_alog[1], sizeof rc_alog[0]) == 0);
            k = 0; while (k < PS1_RAM_SIZE && expected[k] == ps1ram[k]) k++;
            if (k != PS1_RAM_SIZE) printf("  real case %u frame %d: first difference at ram 0x%X: got %02X, want %02X\n", i, fr, k, ps1ram[k], expected[k]);
            FT_CHECK(k == PS1_RAM_SIZE);
        }
        for (f = 1; f <= NRFLAW; f++) { /* controls on the cursor model: each must be caught */
            memcpy(flawed, initial, PS1_RAM_SIZE); memset(rc_alog[2], 0, sizeof rc_alog[2]); rc_nalog[2] = 0; wpos = 0; rc_flaw = f;
            for (fr = 0; fr < NFRAME; fr++) { ram = flawed; real_frame(2); }
            rc_flaw = 0;
            if (rc_nalog[2] != rc_nalog[0] || memcmp(rc_alog[0], rc_alog[2], sizeof rc_alog[0]) != 0 || memcmp(flawed, expected, PS1_RAM_SIZE) != 0) seen[f]++;
        }
    }
    for (f = 1; f <= NRFLAW; f++) { if (seen[f] < 3) printf("  real control %d caught %d times\n", f, seen[f]); FT_CHECK(seen[f] >= 3); }
    printf("  real callees: %d first-script inits, %d second, %d advances, %d holds (0x7E), %d wraps (0x7F), %d sounds, %d quiet\n",
           rc_inita, rc_initb, rc_adv, rc_hold, rc_wrap, rc_snd, rc_quiet);
    FT_CHECK(rc_inita >= 20); FT_CHECK(rc_initb >= 20); FT_CHECK(rc_adv >= 20); FT_CHECK(rc_hold >= 20);
    FT_CHECK(rc_wrap >= 20); FT_CHECK(rc_snd >= 20); FT_CHECK(rc_quiet >= 20);
    real = 0;
}
/* A hand-derived case through the production callees: the set-up frame loads script A = 05 06 7F into the first cursor
 * (table entry 0) and script B = 09 7E into the second (entry 0x1B); no case arm runs (selector 0x12). The cursor at
 * +0x4E0 (f00, f04, f08, fC, fD, fE, fF, f10, f11) and the sound calls after each of three frames. */
static void real_explicit(void) {
    static const u8 want[3][7] = {{1, 6, 6, 1, 9, 9, 0}, {2, 5, 5, 0, 9, 9, 0}, {3, 6, 6, 1, 9, 9, 0}};
    static const int nsnd[3] = {4, 6, 8};
    int fr;
    real = 1; fixture(0);
    sel_after = 0x12; ram[SEL] = 0; ram[ACT + 8] = 0; sw(ACT + 0x88, 0x1234);
    memcpy(ram + RC_SCR, "\x05\x06\x7F", 3); memcpy(ram + RC_SCR + 0x40, "\x09\x7E", 2);
    sw(TABA + 0 * 4, (u32)PS1_KSEG0_BASE | RC_SCR); sw(TABB + 0x1B * 4, (u32)PS1_KSEG0_BASE | (RC_SCR + 0x40));
    memcpy(ps1ram, initial, PS1_RAM_SIZE); memset(rc_nalog, 0, sizeof rc_nalog); memset(rc_alog, 0, sizeof rc_alog); wpos = 0;
    for (fr = 0; fr < 3; fr++) {
        real_frame(1); ram = ps1ram;
        FT_CHECK(h(SUB) == want[fr][0]); FT_CHECK(h(SUB + 2) == 0);
        FT_CHECK(w(SUB + 4) == ((u32)PS1_KSEG0_BASE | RC_SCR)); FT_CHECK(w(SUB + 8) == ((u32)PS1_KSEG0_BASE | (RC_SCR + 0x40)));
        FT_CHECK(ram[SUB + 0xC] == want[fr][1]); FT_CHECK(ram[SUB + 0xD] == want[fr][2]); FT_CHECK(ram[SUB + 0xE] == want[fr][3]);
        FT_CHECK(ram[SUB + 0xF] == want[fr][4]); FT_CHECK(ram[SUB + 0x10] == want[fr][5]); FT_CHECK(ram[SUB + 0x11] == want[fr][6]);
        FT_CHECK(rc_nalog[1] == nsnd[fr]);
    }
    FT_CHECK(rc_alog[1][0].kind == FTA_D404 && rc_alog[1][0].a == 6 && rc_alog[1][0].b == SNDK[2] && rc_alog[1][0].c == SNDK[3] && rc_alog[1][0].d == SNDK[4]);
    FT_CHECK(rc_alog[1][1].kind == FTA_D320 && rc_alog[1][1].a == 0x1234 && rc_alog[1][1].b == SNDK[0] && rc_alog[1][1].c == rc_snd_id(6, SNDK[2], SNDK[3], SNDK[4]));
    FT_CHECK(rc_alog[1][2].kind == FTA_D404 && rc_alog[1][2].a == 9);
    FT_CHECK(rc_alog[1][3].kind == FTA_D320 && rc_alog[1][3].b == SNDK[1] && rc_alog[1][3].c == rc_snd_id(9, SNDK[2], SNDK[3], SNDK[4]));
    FT_CHECK(rc_alog[1][4].kind == FTA_D404 && rc_alog[1][4].a == 5); FT_CHECK(rc_alog[1][6].kind == FTA_D404 && rc_alog[1][6].a == 6);
    real = 0;
}
void functest_st19_St19_step_group_0B_actor_cues(void) {
    u8 *save = malloc(PS1_RAM_SIZE), saved_scratch[PS1_SCRATCH_SIZE];
    u32 i, k; int want, f, seen[NFLAW + 1] = {0};
    FT_CHECK(save != NULL); if (!save) return;
    memcpy(save, ps1ram, PS1_RAM_SIZE); memcpy(saved_scratch, g_scratch, sizeof saved_scratch);
    for (i = 0; i < 560; i++) {
        fixture(i);
        memcpy(expected, initial, PS1_RAM_SIZE); memset(logs, 0, sizeof logs);
        ram = expected; which = 0; nlog = 0; wpos = 0; model(0); want = nlog;
        FT_CHECK(want <= NLOG);
        memcpy(ps1ram, initial, PS1_RAM_SIZE); memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE); memset(scratch_expected, 0x6B, PS1_SCRATCH_SIZE);
        ram = ps1ram; which = 1; nlog = 0; wpos = 0;
        ft_gen_hook = hook;
        st19__St19_step_group_0B_actor_cues((ObjHdr *)(ps1ram + ACT));
        ft_gen_hook = NULL;
        FT_CHECK(nlog == want); FT_CHECK(memcmp(logs[0], logs[1], sizeof logs[0]) == 0);
        k = 0; while (k < PS1_RAM_SIZE && expected[k] == ps1ram[k]) k++;
        if (k != PS1_RAM_SIZE) printf("  case %u: first difference at ram 0x%X: got %02X, want %02X\n", i, k, ps1ram[k], expected[k]);
        FT_CHECK(k == PS1_RAM_SIZE); FT_CHECK(memcmp(scratch_expected, g_scratch, PS1_SCRATCH_SIZE) == 0);
        for (f = 1; f <= NFLAW; f++) {
            memcpy(flawed, initial, PS1_RAM_SIZE); memset(logs[2], 0, sizeof logs[2]);
            ram = flawed; which = 2; nlog = 0; wpos = 0; model(f);
            if (nlog != want || memcmp(logs[0], logs[2], sizeof logs[0]) != 0 || memcmp(flawed, expected, PS1_RAM_SIZE) != 0) seen[f]++;
        }
    }
    for (f = 1; f <= NFLAW; f++) { if (seen[f] < 3) printf("  control %d caught %d times\n", f, seen[f]); FT_CHECK(seen[f] >= 3); }
    for (f = 0; f < NCASE; f++) for (k = 0; k < (u32)cases[f].narm; k++) {
        if (hits[f][k] < 2) printf("  case 0x%X arm %u hit %d times\n", cases[f].sel, k, hits[f][k]);
        FT_CHECK(hits[f][k] >= 2);
    }
    FT_CHECK(init_hits >= 20); FT_CHECK(none_hits >= 20);
    FT_CHECK((u8 *)St19_first_script_cursor_scripts_b == ps1ram + TABA); FT_CHECK((u8 *)St19_second_script_cursor_scripts_b == ps1ram + TABB);
    real_cases(); real_explicit();
    FT_CHECK(ft_gen_hook == NULL);
    memcpy(ps1ram, save, PS1_RAM_SIZE); memcpy(g_scratch, saved_scratch, sizeof saved_scratch); free(save);
}
