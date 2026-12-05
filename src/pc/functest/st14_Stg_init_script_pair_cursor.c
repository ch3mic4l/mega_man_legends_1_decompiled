/* DATA-OK: synthetic cursor and nine-word tables. The asm stores six signed
 * halfwords and two table words. Every index 0..8 is tested; controls omit
 * each stored byte. The record and both shared tables are restored exactly. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>

void st14__Stg_init_script_pair_cursor(s32 unused, StgTabRec *r, s32 table_index);
extern s32 St14_model_row_scripts_10_11[9];
extern s32 St14_model_row_scripts_12_13[9];

#define T_REC 0x140000u
#define T_WIN 0x20u
#define T_ROWS 9u /* St14_model_row_scripts_12_13 follows St14_model_row_scripts_10_11 at +0x24 */

void functest_st14_Stg_init_script_pair_cursor(void) {
    s32 save54[T_ROWS], save78[T_ROWS];
    u8 save_rec[T_WIN], before[T_WIN], want[T_WIN], alt[T_WIN];
    unsigned seed, idx, i, p, ctl = 0;

    memcpy(save_rec, ps1ram + T_REC, T_WIN);
    memcpy(save54, St14_model_row_scripts_10_11, sizeof save54); memcpy(save78, St14_model_row_scripts_12_13, sizeof save78);
    for (seed = 0; seed < 16; seed++)
    for (idx = 0; idx < T_ROWS; idx++) {
        u32 w;
        for (i = 0; i < T_ROWS; i++) {
            St14_model_row_scripts_10_11[i] = (s32)(seed * 0x9E3779B1u + i * 0x01010101u);
            St14_model_row_scripts_12_13[i] = (s32)~(seed * 0x85EBCA6Bu + i * 0x10203040u);
        }
        for (i = 0; i < T_WIN; i++) {
            ps1ram[T_REC + i] = (u8)(0x31 + i * 7 + seed); /* never 0 or 0xFF in +0..+0xB */
        }
        memcpy(before, ps1ram + T_REC, T_WIN);
        memcpy(want, before, T_WIN);
        memset(want + 0, 0, 2); memset(want + 2, 0xFF, 2); memset(want + 4, 0, 4);
        memset(want + 8, 0xFF, 2); memset(want + 0xA, 0, 2);
        w = (u32)St14_model_row_scripts_10_11[idx]; memcpy(want + 0xC, &w, 4);
        w = (u32)St14_model_row_scripts_12_13[idx]; memcpy(want + 0x10, &w, 4);
        st14__Stg_init_script_pair_cursor((s32)(seed * 0x777), (StgTabRec *)(ps1ram + T_REC), (s32)idx);
        FT_CHECK(memcmp(ps1ram + T_REC, want, T_WIN) == 0);
        /* negative controls: one byte of each pair stored, the other kept */
        for (p = 0; p < 0xC; p++) {
            memcpy(alt, want, T_WIN);
            alt[p] = before[p];
            FT_CHECK(memcmp(ps1ram + T_REC, alt, T_WIN) != 0);
            ctl++;
        }
    }
    FT_CHECK(ctl == 16 * T_ROWS * 0xC);
    memcpy(ps1ram + T_REC, save_rec, T_WIN);
    memcpy(St14_model_row_scripts_10_11, save54, sizeof save54); memcpy(St14_model_row_scripts_12_13, save78, sizeof save78);
    FT_CHECK(memcmp(ps1ram + T_REC, save_rec, T_WIN) == 0);
    FT_CHECK(memcmp(St14_model_row_scripts_10_11, save54, sizeof save54) == 0);
    FT_CHECK(memcmp(St14_model_row_scripts_12_13, save78, sizeof save78) == 0);
}
