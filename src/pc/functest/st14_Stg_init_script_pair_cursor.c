/* DATA-OK: synthetic records and table words only. m7-d16sweep6 r1: st14 Stg_init_script_pair_cursor, the sub-record reset.
 * ASM: halfword stores of 0 at +4, +0, +0xA and +6 (four D16 sites: STG_SET_BYTE_PAIR over the byte pairs f04/f05,
 * f00/f01, state/f0B and f06/f07), of -1 at +8 and +2 (two more, still the cast store: the macro's u16 value builds
 * 0xFFFF with an ori where the original loads -1), the word +0xC = D_80115D54[index] (a computed word over four bytes:
 * the cast store, by hand) and the word +0x10 = D_80115D78[index]; the first
 * argument is not read. The test seeds the two nine-word tables, runs every index, and compares the record's bytes
 * +0..+0x1F with a model (+0x14.. kept). Negative controls: for each of the six halfword stores, a model that stores one byte of
 * it only (the other kept from before) must differ from the C's image (each counted). Saved and put back: the record
 * window and the two tables. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>

void st14__Stg_init_script_pair_cursor(s32 unused, StgRec *r, s32 table_index);
extern s32 D_80115D54[];
extern s32 D_80115D78[];

#define T_REC 0x140000u
#define T_WIN 0x20u
#define T_ROWS 9u /* D_80115D78 follows D_80115D54 at +0x24 */

void functest_st14_Stg_init_script_pair_cursor(void) {
    s32 save54[T_ROWS], save78[T_ROWS];
    u8 save_rec[T_WIN], before[T_WIN], want[T_WIN], alt[T_WIN];
    unsigned seed, idx, i, p, ctl = 0;

    memcpy(save_rec, ps1ram + T_REC, T_WIN);
    memcpy(save54, D_80115D54, sizeof save54); memcpy(save78, D_80115D78, sizeof save78);
    for (seed = 0; seed < 16; seed++)
    for (idx = 0; idx < T_ROWS; idx++) {
        u32 w;
        for (i = 0; i < T_ROWS; i++) {
            D_80115D54[i] = (s32)(seed * 0x9E3779B1u + i * 0x01010101u);
            D_80115D78[i] = (s32)~(seed * 0x85EBCA6Bu + i * 0x10203040u);
        }
        for (i = 0; i < T_WIN; i++) {
            ps1ram[T_REC + i] = (u8)(0x31 + i * 7 + seed); /* never 0 or 0xFF in +0..+0xB */
        }
        memcpy(before, ps1ram + T_REC, T_WIN);
        memcpy(want, before, T_WIN);
        memset(want + 0, 0, 2); memset(want + 2, 0xFF, 2); memset(want + 4, 0, 4);
        memset(want + 8, 0xFF, 2); memset(want + 0xA, 0, 2);
        w = (u32)D_80115D54[idx]; memcpy(want + 0xC, &w, 4);
        w = (u32)D_80115D78[idx]; memcpy(want + 0x10, &w, 4);
        st14__Stg_init_script_pair_cursor((s32)(seed * 0x777), (StgRec *)(ps1ram + T_REC), (s32)idx);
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
    memcpy(D_80115D54, save54, sizeof save54); memcpy(D_80115D78, save78, sizeof save78);
}
