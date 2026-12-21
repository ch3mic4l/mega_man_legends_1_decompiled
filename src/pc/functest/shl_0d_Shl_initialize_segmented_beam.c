/* DATA-OK: synthetic beam record, player row and tables in ps1ram; assembly-derived callback trace. */
/* shl_0d Shl_initialize_segmented_beam (func_800D8840), MATCHING: the variant is byte 2 of the player's slot-0xD row, read as the declared
 * PL_WORK field f4F4.pad53D[0x21] (+0x55E). Each variant 0..7 is set there with different bytes beside it (+0x55D, +0x55F and the rest of
 * the row), and the four tables it indexes are filled with per-entry values: the record must take exactly entry `variant` of each. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>

void shl_0d__Shl_initialize_segmented_beam(StgRec *rec);
#define REC 0x140000u
#define SIZE 0x400u
#define ENTRY 0x141000u      /* the slot-0xD entry table Weapon_get_slot_hit_value reads (Weapon_slot_stat_tables[0xD] points here) */
#define PL 0xB51B0u          /* Player_work */
#define ROW (PL + 0x550u)    /* the player's bytes around slot row 0xD (+0x55C..+0x563) */
#define ROWSIZE 0x20u
/* Shl0d_beam_step_factors and Shl0d_beam_length_scales have eight bytes each.
 * Shl0d_beam_contact_radii and Shl0d_beam_width_scales have eight s32 entries each. */
#define TABLES 0xD9258u
#define TABSIZE 0x50u
#define SLOTPTR (0x89EACu + 0xDu * 4)
static int events[8], nevents;
static long long hook(int kind, long long a, long long b, long long c) {
    if (kind == FTG_NEARCLEAR) {
        FT_CHECK(a == (s8)0x9D && b == 0 && c == 0);
    } else {
        FT_CHECK(a == (long long)(intptr_t)(ps1ram + REC) && b == 0 && c == 0);
    }
    if (nevents < 8) events[nevents++] = kind;
    return 0;
}
static void sound(s16 id, void *pos) {
    FT_CHECK(id == 0x136 && pos == ps1ram + REC + 0x14);
    if (nevents < 8) events[nevents++] = -1;
}
static void w32(u8 *p, u32 v) { memcpy(p, &v, 4); }
void functest_shl_0d_Shl_initialize_segmented_beam(void) {
    static const int want[] = {FTG_NEARCLEAR, FTG_SHL_8AB8, FTG_F9C4, FTG_SHL_8D08, -1};
    u8 saved[SIZE], saved_row[ROWSIZE], saved_tab[TABSIZE], saved_entry[0x40], saved_slot[4], expected[SIZE];
    unsigned v, decoy, i;
    memcpy(saved, ps1ram + REC, SIZE); memcpy(saved_row, ps1ram + ROW, ROWSIZE); memcpy(saved_tab, ps1ram + TABLES, TABSIZE);
    memcpy(saved_entry, ps1ram + ENTRY, sizeof(saved_entry)); memcpy(saved_slot, ps1ram + SLOTPTR, 4);
    for (i = 0; i < 8; i++) {
        ps1ram[TABLES + i] = (u8)(0x40 + i);                    /* Shl0d_beam_step_factors[i] -> +0xBF */
        ps1ram[TABLES + 8 + i] = (u8)(0x60 + i);                /* Shl0d_beam_length_scales[i] -> +0xBE */
        w32(ps1ram + TABLES + 0x10 + i * 4, 0x11110000u + i);   /* Shl0d_beam_contact_radii[i] -> fC0 */
        w32(ps1ram + TABLES + 0x30 + i * 4, 0x22220000u + i);   /* Shl0d_beam_width_scales[i] -> +0xC8 */
    }
    w32(ps1ram + SLOTPTR, PS1_A(ps1ram + ENTRY));
    memset(ps1ram + ENTRY, 0, sizeof(saved_entry));
    ps1ram[ENTRY + 3 * 8] = 0x80; ps1ram[ENTRY + 3 * 8 + 1] = 0xFF;   /* entry 3, halfword 0: -128 */
    ft_gen_hook = hook; ft_hook_Sound_queue_command_at = sound;
    for (decoy = 0; decoy < 2; decoy++) for (v = 0; v < 8; v++) {
        for (i = 0; i < SIZE; i++) expected[i] = (u8)(i * 13u + v + decoy);
        expected[0x0D] = 0x9D;
        memcpy(ps1ram + REC, expected, SIZE);
        for (i = 0; i < ROWSIZE; i++) ps1ram[ROW + i] = (u8)(decoy ? 7 - (i & 7) : 0xF0 + i);
        ps1ram[PL + 0x55C] = 3;                           /* row 0xD byte 0: Weapon_get_slot_hit_value's entry index */
        ps1ram[PL + 0x55E] = (u8)v;                       /* row 0xD byte 2: the variant */
        expected[0x00] |= 6; expected[0x06] |= 0x20; expected[0x08] = 1;
        for (i = 0x09; i <= 0x0F; i++) expected[i] = 0;
        expected[0xBD] = 8; expected[0xBE] = (u8)(0x60 + v); expected[0xBF] = (u8)(0x40 + v);
        w32(expected + 0xC0, 0x11110000u + v); w32(expected + 0xC4, (u32)-128); w32(expected + 0xC8, 0x22220000u + v);
        w32(expected + 0xB4, 0x02808080u); memset(expected + 0xCC, 0, 0x40); w32(expected + 0x78, PS1_A(ps1ram + 0xD92A8u));
        nevents = 0;
        shl_0d__Shl_initialize_segmented_beam((StgRec *)(ps1ram + REC));
        FT_CHECK(nevents == 5 && memcmp(events, want, sizeof(want)) == 0);
        {
            volatile const u8 *actual = ps1ram + REC;
            unsigned mismatches = 0;
            for (i = 0; i < SIZE; i++) mismatches += actual[i] != expected[i];
            FT_CHECK(mismatches == 0);
        }
    }
    ft_gen_hook = NULL; ft_hook_Sound_queue_command_at = NULL;
    memcpy(ps1ram + REC, saved, SIZE); memcpy(ps1ram + ROW, saved_row, ROWSIZE); memcpy(ps1ram + TABLES, saved_tab, TABSIZE);
    memcpy(ps1ram + ENTRY, saved_entry, sizeof(saved_entry)); memcpy(ps1ram + SLOTPTR, saved_slot, 4);
}
