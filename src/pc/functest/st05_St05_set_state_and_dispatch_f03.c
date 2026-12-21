/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, table offsets and fill values derived by hand from the asm. */
/* Test of family 1131 (m7-stgunblock1 r1): st05 St05_set_state_and_dispatch_f03 and St05_set_state_and_dispatch_f03_b (src/ovl/st05/leashed_route_actors.c; the C symbols of the PC build are
 * st05__St05_set_state_and_dispatch_f03 and st05__St05_set_state_and_dispatch_f03_b), 64 B each, the same asm with its own code table. The asm (St05_set_state_and_dispatch_f03.s of the split):
 *   lbu v0, 3(a0); sb v0, 0xA(a0); then the word at TABLE + v0 * 4 (TABLE = St05_paired_mode1_steps, or St05_paired_mode2_steps in St05_set_state_and_dispatch_f03_b) is called with a0.
 * So: state (+0xA) = the byte +3, unsigned (lbu: an index of 0x80..0xFF reaches past the table, not before it), stored before the call; nothing
 * after the call. Doubles: four recording handlers in a private R4 table; entry k of the code table (256 entries filled for the test, the
 * real tables hold 3) is the handler (k + case) & 3. A handler logs its id, the record it got and the state byte it saw, then flips the byte
 * +0x10 (a store after the call would show). Expectation: the model over the same bytes; the whole ps1ram and the call log are compared.
 * Model-only mutants that must each be rejected by some case: no state store, the store after the call, a signed index, the index + 1. */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "r4.h"
#include "ovl/stgrec.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void st05__St05_set_state_and_dispatch_f03(StgRec *obj);
void st05__St05_set_state_and_dispatch_f03_b(StgRec *obj);

#define SD_OBJ 0x001D0000u   /* the record, in ps1ram */
#define SD_OBJLEN 0x60u
#define SD_TAB_A 0x00131424u /* St05_paired_mode1_steps */
#define SD_TAB_B 0x00131430u /* St05_paired_mode2_steps */
#define SD_SAVE SD_TAB_A
#define SD_SAVELEN (SD_TAB_B - SD_TAB_A + 0x400u)
#define SD_NH 4
#define SD_CASES 64

typedef struct {
    int n;
    int id[2];
    u32 rec[2];
    u8 state[2];
} SdLog;

static SdLog sd_got;

static void sd_handler(int id, StgRec *o) {
    u8 *r = (u8 *)o;
    /* PS1-layout: the record by the asm's byte offsets, +0xA (state) and +0x10 (a byte the handler flips) */
    if (sd_got.n < 2) {
        sd_got.id[sd_got.n] = id;
        sd_got.rec[sd_got.n] = (u32)(r - ps1ram);
        sd_got.state[sd_got.n] = r[0xA]; /* PS1-layout */
    }
    sd_got.n++;
    r[0x10] ^= 0xA5; /* PS1-layout */
}
static void sd_h0(StgRec *o) { sd_handler(0, o); }
static void sd_h1(StgRec *o) { sd_handler(1, o); }
static void sd_h2(StgRec *o) { sd_handler(2, o); }
static void sd_h3(StgRec *o) { sd_handler(3, o); }

static const Ps1FnEntry sd_e[SD_NH] = {
    {PS1_KSEG0_BASE + 0x11000u, (void (*)(void))sd_h0}, {PS1_KSEG0_BASE + 0x11100u, (void (*)(void))sd_h1},
    {PS1_KSEG0_BASE + 0x11200u, (void (*)(void))sd_h2}, {PS1_KSEG0_BASE + 0x11300u, (void (*)(void))sd_h3},
};
static const char *const sd_n[SD_NH] = {"sd_h0", "sd_h1", "sd_h2", "sd_h3"};
static const Ps1FnTable sd_t = {sd_e, sd_n, SD_NH, NULL, 0};

static u8 sd_index(unsigned cs) {
    static const u8 fixed[] = {0, 1, 2, 3, 0x7F, 0x80, 0x81, 0xFF};
    return cs < 8 ? fixed[cs] : (u8)(cs * 37 + 11);
}

/* the expected image and call log; wrong selects a model-only mutant (0: the asm) */
static void sd_model(u8 *im, unsigned cs, int wrong, SdLog *want) {
    u8 *r = im + SD_OBJ;
    /* PS1-layout: the record by the asm's byte offsets, +3 (f03), +0xA (state) and +0x10 (flipped by the handler) */
    u8 idx = r[3];
    int k = wrong == 3 ? (int)(s8)idx : wrong == 4 ? idx + 1 : idx;
    int id = k >= 0 && k < 0x100 ? (k + (int)cs) % SD_NH : -1; /* outside the 256 filled entries: not one of the handlers */
    memset(want, 0, sizeof(*want));
    if (wrong != 1 && wrong != 2) r[0xA] = idx;
    want->n = 1;
    want->id[0] = id;
    want->rec[0] = SD_OBJ;
    want->state[0] = r[0xA];
    r[0x10] ^= 0xA5;
    if (wrong == 2) r[0xA] = idx;
}

static int sd_same(const SdLog *a, const SdLog *b) {
    return a->n == b->n && a->id[0] == b->id[0] && a->rec[0] == b->rec[0] && a->state[0] == b->state[0];
}

static void sd_run(const char *what, void (*fn)(StgRec *), u32 tab) {
    u8 *want = malloc(PS1_RAM_SIZE), *bad = malloc(PS1_RAM_SIZE);
    unsigned cs, j;
    int w, rejected[5] = {0, 0, 0, 0, 0};
    FT_CHECK(want != NULL && bad != NULL);
    if (want == NULL || bad == NULL) { free(want); free(bad); return; }
    for (cs = 0; cs < SD_CASES; cs++) {
        SdLog exp, alt;
        for (j = 0; j < 0x400u; j += 4) {
            u32 a = sd_e[((j / 4) + cs) % SD_NH].addr;
            memcpy(ps1ram + tab + j, &a, 4);
        }
        for (j = 0; j < SD_OBJLEN; j++) ps1ram[SD_OBJ + j] = (u8)(j * 29 + cs * 17 + 5);
        ps1ram[SD_OBJ + 3] = sd_index(cs);
        memcpy(want, ps1ram, PS1_RAM_SIZE);
        sd_model(want, cs, 0, &exp);
        for (w = 1; w <= 4; w++) {
            memcpy(bad, ps1ram, PS1_RAM_SIZE);
            sd_model(bad, cs, w, &alt);
            if (!sd_same(&alt, &exp) || memcmp(bad, want, PS1_RAM_SIZE) != 0) rejected[w]++;
        }
        memset(&sd_got, 0, sizeof(sd_got));
        fn((StgRec *)(ps1ram + SD_OBJ));
        FT_CHECK(sd_same(&sd_got, &exp));
        FT_CHECK(memcmp(ps1ram, want, PS1_RAM_SIZE) == 0);
        if (!sd_same(&sd_got, &exp)) {
            fprintf(stderr, "st05 %s case %u: call log differs (n %d id %d rec 0x%X state 0x%X)\n", what, cs, sd_got.n,
                    sd_got.id[0], sd_got.rec[0], sd_got.state[0]);
        }
    }
    for (w = 1; w <= 4; w++) {
        if (rejected[w] == 0) fprintf(stderr, "st05 %s: the model mutant %d is rejected by no case\n", what, w);
        FT_CHECK(rejected[w] > 0);
    }
    free(want);
    free(bad);
}

void functest_st05_St05_set_state_and_dispatch_f03(void) {
    u8 *keep_tab = malloc(SD_SAVELEN), *keep_obj = malloc(SD_OBJLEN);
    FT_CHECK(keep_tab != NULL && keep_obj != NULL);
    if (keep_tab == NULL || keep_obj == NULL) { free(keep_tab); free(keep_obj); return; }
    memcpy(keep_tab, ps1ram + SD_SAVE, SD_SAVELEN);
    memcpy(keep_obj, ps1ram + SD_OBJ, SD_OBJLEN);
    pc_r4_install(&sd_t);
    sd_run("St05_set_state_and_dispatch_f03", st05__St05_set_state_and_dispatch_f03, SD_TAB_A);
    memcpy(ps1ram + SD_SAVE, keep_tab, SD_SAVELEN);
    sd_run("St05_set_state_and_dispatch_f03_b", st05__St05_set_state_and_dispatch_f03_b, SD_TAB_B);
    pc_r4_install(NULL);
    memcpy(ps1ram + SD_SAVE, keep_tab, SD_SAVELEN);
    memcpy(ps1ram + SD_OBJ, keep_obj, SD_OBJLEN);
    free(keep_tab);
    free(keep_obj);
}
