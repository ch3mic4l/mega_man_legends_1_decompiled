/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the globals and of synthetic records, derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `Scene_step_script_record` (src/main/game_8001DDE4.c), called as __real_ (wraps.c doubles it for the st1a tests). The model
 * follows the asm (Scene_step_script_record.s, 232 bytes): the words Scene_script_total_frames, Scene_script_first_selector_frames, Scene_script_second_selector_frames are incremented (cur := Scene_script_record_address read once, after the
 * Scene_script_total_frames store), n := ++D_800C4C58; then h := the signed halfword at cur+2 (read after all four stores). Only when h != -1 and h == n: D_800C4C50 is
 * read, Scene_script_record_address := cur + 8, then cur[8] is read (after that store); when they differ Scene_script_first_selector_frames and Scene_script_second_selector_frames := 0; cur[8] is read again, D_800C4C51
 * is read, D_800C4C50 := that cur[8]; cur[9] is read; when it differs from the D_800C4C51 read, Scene_script_second_selector_frames := 0; cur[9] is read again, D_800C4C58 := 0
 * and D_800C4C51 := that cur[9]. Records outside the globals and records overlapping them (cur+2 on D_800C4C58's halves, D_800C4C50/51 or Scene_script_total_frames's
 * high half; cur[8], cur[9] on D_800C4C50/51, D_800C4C58, Scene_script_first_selector_frames, Scene_script_second_selector_frames or Scene_script_record_address itself) prove every read order. After the call the whole
 * of ps1ram and the scratchpad must equal the model's. On the record whose cur[8] is Scene_script_record_address's low byte, D_800C4C50 is set to that byte's value after the
 * store, or before it. PC alias gap (a reported mismatch, unreachable in game data): PC gcc caches cur[8]/cur[9] across the Scene_script_first_selector_frames/64 stores that the
 * asm re-reads, so records whose cur[8] lies on Scene_script_first_selector_frames/64 get bytes equal to D_800C4C50/51 after the increments (no clear path runs on them).
 * Hand mutant killed and reverted (30 of 773 checks fail): cur[8] read before the Scene_script_record_address store. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "runtime.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void __real_Scene_step_script_record(void);

#define G50 0x000C4C50u  /* D_800C4C50 (byte), D_800C4C51 at +1 */
#define G58 0x000C4C58u  /* D_800C4C58: the frame count against the record's halfword */
#define G5C 0x000C4C5Cu
#define G60 0x000C4C60u
#define G64 0x000C4C64u
#define GCEC 0x000C4CECu /* Scene_script_record_address: the current record's PS1 address */
#define OUTSIDE 0x001F4000u

static u8 base_ram[PS1_RAM_SIZE], exp_ram[PS1_RAM_SIZE], exp_scr[PS1_SCRATCH_SIZE];
static unsigned n_match, n_neg1, n_d50, n_e50, n_d51, n_e51;

static u32 rd32(const u8 *p) { u32 v; memcpy(&v, p, 4); return v; }
static void wr32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static s32 rds16(const u8 *p) { s16 v; memcpy(&v, p, 2); return v; }
static void wr16(u8 *p, u32 v) { u16 h = (u16)v; memcpy(p, &h, 2); }

static void bump(u8 *img, s32 d) {
    wr32(img + G5C, rd32(img + G5C) + d);
    wr32(img + G60, rd32(img + G60) + d);
    wr32(img + G64, rd32(img + G64) + d);
    wr32(img + G58, rd32(img + G58) + d);
}

/* returns 1 when the record's halfword matched */
static int model(u8 *img) {
    u32 cur, n;
    s32 h;
    u8 v50, v51, b;

    wr32(img + G5C, rd32(img + G5C) + 1);
    cur = rd32(img + GCEC) - PS1_KSEG0_BASE;
    wr32(img + G60, rd32(img + G60) + 1);
    wr32(img + G64, rd32(img + G64) + 1);
    n = rd32(img + G58) + 1;
    wr32(img + G58, n);
    h = rds16(img + cur + 2);
    if (h == -1) {
        if (n == 0xFFFFFFFFu) n_neg1++;
        return 0;
    }
    if ((u32)h != n) return 0;
    v50 = img[G50];
    wr32(img + GCEC, PS1_KSEG0_BASE + cur + 8);
    if (v50 != img[cur + 8]) {
        wr32(img + G60, 0);
        wr32(img + G64, 0);
        n_d50++;
    } else
        n_e50++;
    b = img[cur + 8];
    v51 = img[G50 + 1];
    img[G50] = b;
    if (v51 != img[cur + 9]) {
        wr32(img + G64, 0);
        n_d51++;
    } else
        n_e51++;
    b = img[cur + 9];
    wr32(img + G58, 0);
    img[G50 + 1] = b;
    return 1;
}

/* mode 0: D_800C4C58 random; 1: D_800C4C58 := h - 1 (h previewed after the increments); 2: as 1 from D_800C4C58 = -1; 3: h := -1, D_800C4C58 := -2 */
static int run_case(u32 seed, u32 cur, unsigned mode, int eq50, int eq51, int *matched) {
    u32 j, s = seed * 2654435761u + 0x1F070u;
    int ok = 1;

    memcpy(ps1ram, base_ram, PS1_RAM_SIZE);
    for (j = G50 - 0x10; j < GCEC + 0x10; j++) { /* the globals and their neighbours: fresh bytes */
        s = s * 1664525u + 1013904223u;
        ps1ram[j] = (u8)(s >> 16);
    }
    for (j = 0; j < 0x10; j++) {
        s = s * 1664525u + 1013904223u;
        ps1ram[OUTSIDE + j] = (u8)(s >> 16);
    }
    wr32(ps1ram + GCEC, PS1_KSEG0_BASE + cur);
    if (cur == GCEC - 8) { /* on the address word: D_800C4C50 equals cur[8] after the Scene_script_record_address store, or before it */
        ps1ram[G50] = eq50 ? (u8)(cur + 8) : (u8)cur;
        ps1ram[G50 + 1] = eq51 ? ps1ram[GCEC + 1] : (u8)(ps1ram[GCEC + 1] ^ (1u << (seed / 8 % 8)));
    } else {
        ps1ram[cur + 8] = eq50 ? ps1ram[G50] : (u8)(ps1ram[G50] ^ (1u << (seed % 8)));
        ps1ram[cur + 9] = eq51 ? ps1ram[G50 + 1] : (u8)(ps1ram[G50 + 1] ^ (1u << (seed / 8 % 8)));
    }
    if (cur + 8 >= G60 && cur + 8 < G64 + 4) { /* the PC alias gap (see the header): after the increments */
        bump(ps1ram, 1);
        ps1ram[cur + 8] = ps1ram[G50];
        ps1ram[cur + 9] = ps1ram[G50 + 1]; /* and cur[9] equals D_800C4C51 */
        bump(ps1ram, -1);
    }
    if (mode == 3) {
        wr16(ps1ram + cur + 2, 0xFFFFu);
        wr32(ps1ram + G58, 0xFFFFFFFEu);
    } else if (mode != 0) {
        s32 h;

        if (mode == 2) wr32(ps1ram + G58, 0xFFFFFFFFu);
        bump(ps1ram, 1);
        h = rds16(ps1ram + cur + 2);
        bump(ps1ram, -1);
        wr32(ps1ram + G58, (u32)(h - 1));
    }
    memset(g_scratch, 0x3E, PS1_SCRATCH_SIZE);
    memcpy(exp_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(exp_scr, g_scratch, PS1_SCRATCH_SIZE);
    *matched = model(exp_ram);

    __real_Scene_step_script_record();

    if (memcmp(ps1ram, exp_ram, PS1_RAM_SIZE) != 0) {
        for (j = 0; j < PS1_RAM_SIZE; j++)
            if (ps1ram[j] != exp_ram[j]) {
                fprintf(stderr, "Scene_step_script_record (seed %u, cur 0x%X, mode %u): ram 0x%X: got 0x%02X, want 0x%02X\n", seed, cur, mode, j, ps1ram[j], exp_ram[j]);
                break;
            }
        ok = 0;
    }
    if (memcmp(g_scratch, exp_scr, PS1_SCRATCH_SIZE) != 0) {
        fprintf(stderr, "Scene_step_script_record (seed %u): a scratchpad difference\n", seed);
        ok = 0;
    }
    return ok;
}

void functest_Scene_step_script_record(void) {
    /* OUTSIDE; cur+2 on D_800C4C58's low half; cur[8], cur[9] = D_800C4C50/51; cur+2 on D_800C4C58's high half, cur[8] = Scene_script_first_selector_frames; cur+2 on
     * Scene_script_total_frames's high half, cur[8] = Scene_script_second_selector_frames; cur[8], cur[9] = Scene_script_record_address's low bytes; cur[8] = D_800C4C58; cur+2 on Scene_script_total_frames's low half;
     * cur+2 on D_800C4C4C; cur+2 on D_800C4C50/51 */
    static const u32 curs[] = {OUTSIDE, 0xC4C56u, 0xC4C48u, 0xC4C58u, 0xC4C5Cu, 0xC4CE4u, 0xC4C50u, 0xC4C5Au, 0xC4C4Au, 0xC4C4Eu};
    unsigned per_cur[sizeof curs / sizeof curs[0]] = {0};
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    u8 old_scr[PS1_SCRATCH_SIZE];
    unsigned c, m, e, i, n = 0;
    u32 r = 0x0001F070u;
    int matched;

    FT_CHECK(old_ram != NULL);
    if (old_ram == NULL) return;
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(old_scr, g_scratch, PS1_SCRATCH_SIZE);
    n_match = n_neg1 = n_d50 = n_e50 = n_d51 = n_e51 = 0;
#define NEXT() (r = r * 1664525u + 1013904223u, r >> 4)
    for (i = 0; i < PS1_RAM_SIZE; i += 4) {
        u32 w = NEXT();

        wr32(base_ram + i, w ^ (r << 7));
    }
    for (c = 0; c < sizeof curs / sizeof curs[0]; c++)
        for (m = 0; m < 4; m++)
            for (e = 0; e < 4; e++) {
                FT_CHECK(run_case(NEXT(), curs[c], m, e & 1, e >> 1, &matched));
                per_cur[c] += matched;
                n_match += matched;
                n++;
            }
    for (i = 0; i < 600; i++) {
        u32 seed = NEXT(), cur = curs[NEXT() % (sizeof curs / sizeof curs[0])];
        unsigned mode = NEXT() % 4, eqs = NEXT();

        FT_CHECK(run_case(seed, cur, mode, (eqs & 1) != 0, (eqs & 2) != 0, &matched));
        n_match += matched;
        n++;
    }
#undef NEXT
    FT_CHECK(n == 10 * 4 * 4 + 600);
    for (c = 0; c < sizeof curs / sizeof curs[0]; c++) {
        if (per_cur[c] == 0) fprintf(stderr, "Scene_step_script_record: cur 0x%X never matched\n", curs[c]);
        FT_CHECK(per_cur[c] > 0);
    }
    FT_CHECK(n_match > 0 && n_neg1 > 0 && n_d50 > 0 && n_e50 > 0 && n_d51 > 0 && n_e51 > 0);
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, old_scr, PS1_SCRATCH_SIZE);
    free(old_ram);
}
