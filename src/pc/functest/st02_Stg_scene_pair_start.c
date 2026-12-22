/* DATA-OK: test file, not game data (record offsets and synthetic values only). */
/* Equivalence test of the FUNCTIONAL `Stg_scene_pair_start` of the st02 overlay (src/ovl/st02/opening_flight_scene.c; the C symbol of the PC build is st02__Stg_scene_pair_start): the setup step of a scene.
 * The expectation comes from the original asm (Stg_scene_pair_start.s of the matching build's split), read instruction by instruction and written as `model()` over ps1ram, independent of the C:
 *   if the word +0x10 of the object is 0: the byte at the address in the word +0x28 &= 0xFD (three times, each time reloading the word); Stg_particle_emitter_spawn_warmed(pos {0x12C, -0x1F4, 0x1900}, 0x30, 1, 0x1E, -3, 1);
 *   Stg_particle_emitter_spawn_warmed(pos {-0x12C, -0x190, 0x1900}, 0x30, 1, 0x1E, -2, 1); St02_request_stage_2_entry(3).
 *   if the word +0x10 is 0x3B: Pool_apply_flags(0x40, 0x80).
 * Stg_particle_emitter_spawn_warmed and St02_request_stage_2_entry are overlay-local, so the model runs the production ones in place (Stg_particle_emitter_spawn_warmed takes a pool record from Pool_take_small_effect and runs the handlers of the
 * spawned record, which draw rand values: rand is a recording double here, answering from a sequence restarted before each run, and the pool's in-use words are set per case: free, partly
 * used, full). Pool_apply_flags and the other main callees go through the generic hook, which logs the call; the logs, ps1ram and the scratchpad are compared after each call. Flawed
 * models run on the same cases and must each be rejected at least once. */
#include "functest.h"

#include "common.h"
#include "gamehelpers.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include "r4.h"
#include "runtime.h"
#include "wraps.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

void st02__Stg_scene_pair_start(StgHdlRec *h);
void st02__St02_request_stage_2_entry(s8 entry_index);
void st02__Stg_particle_fade_step(StgRec *);
void st02__Stg_particle_start(StgRec *);
void st02__St02_defer_record_48_free_4244(StgRec *);
u8 *st02__Stg_particle_emitter_spawn_warmed(u16 *pos, u8 a, u8 b, s16 n, u32 w, u8 flag);

#define H 0x00170000u /* the object */
#define PSMASK 0x1FFFFFu
#define KSEG 0x80000000u
#define POOL0 0x00098838u

enum {
    F_GATEINV, F_MASK1, F_MASK4, F_NOCLEAR, F_BYTE1, F_P0, F_P1, F_P2, F_Q0, F_Q1, F_Q2, F_A1, F_B1, F_N1, F_W1, F_FLAG1, F_A2, F_B2, F_N2, F_W2, F_FLAG2, F_SWAP, F_NOCALL1, F_NOCALL2,
    F_ARG3, F_NOC2C8, F_GATE3B, F_NOEE90, F_EEA, F_EEB, F_EEALWAYS, F_C2C8ALWAYS, F_NFLAW
};
static const char *const FLAW_NAME[F_NFLAW] = {
    "gate f10 != 0", "mask 0xFE", "mask 0xFB", "no clear", "clear on byte +1", "pos x 0x12D", "pos y -0x1F3", "pos z 0x1901", "pos2 x -0x12D", "pos2 y -0x18F", "pos2 z 0x1901",
    "call 1 a 0x31", "call 1 b 0", "call 1 n 0x1F", "call 1 w -2", "call 1 flag 0", "call 2 a 0x31", "call 2 b 0", "call 2 n 0x1F", "call 2 w -3", "call 2 flag 0", "calls swapped",
    "no call 1", "no call 2", "St02_request_stage_2_entry(2)", "no St02_request_stage_2_entry", "gate 0x3C", "no Pool_apply_flags", "Pool_apply_flags(0x41, ..)", "Pool_apply_flags(.., 0x81)", "Pool_apply_flags always",
    "setup tail for every f10",
};

typedef struct {
    int kind;
    long long a, b, c;
} Ev;
#define NEV 128
static Ev g_log[NEV];
static unsigned g_nlog, g_rseq;

static u8 base_ram[PS1_RAM_SIZE], init_ram[PS1_RAM_SIZE], c_ram[PS1_RAM_SIZE], keep_ram[PS1_RAM_SIZE];
static u8 init_scr[PS1_SCRATCH_SIZE], c_scr[PS1_SCRATCH_SIZE], keep_scr[PS1_SCRATCH_SIZE];
static Ev c_log[NEV];
static unsigned c_nlog;
static unsigned rejected[F_NFLAW];
static int ncases, nsetup, nee90, nfull, nnull;
static u32 rs = 0x801018DCu;

static u32 rng(void) {
    rs ^= rs << 13;
    rs ^= rs >> 17;
    rs ^= rs << 5;
    return rs;
}

static u32 rd32(const u8 *ram, u32 a) {
    u32 v;

    memcpy(&v, ram + (a & PSMASK), 4); /* PS1-layout */
    return v;
}

static void wr32(u8 *ram, u32 a, u32 v) {
    memcpy(ram + (a & PSMASK), &v, 4); /* PS1-layout */
}

/* the generic hook: logs every main callee; rand answers from a restarted sequence */
static long long hook(int kind, long long a, long long b, long long c) {
    if (kind == FTG_RAND) {
        g_rseq = g_rseq * 1103515245u + 12345u;
        return (long long)((g_rseq >> 16) & 0x7FFF);
    }
    if (g_nlog < NEV) {
        g_log[g_nlog].kind = kind;
        g_log[g_nlog].a = a;
        g_log[g_nlog].b = b;
        g_log[g_nlog].c = c;
        g_nlog++;
    }
    return 0;
}

static void begin_run(void) {
    g_nlog = 0;
    g_rseq = 0x5EEDu;
}

/* the asm, over ps1ram; flaw < 0: the real thing */
static void model(int flaw) {
    u32 f10 = rd32(ps1ram, H + 0x10);
    u16 pa[3], pb[3];
    unsigned i;

    begin_run();
    if (flaw == F_GATEINV ? f10 != 0 : (f10 == 0 || flaw == F_C2C8ALWAYS)) {
        if (flaw != F_NOCLEAR) {
            for (i = 0; i < 3; i++) {
                u32 f28 = rd32(ps1ram, H + 0x28);

                ps1ram[((flaw == F_BYTE1 ? f28 + 1 : f28)) & PSMASK] &= (u8)(flaw == F_MASK1 ? 0xFE : flaw == F_MASK4 ? 0xFB : 0xFD);
            }
        }
        pa[0] = (u16)(flaw == F_P0 ? 0x12D : 0x12C);
        pa[1] = (u16)(flaw == F_P1 ? -0x1F3 : -0x1F4);
        pa[2] = (u16)(flaw == F_P2 ? 0x1901 : 0x1900);
        pb[0] = (u16)(flaw == F_Q0 ? -0x12D : -0x12C);
        pb[1] = (u16)(flaw == F_Q1 ? -0x18F : -0x190);
        pb[2] = (u16)(flaw == F_Q2 ? 0x1901 : 0x1900);
        if (flaw == F_SWAP) {
            st02__Stg_particle_emitter_spawn_warmed(pb, flaw == F_A2 ? 0x31 : 0x30, 1, 0x1E, (u32)-2, 1);
        }
        if (flaw != F_NOCALL1) {
            st02__Stg_particle_emitter_spawn_warmed(pa, flaw == F_A1 ? 0x31 : 0x30, flaw == F_B1 ? 0 : 1, flaw == F_N1 ? 0x1F : 0x1E, (u32)(flaw == F_W1 ? -2 : -3), flaw == F_FLAG1 ? 0 : 1);
        }
        if (flaw != F_NOCALL2 && flaw != F_SWAP) {
            st02__Stg_particle_emitter_spawn_warmed(pb, flaw == F_A2 ? 0x31 : 0x30, flaw == F_B2 ? 0 : 1, flaw == F_N2 ? 0x1F : 0x1E, (u32)(flaw == F_W2 ? -3 : -2), flaw == F_FLAG2 ? 0 : 1);
        }
        if (flaw != F_NOC2C8) {
            st02__St02_request_stage_2_entry(flaw == F_ARG3 ? 2 : 3);
        }
    }
    if (f10 == (flaw == F_GATE3B ? 0x3Cu : 0x3Bu) || flaw == F_EEALWAYS) {
        if (flaw != F_NOEE90) {
            Pool_apply_flags(flaw == F_EEA ? 0x41 : 0x40, flaw == F_EEB ? 0x81 : 0x80);
        }
    }
}

static int log_equal(void) {
    return g_nlog == c_nlog && memcmp(g_log, c_log, g_nlog * sizeof(Ev)) == 0;
}

static void run_case(void) {
    int f;

    memcpy(init_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(init_scr, g_scratch, PS1_SCRATCH_SIZE);

    begin_run();
    st02__Stg_scene_pair_start((StgHdlRec *)(ps1ram + H));
    memcpy(c_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(c_scr, g_scratch, PS1_SCRATCH_SIZE);
    memcpy(c_log, g_log, sizeof g_log);
    c_nlog = g_nlog;

    memcpy(ps1ram, init_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, init_scr, PS1_SCRATCH_SIZE);
    model(-1);
    FT_CHECK(memcmp(c_ram, ps1ram, PS1_RAM_SIZE) == 0);
    FT_CHECK(memcmp(c_scr, g_scratch, PS1_SCRATCH_SIZE) == 0);
    FT_CHECK(log_equal());
    nsetup += rd32(init_ram, H + 0x10) == 0;
    nee90 += rd32(init_ram, H + 0x10) == 0x3B;
    nfull += rd32(init_ram, POOL0) == 0xFFFFFFFFu && rd32(init_ram, POOL0 + 4) == 0xFFFFFFFFu;

    for (f = 0; f < F_NFLAW; f++) {
        memcpy(ps1ram, init_ram, PS1_RAM_SIZE);
        memcpy(g_scratch, init_scr, PS1_SCRATCH_SIZE);
        model(f);
        if (memcmp(c_ram, ps1ram, PS1_RAM_SIZE) != 0 || memcmp(c_scr, g_scratch, PS1_SCRATCH_SIZE) != 0 || !log_equal()) {
            rejected[f]++;
        }
    }
    memcpy(ps1ram, base_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, keep_scr, PS1_SCRATCH_SIZE);
    ncases++;
}

/* an address in the record area, 4-byte aligned, clear of the object */
static u32 rec_addr(void) {
    return KSEG | (0x00180000u + (rng() & 0xFFFu) * 4);
}

void functest_st02_Stg_scene_pair_start(void) {
    static const s32 F10[] = {0, 0x3B, 1, -1, 0x100, 0x3C};
    static const u32 POOL[][2] = {{0xFFFFFFFFu, 0xFFFFFFFFu}, {0, 0}, {0xFFFFu, 0xFFFFFFFFu}, {0xFFFFFFFFu, 0x0000FFFFu}, {~0x00000001u, 0xFFFFFFFFu}, {0xFFFFFFFFu, ~0x80000000u}, {0x80000001u, 0x7FFFFFFEu}};
    static const Ps1FnEntry ent[] = {{0x80104184u, (void (*)(void))st02__Stg_particle_fade_step}, {0x80104210u, (void (*)(void))st02__Stg_particle_start}, {0x80104244u, (void (*)(void))st02__St02_defer_record_48_free_4244}};
    static const char *const nam[] = {"st02:Stg_particle_fade_step", "st02:Stg_particle_start", "st02:St02_defer_record_48_free_4244"};
    static const Ps1FnTable tbl = {ent, nam, 3, NULL, 0};
    unsigned i, j, k;

    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);
    /* the live ram stays; only the object and record area is random. The spawned records dispatch through the handler table St02_particle_handlers (PS1_FN):
     * the table is written into ram and a private R4 table maps its three addresses to the overlay's own handlers, which run in both runs. */
    memcpy(base_ram, ps1ram, PS1_RAM_SIZE);
    wr32(base_ram, 0x00107AB8u, 0x80104210u);
    wr32(base_ram, 0x00107ABCu, 0x80104184u);
    wr32(base_ram, 0x00107AC0u, 0x80104244u);
    for (i = H; i < 0x001A0000u; i += 4) {
        u32 w = rng();

        memcpy(base_ram + i, &w, 4);
    }
    memcpy(ps1ram, base_ram, PS1_RAM_SIZE);
    ft_gen_hook = hook;
    pc_r4_install(&tbl);
    for (i = 0; i < sizeof F10 / sizeof F10[0]; i++) {
        for (j = 0; j < sizeof POOL / sizeof POOL[0]; j++) {
            for (k = 0; k < 4; k++) {
                wr32(ps1ram, H + 0x10, (u32)F10[i]);
                wr32(ps1ram, H + 0x28, rec_addr());
                wr32(ps1ram, POOL0, POOL[j][0]);
                wr32(ps1ram, POOL0 + 4, POOL[j][1]);
                run_case();
            }
        }
    }
    ft_gen_hook = NULL;
    pc_r4_install(NULL);
    printf("Stg_scene_pair_start: %d cases (%d setup, %d 0x3B, %d full pool); flawed models rejected:", ncases, nsetup, nee90, nfull);
    for (i = 0; i < F_NFLAW; i++) {
        printf(" %u", rejected[i]);
    }
    printf("\n");
    for (i = 0; i < F_NFLAW; i++) {
        if (rejected[i] == 0) {
            fprintf(stderr, "Stg_scene_pair_start: the flawed model \"%s\" was never rejected\n", FLAW_NAME[i]);
        }
        FT_CHECK(rejected[i] > 0);
    }
    (void)nnull;
    memcpy(ps1ram, keep_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, keep_scr, PS1_SCRATCH_SIZE);
}
