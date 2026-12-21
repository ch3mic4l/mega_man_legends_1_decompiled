/* DATA-OK: test file, not game data (record offsets and synthetic values only). */
/* Equivalence test of the FUNCTIONAL `St00_palette_anim_step` (MATCHING for a while in m7-fablepass3; back to FUNCTIONAL in m7-fablepass3fix1, d3f48273f5: the body reads the typed table St00_palette_anim_baseline by index) of the st00 overlay (src/ovl/st00/sprite_palette_anim.c; the C symbol of the PC build is st00__St00_palette_anim_step): the palette/animation
 * step of an object. The expectation comes from the original asm (St00_palette_anim_step.s of the matching build's split), written as `model()` over an image of ps1ram, independent of the C:
 *   word +0x0C += 0x1000; when it is then above 0x3FFFF it loses 0x40000 and `wrapped` is set; add := (word +0x0C >> 12) & 0x3F; byte +0x0B := the byte + 1, or 0 when that is 16 or more;
 *   for k = 0..2: the set record at the word +0x18 + 4k has the source record at its word +0x18, whose word +8 (masked to 24 bits) addresses eight destination words; destination word i := the
 *   word (k * 16 + i) of the palette St00_palette_anim_baseline + (add | add << 16);
 *   for the four St00_palette_anim_image_lists entries {key, sub, pair, count}: the HED lookup (Stage_hed_find_node, run for real) gives a node; its word +0x18 + 4 * sub addresses a record whose head word's low byte h
 *   offsets to the pair (words h + 2 * pair + 1 and + 2): the first (masked) addresses a table of 8-byte rows; for each row i < count its bytes 0, 2, 4, 6 gain 1, and lose 0x40 more when wrapped.
 * Every other byte of ps1ram stays as it was (all of it is compared after each call). Flawed models run on the same cases and must each be rejected at least once. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

void st00__St00_palette_anim_step(StgRec *rec);

#define ANIM 0x00170000u
#define SETS 0x00171000u /* three set records, 0x40 apart */
#define SRCS 0x00172000u /* three source records, 0x40 apart */
#define DSTS 0x00173000u /* three destinations, 0x100 apart */
#define NODES 0x00174000u /* four nodes, 0x100 apart */
#define RECS 0x00175000u /* four sublist records, 0x100 apart */
#define TBLS 0x00176000u /* four row tables, 0x100 apart */
#define PAL 0x00122640u /* St00_palette_anim_baseline */
#define IMG 0x0011CE88u /* St00_palette_anim_image_lists */
#define HED 0x0013A000u /* STAGE_HED */
#define PSMASK 0x1FFFFFu
#define SGN (1u << 31)

enum {
    F_NOWRAPSUB, F_WRAPGE, F_WRAPSUB40, F_PHASE800, F_ADDMASK1F, F_ADDHI8, F_CNT15, F_CNT17, F_CNTKEEP, F_PAL2SETS, F_PALSTRIDE, F_PALOFF, F_DST16,
    F_BYTE1, F_BYTE7, F_NOBYTES, F_ROWSTART1, F_ROWLE, F_LOOPS3, F_SUBIDX, F_PAIRIDX, F_HEAD, F_NFLAW
};
static const char *const FLAW_NAME[F_NFLAW] = {
    "no 0x40000 subtracted", "wrap at >= 0x3FFFF", "wrapped byte loses 0x41 not 0x40", "phase += 0x800", "add mask 0x1F", "add | add << 8", "count wraps at 15", "count wraps at 17",
    "count never wraps", "only two sets", "palette stride 8 words", "palette word 1 early", "destination low 16 bits only", "byte 1 not advanced", "byte 7 advanced", "no byte update",
    "rows from 1", "rows to count inclusive", "three entries only", "sub not scaled", "pair not scaled", "head byte ignored",
};

static u8 base_ram[PS1_RAM_SIZE], init_ram[PS1_RAM_SIZE], c_ram[PS1_RAM_SIZE], m_ram[PS1_RAM_SIZE], f_ram[PS1_RAM_SIZE], keep_ram[PS1_RAM_SIZE];
static u8 init_scr[PS1_SCRATCH_SIZE], keep_scr[PS1_SCRATCH_SIZE];
static unsigned rejected[F_NFLAW];
static int ncases;
static u32 rs = 0x8011917Cu;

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

/* the asm, over `ram`; flaw < 0: the real thing */
static void model(u8 *ram, int flaw) {
    u32 phase, add, k, i, n, cnt, wrapped = 0;
    u32 nsets = flaw == F_PAL2SETS ? 2 : 3;
    u32 nent = flaw == F_LOOPS3 ? 3 : 4;

    phase = rd32(ram, ANIM + 0xC) + (flaw == F_PHASE800 ? 0x800u : 0x1000u);
    if (flaw == F_WRAPGE ? (s32)phase >= 0x3FFFF : (s32)phase > 0x3FFFF) {
        if (flaw != F_NOWRAPSUB) {
            phase -= 0x40000;
        }
        wrapped = 1;
    }
    wr32(ram, ANIM + 0xC, phase);
    add = (phase >> 12) & (flaw == F_ADDMASK1F ? 0x1Fu : 0x3Fu);
    cnt = (u8)(ram[ANIM + 0xB] + 1);
    if (flaw != F_CNTKEEP && cnt >= (flaw == F_CNT15 ? 15u : flaw == F_CNT17 ? 17u : 16u)) {
        cnt = 0;
    }
    ram[ANIM + 0xB] = (u8)cnt;
    for (k = 0; k < nsets; k++) {
        u32 set = rd32(ram, ANIM + 0x18 + k * 4);
        u32 src = rd32(ram, rd32(ram, set + 0x18) + 8);
        u32 dst = src & (flaw == F_DST16 ? 0xFFFFu : 0xFFFFFFu);

        for (i = 0; i < 8; i++) {
            u32 w = rd32(ram, PAL + (k * (flaw == F_PALSTRIDE ? 8 : 16) + i + (flaw == F_PALOFF && i == 5 ? 1 : 0)) * 4);

            wr32(ram, dst + i * 4, w + (add | (add << (flaw == F_ADDHI8 ? 8 : 16))));
        }
    }
    for (n = 0; n < nent; n++) {
        u32 key = rd32(ram, IMG + n * 0x10), sub = rd32(ram, IMG + n * 0x10 + 4), pair = rd32(ram, IMG + n * 0x10 + 8), count = rd32(ram, IMG + n * 0x10 + 12);
        u32 node = 0, rec, h, tbl;

        for (i = 0; rd32(ram, HED + i * 8 + 4) != 0 && i < 0x800; i++) {
            if (rd32(ram, HED + i * 8) == key) {
                node = rd32(ram, HED + i * 8 + 4);
                break;
            }
        }
        rec = rd32(ram, node + 0x18 + (flaw == F_SUBIDX ? sub : sub * 4));
        h = flaw == F_HEAD ? 0 : rd32(ram, rec) & 0xFF;
        tbl = rd32(ram, rec + (h + (flaw == F_PAIRIDX ? pair : pair * 2) + 1) * 4) & 0xFFFFFFu;
        for (i = flaw == F_ROWSTART1 ? 1 : 0; flaw == F_ROWLE ? i <= count : i < count; i++) {
            u32 b;

            for (b = 0; b < 8; b += 2) {
                u32 a = tbl + i * 8 + b;
                u8 v = ram[a & PSMASK];

                if (flaw == F_NOBYTES) {
                    continue;
                }
                if (flaw == F_BYTE1 && b == 2) {
                    continue;
                }
                v = (u8)(v + 1);
                if (wrapped) {
                    v = (u8)(v - (flaw == F_WRAPSUB40 ? 0x41 : 0x40));
                }
                ram[a & PSMASK] = v;
                if (flaw == F_BYTE7 && b == 6) {
                    ram[(a + 1) & PSMASK]++;
                }
            }
        }
    }
}

static void setup(u32 phase, u32 cnt) {
    u32 k, n;

    wr32(ps1ram, ANIM + 0xC, phase);
    ps1ram[ANIM + 0xB] = (u8)cnt;
    for (k = 0; k < 3; k++) {
        wr32(ps1ram, ANIM + 0x18 + k * 4, SGN | (SETS + k * 0x40));
        wr32(ps1ram, SETS + k * 0x40 + 0x18, SGN | (SRCS + k * 0x40));
        wr32(ps1ram, SRCS + k * 0x40 + 8, (rng() & 0xFF000000u) | (DSTS + k * 0x100));
    }
    for (n = 0; n < 4; n++) {
        u32 sub = rng() & 1, pair = rng() & 1, h = rng() % 4, rec = RECS + n * 0x100;

        wr32(ps1ram, IMG + n * 0x10, 0x1000 + n * 7);
        wr32(ps1ram, IMG + n * 0x10 + 4, sub);
        wr32(ps1ram, IMG + n * 0x10 + 8, pair);
        wr32(ps1ram, IMG + n * 0x10 + 12, rng() % 7);
        wr32(ps1ram, HED + n * 8, 0x1000 + n * 7);
        wr32(ps1ram, HED + n * 8 + 4, SGN | (NODES + n * 0x100));
        wr32(ps1ram, NODES + n * 0x100 + 0x18 + sub * 4, SGN | rec);
        wr32(ps1ram, NODES + n * 0x100 + 0x18 + (sub ^ 1) * 4, SGN | (rec + 0x80)); /* the other sublist: a decoy */
        wr32(ps1ram, rec, (rng() & 0xFFFFFF00u) | h);
        wr32(ps1ram, rec + (h + pair * 2 + 1) * 4, (rng() & 0xFF000000u) | (TBLS + n * 0x100));
        wr32(ps1ram, rec + (h + (pair ^ 1) * 2 + 1) * 4, (rng() & 0xFF000000u) | (TBLS + n * 0x100 + 0x80)); /* the other pair: a decoy */
    }
    wr32(ps1ram, HED + 4 * 8, 0);
    wr32(ps1ram, HED + 4 * 8 + 4, 0);
}

static void run_case(u32 phase, u32 cnt) {
    int f;

    setup(phase, cnt);
    memcpy(init_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(init_scr, g_scratch, PS1_SCRATCH_SIZE);

    st00__St00_palette_anim_step((StgRec *)(ps1ram + ANIM));
    memcpy(c_ram, ps1ram, PS1_RAM_SIZE);
    FT_CHECK(memcmp(g_scratch, init_scr, PS1_SCRATCH_SIZE) == 0);

    memcpy(m_ram, init_ram, PS1_RAM_SIZE);
    model(m_ram, -1);
    FT_CHECK(memcmp(c_ram, m_ram, PS1_RAM_SIZE) == 0);

    for (f = 0; f < F_NFLAW; f++) {
        memcpy(f_ram, init_ram, PS1_RAM_SIZE);
        model(f_ram, f);
        if (memcmp(c_ram, f_ram, PS1_RAM_SIZE) != 0) {
            rejected[f]++;
        }
    }
    memcpy(ps1ram, base_ram, PS1_RAM_SIZE);
    ncases++;
}

void functest_st00_St00_palette_anim_step(void) {
    static const u32 PH[] = {0, 0x1000, 0x3D000, 0x3E000, 0x3EFFF, 0x3F000, 0x3FFFF, 0x40000, 0x7F000, 0x3E800};
    static const u8 CN[] = {0, 1, 14, 15, 16, 17, 255};
    unsigned i, j, k;

    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);
    for (i = 0; i < PS1_RAM_SIZE; i += 4) {
        u32 w = rng();

        memcpy(base_ram + i, &w, 4);
    }
    memcpy(ps1ram, base_ram, PS1_RAM_SIZE);
    for (i = 0; i < sizeof PH / sizeof PH[0]; i++) {
        for (j = 0; j < sizeof CN; j++) {
            run_case(PH[i], CN[j]);
        }
    }
    for (k = 0; k < 300; k++) {
        run_case(rng() & 0x7FFFFu, rng() & 0xFF);
    }
    printf("St00_palette_anim_step: %d cases; flawed models rejected:", ncases);
    for (i = 0; i < F_NFLAW; i++) {
        printf(" %u", rejected[i]);
    }
    printf("\n");
    for (i = 0; i < F_NFLAW; i++) {
        if (rejected[i] == 0) {
            fprintf(stderr, "St00_palette_anim_step: the flawed model \"%s\" was never rejected\n", FLAW_NAME[i]);
        }
        FT_CHECK(rejected[i] > 0);
    }
    memcpy(ps1ram, keep_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, keep_scr, PS1_SCRATCH_SIZE);
}
