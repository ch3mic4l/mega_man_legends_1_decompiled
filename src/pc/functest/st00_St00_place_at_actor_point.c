/* DATA-OK: test file, not game data (record offsets and synthetic values only). */
/* Equivalence test of `St00_place_at_actor_point` of the st00 overlay (src/ovl/st00/text_80111718.c; the C symbol of the PC build is st00__St00_place_at_actor_point): it sets the matrix of a
 * record to the rotation of 0x400 about x and places the record by the actor of slot 0. The expectation comes from the original asm (St00_place_at_actor_point.s of the matching build's split),
 * read instruction by instruction and written as `model()` over an image of ps1ram, independent of the C:
 *   words +0x18, +0x20, +0x28 := 0x1000; words +0x1C, +0x24, +0x2C, +0x30, +0x34 := 0; the SVECTOR {0x400, 0, 0} on the stack; RotMatrix(&vec, record + 0x18);
 *   with A = the word at D_800C4C6C: halfword +0x38 := lhu(A + 0x180) - 0x14, +0x3A := lhu(A + 0x182), +0x3C := lhu(A + 0x184); word +0x40 := 0x02808080.
 * RotMatrix is a recording double here: it logs the vector and the matrix offset and combines the nine rotation halfwords with a pattern (the translation and the padding
 * halfword stay as the stores left them). The logs, ps1ram and the scratchpad are compared after each call. Flawed models run on the same cases and must each be rejected at least once. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "wraps.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

void st00__St00_place_at_actor_point(StgRec *rec);

#define REC 0x00170000u
#define PSMASK 0x1FFFFFu
#define KSEG (1u << 31)
#define SLOTS 0x000C4C6Cu

enum {
    F_D18, F_D20, F_D28, F_N1C, F_N24, F_N2C, F_N30, F_N34, F_VX, F_VY, F_VZ, F_MADDR, F_NOROT, F_ROTFIRST, F_XOFF, F_XOFF2, F_YSRC, F_ZSRC, F_SLOT1, F_COLOR, F_NOCOLOR, F_XFIELD,
    F_YFIELD, F_ZFIELD, F_NFLAW
};
static const char *const FLAW_NAME[F_NFLAW] = {
    "diag 0x18 wrong", "diag 0x20 wrong", "diag 0x28 wrong", "+0x1C not cleared", "+0x24 not cleared", "+0x2C not cleared", "+0x30 not cleared", "+0x34 not cleared", "vector x 0x401",
    "vector y 1", "vector z 1", "matrix at +0x1C", "no RotMatrix", "RotMatrix before the stores", "x less 0x15", "x not offset", "y from +0x180", "z from +0x182", "actor of slot 1",
    "colour 0x02808081", "no colour", "x in +0x3A", "y in +0x3C", "z in +0x38",
};

typedef struct {
    s32 vx, vy, vz;
    long long moff;
} Ev;
#define NEV 8
static Ev g_log[NEV], c_log[NEV];
static unsigned g_nlog, c_nlog;

static u8 init_ram[PS1_RAM_SIZE], c_ram[PS1_RAM_SIZE], keep_ram[PS1_RAM_SIZE];
static u8 init_scr[PS1_SCRATCH_SIZE], c_scr[PS1_SCRATCH_SIZE], keep_scr[PS1_SCRATCH_SIZE];
static unsigned rejected[F_NFLAW];
static int ncases, nhi;
static u32 rs = 0x112F70u;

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

static u32 rd16(const u8 *ram, u32 a) {
    u16 v;

    memcpy(&v, ram + (a & PSMASK), 2); /* PS1-layout */
    return v;
}

static void wr16(u8 *ram, u32 a, u32 v) {
    u16 h = (u16)v;

    memcpy(ram + (a & PSMASK), &h, 2); /* PS1-layout */
}

/* what the double does to the matrix: each of the nine rotation halfwords at m becomes 5 * itself + a pattern of the vector (the real RotMatrix only writes them; reading them here makes the stores
 * before the call, which it overwrites, visible to the test) */
static void rot_effect(u8 *ram, u32 m, s32 vx, s32 vy, s32 vz) {
    unsigned i;

    for (i = 0; i < 9; i++) {
        wr16(ram, m + i * 2, rd16(ram, m + i * 2) * 5 + (u32)(vx * 3 + vy * 5 + vz * 7 + (s32)i * 0x111 + 0x2001));
    }
}

static void log_rot(s32 vx, s32 vy, s32 vz, long long moff) {
    if (g_nlog < NEV) {
        g_log[g_nlog].vx = vx;
        g_log[g_nlog].vy = vy;
        g_log[g_nlog].vz = vz;
        g_log[g_nlog].moff = moff;
        g_nlog++;
    }
}

static MATRIX *hook_rot(SVECTOR *r, MATRIX *m) {
    u32 moff = (u32)((u8 *)m - ps1ram);

    log_rot(r->vx, r->vy, r->vz, moff);
    rot_effect(ps1ram, moff, r->vx, r->vy, r->vz);
    return m;
}

/* the asm, over ps1ram; flaw < 0: the real thing */
static void model(int flaw) {
    u32 a = rd32(ps1ram, SLOTS + (flaw == F_SLOT1 ? 4 : 0));
    u32 m = REC + (flaw == F_MADDR ? 0x1C : 0x18);
    s32 vx = flaw == F_VX ? 0x401 : 0x400, vy = flaw == F_VY ? 1 : 0, vz = flaw == F_VZ ? 1 : 0;
    u32 x, y, z;

    g_nlog = 0;
    if (flaw == F_ROTFIRST) {
        log_rot(vx, vy, vz, m);
        rot_effect(ps1ram, m, vx, vy, vz);
    }
    wr32(ps1ram, REC + 0x18, flaw == F_D18 ? 0x1001 : 0x1000);
    wr32(ps1ram, REC + 0x20, flaw == F_D20 ? 0x0FFF : 0x1000);
    wr32(ps1ram, REC + 0x28, flaw == F_D28 ? 0x1100 : 0x1000);
    if (flaw != F_N1C) {
        wr32(ps1ram, REC + 0x1C, 0);
    }
    if (flaw != F_N24) {
        wr32(ps1ram, REC + 0x24, 0);
    }
    if (flaw != F_N2C) {
        wr32(ps1ram, REC + 0x2C, 0);
    }
    if (flaw != F_N30) {
        wr32(ps1ram, REC + 0x30, 0);
    }
    if (flaw != F_N34) {
        wr32(ps1ram, REC + 0x34, 0);
    }
    if (flaw != F_NOROT && flaw != F_ROTFIRST) {
        log_rot(vx, vy, vz, m);
        rot_effect(ps1ram, m, vx, vy, vz);
    }
    x = rd16(ps1ram, a + 0x180) - (flaw == F_XOFF ? 0x15 : flaw == F_XOFF2 ? 0 : 0x14);
    y = rd16(ps1ram, a + (flaw == F_YSRC ? 0x180 : 0x182));
    z = rd16(ps1ram, a + (flaw == F_ZSRC ? 0x182 : 0x184));
    wr16(ps1ram, REC + (flaw == F_XFIELD ? 0x3A : flaw == F_ZFIELD ? 0x38 : 0x38), x);
    wr16(ps1ram, REC + (flaw == F_YFIELD ? 0x3C : flaw == F_XFIELD ? 0x38 : 0x3A), y);
    wr16(ps1ram, REC + (flaw == F_ZFIELD ? 0x3A : flaw == F_YFIELD ? 0x3A : 0x3C), z);
    if (flaw != F_NOCOLOR) {
        wr32(ps1ram, REC + 0x40, flaw == F_COLOR ? 0x02808081u : 0x02808080u);
    }
}

static int log_equal(void) {
    return g_nlog == c_nlog && memcmp(g_log, c_log, g_nlog * sizeof(Ev)) == 0;
}

static void run_case(void) {
    int f;

    memcpy(init_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(init_scr, g_scratch, PS1_SCRATCH_SIZE);

    g_nlog = 0;
    st00__St00_place_at_actor_point((StgRec *)(ps1ram + REC));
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
    nhi += rd16(init_ram, rd32(init_ram, SLOTS) + 0x180) >= 0x8000;

    for (f = 0; f < F_NFLAW; f++) {
        memcpy(ps1ram, init_ram, PS1_RAM_SIZE);
        memcpy(g_scratch, init_scr, PS1_SCRATCH_SIZE);
        model(f);
        if (memcmp(c_ram, ps1ram, PS1_RAM_SIZE) != 0 || memcmp(c_scr, g_scratch, PS1_SCRATCH_SIZE) != 0 || !log_equal()) {
            rejected[f]++;
        }
    }
    memcpy(ps1ram, keep_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, keep_scr, PS1_SCRATCH_SIZE);
    ncases++;
}

void functest_st00_St00_place_at_actor_point(void) {
    static const u16 EDGE[] = {0, 1, 0x13, 0x14, 0x15, 0x7FFF, 0x8000, 0xFFEC, 0xFFFF};
    unsigned i, j;
    FtRot *old_hook = ft_hook_RotMatrix;

    ncases = nhi = 0;
    rs = 0x112F70u;
    memset(rejected, 0, sizeof rejected);
    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);
    ft_hook_RotMatrix = hook_rot;
    for (i = 0; i < 40; i++) {
        u32 act = 0x00172000u + (i & 3) * 0x400;
        u32 slot1 = 0x00174000u + (i & 1) * 0x400;

        for (j = REC; j < 0x00176000u; j += 4) {
            wr32(ps1ram, j, rng());
        }
        wr32(ps1ram, SLOTS, KSEG | act);
        wr32(ps1ram, SLOTS + 4, KSEG | slot1);
        if (i < sizeof EDGE / sizeof EDGE[0] * 3) {
            wr16(ps1ram, act + 0x180, EDGE[i % (sizeof EDGE / sizeof EDGE[0])]);
            wr16(ps1ram, act + 0x182, EDGE[(i / 3) % (sizeof EDGE / sizeof EDGE[0])]);
            wr16(ps1ram, act + 0x184, EDGE[(i + 4) % (sizeof EDGE / sizeof EDGE[0])]);
        }
        run_case();
    }
    ft_hook_RotMatrix = old_hook;
    printf("St00_place_at_actor_point: %d cases (%d with the x halfword >= 0x8000); flawed models rejected:", ncases, nhi);
    for (i = 0; i < F_NFLAW; i++) {
        printf(" %u", rejected[i]);
    }
    printf("\n");
    for (i = 0; i < F_NFLAW; i++) {
        if (rejected[i] == 0) {
            fprintf(stderr, "St00_place_at_actor_point: the flawed model \"%s\" was never rejected\n", FLAW_NAME[i]);
        }
        FT_CHECK(rejected[i] > 0);
    }
    memcpy(ps1ram, keep_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, keep_scr, PS1_SCRATCH_SIZE);
    FT_CHECK(memcmp(ps1ram, keep_ram, PS1_RAM_SIZE) == 0);
    FT_CHECK(memcmp(g_scratch, keep_scr, PS1_SCRATCH_SIZE) == 0);
    FT_CHECK(ft_hook_RotMatrix == old_hook);
}
