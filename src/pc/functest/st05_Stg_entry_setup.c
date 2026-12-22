/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the symbols, flag numbers, scratchpad offsets and masks derived by hand from the asm. */
/* SUPPLEMENTARY integration coverage (the primary equivalence test, with recording doubles for every callee, is st05_Stg_entry_setup_dbl.c): the real callees on one fixture family.
 * Equivalence test of `Stg_entry_setup` of the st05 overlay (src/ovl/st05/title_intro_raid_scenes.c, MATCHING since m7-swfix15; the C symbol of the PC build is st05__Stg_entry_setup): the set-up of the
 * Downtown stage's draw parameters and objects for the entry i = D_800C1B61. The expectation comes from the original asm (Stg_entry_setup.s of the matching build's split):
 *
 *   - Backdrop_load_layers(St05_entry_backdrop_lists[i]) first; then, with o = i * 8 (the byte re-read after the call): the scratchpad halfwords 0x44 = D_80164006[o], 0x46 = D_80164007[o] (unsigned
 *     bytes), the bytes 0x40 = D_80164004[o], 0x42 = D_80164006[o] + D_80164004[o], 0x41 = D_80164005[o], 0x43 = D_80164007[o] + D_80164005[o], the word 0x4C = 0x8015C000 and
 *     the word 0x48 = the word at D_80164008 + o;
 *   - i == 0: Sce_flag_test(0x208) != 0: D_800B5320 = 4, D_800B5321 = 0, D_800B55FE = -1; else Sce_flag_test(0x235) != 0: D_800B5321 = 1, D_800B5320 = 0, D_800B55FE = -1; else
 *     D_800B55FE = 0 (D_800B5320 and D_800B5321 stay); then, when Sce_flag_test(0x214) != 0 and Sce_flag_test(0x24A) == 0, Stage_idx_swap_node(Map_cell_tile(St05_entry_tile_swap_cells), 0xF0000) and
 *     (St05_entry_tile_swap_cells + 8 bytes, 0xF0100) -- those two calls are asm functions (stubs in this build, which stop the program), so the test never reaches them (flag 0x214 set with
 *     0x24A clear and i == 0 is excluded);
 *   - i == 1: Sce_flag_test(9) == 0: D_800B55FE = 1; any other i: nothing more of this kind;
 *   - then the word 0x50 = St05_entry_scratchpad50_words[i], Stage_spawn_entry_list(St05_entry_spawn_lists[i], D_800C356D), Scene_apply_environment(St05_environment_blocks + St05_entry_environment_indices[i] * 8, St05_entry_environment_records + i * 40), Map_overlay_select_stage_row(0) and
 *     St05_apply_chapter_lock_rows() (its st05 callee, C; it reaches the asm Stg_bind_window_node_to_tile only when D_800C1B62 - 9 is below 2 as an unsigned byte and i == 0: excluded).
 *
 * Two independent expectations per case: (1) by construction: the scratchpad rectangle, 0x48, 0x4C, 0x50, the argument word the callee Backdrop_load_layers leaves at scratchpad 0x54 and
 * the three state bytes, derived from the tables and the flag bits by arithmetic (the flag bit n is 0x80 >> (n & 7) of byte n >> 3 of Sce_flag), checked on the C result; (2) `model()`,
 * the asm's steps in its order with its registers, calling the same real callees with the arguments the asm passes, run on a copy of the same start image: the whole 2 MiB
 * `ps1ram` and the scratchpad of the C result must equal the model's, so a wrong argument, a missing, extra or reordered call or a stray store shows through the callees' effects
 * (the scratch word 0x54, the player's record, the environment copies, the flags the table walk changes, D_800989FC). Neither expectation calls the C. Synthetic data at the symbols'
 * offsets in `ps1ram`; the entry i takes 0..4 (the tables hold five entries; the callers set it from the stage's entry, larger values were not audited and are not tested), D_800C1B62
 * 0..0x1F. Not covered: the two asm callees (stubs) and the effects of the real callees beyond what the whole-image comparison of this one fixture family shows (they have their
 * own tests). */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "scene.h"

void st05__Stg_entry_setup(void);
void st05__St05_apply_chapter_lock_rows(void);
void Backdrop_load_layers(u32 *tables);
void Stage_spawn_entry_list(u8 *list, s32 place);
void Scene_apply_environment(u8 *src, u8 *p);
void Map_overlay_select_stage_row(s32 tile_address);

#define O_IDX 0x000C1B61u    /* D_800C1B61 (s8) */
#define O_B62 0x000C1B62u    /* D_800C1B62 (s8) */
#define O_PLACE 0x000C356Du  /* D_800C356D (s8) */
#define O_C356C 0x000C356Cu  /* D_800C356C (s8), Backdrop_load_layers's gate */
#define O_5320 0x000B5320u   /* D_800B5320 */
#define O_5321 0x000B5321u   /* D_800B5321 */
#define O_55FE 0x000B55FEu   /* D_800B55FE */
#define O_FLAGS 0x000BE378u  /* Sce_flag: the flag bits */
#define O_89FC 0x000989FCu   /* D_800989FC */
#define O_DCFC 0x0012DCFCu   /* St05_entry_backdrop_lists: five words, the tables Backdrop_load_layers reads */
#define O_DFB8 0x0012DFB8u   /* St05_entry_spawn_lists: five words, the spawn lists */
#define O_E1F4 0x0012E1F4u   /* St05_entry_scratchpad50_words: five words */
#define O_E208 0x0012E208u   /* St05_entry_environment_records: five 40-byte records */
#define O_E2D0 0x0012E2D0u   /* St05_environment_blocks: the blocks (copied 0x100 bytes from an offset) */
#define O_E438 0x0012E438u   /* St05_entry_environment_indices: five words, the block index */
#define O_T4 0x00164004u     /* D_80164004: the 8-byte entries x, y, w, h, word */
#define O_9B4 0x001309B4u    /* St05_area_lock_ids: eight id bytes (St05_apply_chapter_lock_rows) */
#define O_9BC 0x001309BCu    /* St05_area_lock_flag_rows: 8-byte entries of the state bytes */

#define SCR(off) ((u8 *)MEMMAP_PTR(SCRATCHPAD(off)))

static u8 init_ram[PS1_RAM_SIZE], c_ram[PS1_RAM_SIZE], keep_ram[PS1_RAM_SIZE];
static u8 init_scr[PS1_SCRATCH_SIZE], c_scr[PS1_SCRATCH_SIZE], keep_scr[PS1_SCRATCH_SIZE];

static u32 rng_state = 0x1008F4u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static u32 rd32(u32 off) {
    u32 v;
    memcpy(&v, ps1ram + off, 4);
    return v;
}
static void wr32(u32 off, u32 v) {
    memcpy(ps1ram + off, &v, 4);
}
static int flag_bit(u32 n) {
    return (ps1ram[O_FLAGS + (n >> 3)] & (0x80u >> (n & 7))) != 0;
}
static void put_flag(u32 n, int on) {
    u8 *p = &ps1ram[O_FLAGS + (n >> 3)];

    *p = (u8)(on ? (*p | (0x80u >> (n & 7))) : (*p & ~(0x80u >> (n & 7))));
}

/* the asm of Stg_entry_setup, on the current image, calling the real callees */
static void model(void) {
    s32 t0, a0, v0, v1, a1, a2;

    Backdrop_load_layers((u32 *)(ps1ram + (rd32(O_DCFC + 4u * (u32)(s8)ps1ram[O_IDX]) & 0x1FFFFFu)));
    t0 = (s8)ps1ram[O_IDX];
    a0 = t0 * 8;
    v0 = ps1ram[O_T4 + 2 + (u32)a0];
    *(u16 *)SCR(0x44) = (u16)v0;
    v1 = ps1ram[O_T4 + 3 + (u32)a0];
    *(u16 *)SCR(0x46) = (u16)v1;
    a1 = ps1ram[O_T4 + 0 + (u32)a0];
    *SCR(0x40) = (u8)a1;
    a2 = ps1ram[O_T4 + 1 + (u32)a0];
    v0 = v0 + a1;
    *SCR(0x42) = (u8)v0;
    v1 = v1 + a2;
    *SCR(0x41) = (u8)a2;
    *SCR(0x43) = (u8)v1;
    v0 = (s32)rd32(O_T4 + 4 + (u32)a0);
    *(u32 *)SCR(0x4C) = STAGE_CLEAR_FIRST;
    *(u32 *)SCR(0x48) = (u32)v0;
    if (t0 == 0) {
        if (flag_bit(0x208)) {
            ps1ram[O_5320] = 4;
            ps1ram[O_5321] = 0;
            ps1ram[O_55FE] = 0xFF;
        } else if (flag_bit(0x235)) {
            ps1ram[O_5321] = 1;
            ps1ram[O_5320] = 0;
            ps1ram[O_55FE] = 0xFF;
        } else {
            ps1ram[O_55FE] = 0;
        }
        /* flag 0x214 set and 0x24A clear: Map_cell_tile / Stage_idx_swap_node, excluded */
    } else if (t0 == 1) {
        if (!flag_bit(9))
            ps1ram[O_55FE] = 1;
    }
    v0 = t0 * 4;
    a1 = (s8)ps1ram[O_PLACE];
    a0 = (s32)rd32(O_DFB8 + (u32)v0);
    v0 = (s32)rd32(O_E1F4 + (u32)v0);
    *(u32 *)SCR(0x50) = (u32)v0;
    Stage_spawn_entry_list(ps1ram + ((u32)a0 & 0x1FFFFFu), a1);
    a1 = (s8)ps1ram[O_IDX];
    v1 = a1 * 4;
    a1 = (v1 + a1) * 8; /* i * 40 */
    a0 = (s32)rd32(O_E438 + (u32)v1);
    Scene_apply_environment(ps1ram + O_E2D0 + (u32)a0 * 8u, ps1ram + O_E208 + (u32)a1);
    Map_overlay_select_stage_row(0);
    st05__St05_apply_chapter_lock_rows();
}

static int ncases, npaths[4];

static void fill_random(u32 off, u32 len) {
    u32 i;

    for (i = 0; i < len; i++)
        ps1ram[off + i] = (u8)rng();
}

static void report(const char *what, const u8 *got, const u8 *want, u32 len, u32 base) {
    u32 i;

    for (i = 0; i < len; i++)
        if (got[i] != want[i]) {
            fprintf(stderr, "st05 Stg_entry_setup: %s differs at 0x%X: 0x%02X, want 0x%02X\n", what, base + i, got[i], want[i]);
            return;
        }
}

static void run_case(u32 idx, u32 b62, u32 f208, u32 f235, u32 f214, u32 f24a, u32 f9, u32 place) {
    u32 i;
    int ok_ram, ok_scr, ok;
    u32 e;

    memset(ps1ram, 0, PS1_RAM_SIZE);
    memset(g_scratch, 0, PS1_SCRATCH_SIZE);
    fill_random(O_FLAGS, 0x180);
    fill_random(O_E208, 5 * 40);
    fill_random(O_E2D0, 0x400);
    fill_random(O_T4, 5 * 8);
    fill_random(O_9B4, 8 + 0x20 * 8);
    fill_random(0x000B5300, 0x100); /* the sum, lists and counters around D_800B5320 */
    fill_random(0x000BE000, 0x100);
    fill_random(0x000B51B0, 0x600); /* the player record the spawn list may fill */
    ps1ram[O_IDX] = (u8)idx;
    ps1ram[O_B62] = (u8)b62;
    ps1ram[O_PLACE] = (u8)place;
    ps1ram[O_C356C] = (u8)(rng() % 0xFEu); /* not -1: Backdrop_load_layers goes on */
    ps1ram[O_5320] = (u8)rng();
    ps1ram[O_5321] = (u8)rng();
    ps1ram[O_55FE] = (u8)rng();
    wr32(O_89FC, 0x5A5A0000u | rng() % 0xFFFFu | 1u);
    put_flag(0x208, (int)f208);
    put_flag(0x235, (int)f235);
    put_flag(0x214, (int)f214);
    put_flag(0x24A, (int)f24a);
    put_flag(9, (int)f9);
    for (e = 0; e < 5; e++) {
        u32 tab = 0x001A0000u + e * 0x100u, lst = 0x001A1000u + e * 0x100u;

        wr32(O_DCFC + 4 * e, PS1_KSEG0_BASE | tab); /* a table of eleven zero words: Backdrop_load_layers only stores its argument */
        wr32(O_DFB8 + 4 * e, PS1_KSEG0_BASE | lst);
        wr32(O_E1F4 + 4 * e, rng());
        wr32(O_E438 + 4 * e, rng() % 21u);
        /* the spawn list: one record of kind 0 (the player's: flag byte, kind byte, h2 = the player index in its high byte, h4, w8, v), then the terminator */
        ps1ram[lst + 0] = (u8)(0x10 + e);
        ps1ram[lst + 1] = 0;
        ps1ram[lst + 2] = (u8)rng();
        ps1ram[lst + 3] = (u8)(rng() & 1u);
        ps1ram[lst + 4] = (u8)rng();
        ps1ram[lst + 5] = (u8)rng();
        fill_random(lst + 8, 12);
        ps1ram[lst + 0x14] = 0xFF;
    }
    for (i = 0; i < 5; i++)
        (void)i;

    memcpy(init_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(init_scr, g_scratch, PS1_SCRATCH_SIZE);

    st05__Stg_entry_setup();
    ncases++;
    memcpy(c_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(c_scr, g_scratch, PS1_SCRATCH_SIZE);

    /* (1) by construction, on the C result */
    {
        u32 o = idx * 8u;
        u8 x = init_ram[O_T4 + o], y = init_ram[O_T4 + o + 1], w = init_ram[O_T4 + o + 2], h = init_ram[O_T4 + o + 3];
        u32 want48, want50, tabw = PS1_KSEG0_BASE | (0x001A0000u + idx * 0x100u);
        u8 want5320 = init_ram[O_5320], want5321 = init_ram[O_5321], want55fe = init_ram[O_55FE];

        memcpy(&want48, &init_ram[O_T4 + o + 4], 4);
        memcpy(&want50, &init_ram[O_E1F4 + 4 * idx], 4);
        if (idx == 0) {
            if (f208) {
                want5320 = 4;
                want5321 = 0;
                want55fe = 0xFF;
            } else if (f235) {
                want5321 = 1;
                want5320 = 0;
                want55fe = 0xFF;
            } else {
                want55fe = 0;
            }
        } else if (idx == 1 && !f9) {
            want55fe = 1;
        }
        ok = c_scr[0x40] == x && c_scr[0x41] == y && c_scr[0x42] == (u8)(w + x) && c_scr[0x43] == (u8)(h + y) && c_scr[0x44] == w && c_scr[0x45] == 0 && c_scr[0x46] == h &&
             c_scr[0x47] == 0 && memcmp(c_scr + 0x48, &want48, 4) == 0 && *(u32 *)(c_scr + 0x4C) == STAGE_CLEAR_FIRST && memcmp(c_scr + 0x50, &want50, 4) == 0 &&
             *(u32 *)(c_scr + 0x54) == tabw && c_ram[O_5320] == want5320 && c_ram[O_5321] == want5321 && c_ram[O_55FE] == want55fe;
        /* D_800989FC is cleared by St05_apply_chapter_lock_rows */
        ok = ok && memcmp(c_ram + O_89FC, "\0\0\0\0", 4) == 0;
        if (!ok)
            fprintf(stderr, "st05 Stg_entry_setup: idx %u b62 %u: direct effects differ from the construction\n", idx, b62);
        FT_CHECK(ok);
    }

    /* (2) the asm model on the same start image */
    memcpy(ps1ram, init_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, init_scr, PS1_SCRATCH_SIZE);
    model();
    ok_ram = memcmp(c_ram, ps1ram, PS1_RAM_SIZE) == 0;
    ok_scr = memcmp(c_scr, g_scratch, PS1_SCRATCH_SIZE) == 0;
    if (!ok_ram) {
        for (i = 0; i < PS1_RAM_SIZE; i++)
            if (c_ram[i] != ps1ram[i]) {
                fprintf(stderr, "st05 Stg_entry_setup: idx %u b62 %u place %u: ps1ram differs at 0x%X: C 0x%02X, model 0x%02X\n", idx, b62, place, i, c_ram[i], ps1ram[i]);
                break;
            }
    }
    if (!ok_scr)
        report("scratchpad", c_scr, g_scratch, PS1_SCRATCH_SIZE, 0);
    FT_CHECK(ok_ram);
    FT_CHECK(ok_scr);
    npaths[idx == 0 ? (f208 ? 0 : f235 ? 1 : 2) : idx == 1 ? 3 : 3]++;
}

void functest_st05_Stg_entry_setup(void) {
    u32 i, idx, b62;

    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);

    /* every entry with every flag combination that avoids the stubs, and the state byte D_800C1B62 at the edges (not 9 or 10 with entry 0) */
    for (idx = 0; idx < 5; idx++) {
        static const u32 B62[] = {0, 1, 8, 11, 0x1F, 5, 12, 7};

        for (b62 = 0; b62 < sizeof(B62) / sizeof(B62[0]); b62++) {
            u32 m;

            for (m = 0; m < 32; m++) {
                u32 f208 = m & 1, f235 = (m >> 1) & 1, f214 = (m >> 2) & 1, f24a = (m >> 3) & 1, f9 = (m >> 4) & 1;

                if (idx == 0 && f214 && !f24a)
                    continue; /* Stage_idx_swap_node: an asm function */
                run_case(idx, B62[b62], f208, f235, f214, f24a, f9, (m & 7) ? (m & 7) : 0);
            }
        }
    }
    /* random */
    for (i = 0; i < 1500; i++) {
        u32 r = rng();

        idx = r % 5u;
        b62 = (r >> 4) % 0x20u;
        if (idx == 0 && (b62 == 9 || b62 == 10))
            b62 = 11;
        {
            u32 f214 = (r >> 9) & 1, f24a = (r >> 10) & 1;

            if (idx == 0 && f214 && !f24a)
                f24a = 1;
            run_case(idx, b62, (r >> 11) & 1, (r >> 12) & 1, f214, f24a, (r >> 13) & 1, (r >> 14) & 3);
        }
    }
    FT_CHECK(ncases > 1600);
    FT_CHECK(npaths[0] > 0 && npaths[1] > 0 && npaths[2] > 0 && npaths[3] > 0);

    memcpy(ps1ram, keep_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, keep_scr, PS1_SCRATCH_SIZE);
}
