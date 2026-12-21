/* Equivalence test of `Actor_stage_reset` (MATCHING since m7-solsw50) (src/main/game_8003BE40.c), mode 0 (arg1 == 0): resets an actor record from defaults.
 * The expectation comes from the original asm (Actor_stage_reset.s of the matching build's split), the mode-0 path, call by call:
 *
 *   - `Memory_range_zero(rec+0x454, rec+0x458)` then `Memory_range_zero(rec+0x474, rec+0x4B0)`: the callee clears first..last INCLUDE-
 *     SIVE (its own test), so the asm clears the two words at 0x454/0x458 and the sixteen words 0x474..0x4B0, and the word at
 *     **0x4B4 is not touched** (the pre-fix C passed `+0x4B4`, one word too far: on the player's record that is 0x800B5664);
 *   - `Actor_pad_masks_load(rec, Game_pad_mask_selection[0])` (the real C callee) copies the 16 halfwords of row `Game_pad_mask_selection[0]` of Actor_pad_mask_rows to +0x124 and
 *     derives the 16 at +0x144; `Player_reset_weapon_slots(rec)` (the real C callee) clears bytes 0..4 of the sixteen slots at +0x4F4 + 8*i and sets
 *     their halfword at +6 from the i-th table's second halfword (index byte 0);
 *   - the other stores are the constants of the C, in the asm's order; the player's record (Player_work) gets +2 = 0, every other +2 = 1;
 *     D_800C1B92 bit 0x80 picks (0, 0) or (3, 3) for +0/+6 and, in the clear case, the extra stores at +2/+3/+4/+8/+0xC.
 *
 * One expectation, by construction (a field-by-field list applied to a snapshot of the whole record with guards, no loop that clears the
 * words under test). Every byte of the record starts at a non-zero sentinel, so a store that the asm does not make shows. Cases: the
 * player's record at its real address (0x800B51B0, so the word at 0x800B5664 is the one the audit named), and a second record; with
 * D_800C1B92 bit 0x80 clear and set. Data is synthetic, in `ps1ram`. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

void Actor_stage_reset(void *actor, s32 restore_save);

#define PLAYER_OFF 0x000B51B0u
#define OTHER_OFF 0x000E0000u
#define REC 0x5F4u
#define GUARD 0x20u
#define IMG (GUARD + REC + GUARD)
#define OFF_FLAG_888C 0x0009888Cu /* Pool_player_in_use */
#define OFF_C1B92 0x000C1B92u     /* D_800C1B92 */
#define OFF_C1B64 0x000C1B64u     /* Game_pad_mask_selection */
#define OFF_ROWS 0x0008A04Cu      /* Actor_pad_mask_rows: rows of 16 halfwords */
#define OFF_TAB 0x00089EACu       /* Weapon_slot_stat_tables: 16 addresses */
#define OFF_ARR 0x00192000u       /* the 16 s16 arrays the table points at, 16 bytes apart */
#define ROW 1u

static void put32(u8 *p, u32 v) {
    memcpy(p, &v, 4);
}
static void put16(u8 *p, u32 v) {
    u16 h = (u16)v;
    memcpy(p, &h, 2);
}
static u16 row_hw(u32 k) {
    return (u16)(0x0101u * (k + 1) ^ 0x1000u);
}
static u16 arr_hw(u32 slot) {
    return (u16)(0x4000u + 0x111u * slot);
}

static void construct(u8 *img, int is_player, int bit80) {
    u8 *r = img + GUARD;
    u16 src[16];
    u32 i;

    if (bit80) {
        r[0] = 0; /* PS1-layout */
        r[6] = 0; /* PS1-layout */
    } else {
        r[0] = 3; /* PS1-layout */
        r[6] = 3; /* PS1-layout */
        r[2] = 0; /* PS1-layout */
        r[3] = 0; /* PS1-layout */
        put16(r + 4, 0); /* PS1-layout */
        put32(r + 0xC, 0); /* PS1-layout */
        put32(r + 8, 0); /* PS1-layout */
    }
    put32(r + 0x78, PS1_KSEG0_BASE + 0x97D90u); /* PS1-layout */
    r[0xBD] = 0; /* PS1-layout */
    r[0x75] = 0; /* PS1-layout */
    r[0x74] = 0; /* PS1-layout */
    r[0x77] = 0; /* PS1-layout */
    r[0x76] = 0; /* PS1-layout */
    put32(r + 0x184, 0); /* PS1-layout */
    r[0x110] = 0; /* PS1-layout */
    r[0x111] = 0; /* PS1-layout */
    r[0x449] = 0; /* PS1-layout */
    r[2] = is_player ? 0 : 1; /* PS1-layout */
    /* Actor_pad_masks_load: row ROW of Actor_pad_mask_rows */
    for (i = 0; i < 16; i++) {
        src[i] = row_hw(ROW * 16 + i);
        put16(r + 0x124 + 2 * i, src[i]); /* PS1-layout */
    }
    put16(r + 0x144, src[0] | src[1]); /* PS1-layout */
    put16(r + 0x146, src[0]); /* PS1-layout */
    put16(r + 0x148, src[4] | src[5]); /* PS1-layout */
    put16(r + 0x14A, src[5]); /* PS1-layout */
    put16(r + 0x14C, src[4] | src[5]); /* PS1-layout */
    put16(r + 0x14E, src[4]); /* PS1-layout */
    put16(r + 0x150, src[0] | src[1]); /* PS1-layout */
    put16(r + 0x152, src[0]); /* PS1-layout */
    put16(r + 0x154, src[0] | src[1]); /* PS1-layout */
    put16(r + 0x156, src[1]); /* PS1-layout */
    put16(r + 0x158, src[4] | src[5]); /* PS1-layout */
    put16(r + 0x15A, src[4]); /* PS1-layout */
    put16(r + 0x15C, src[4] | src[5]); /* PS1-layout */
    put16(r + 0x15E, src[5]); /* PS1-layout */
    put16(r + 0x160, src[0] | src[1]); /* PS1-layout */
    put16(r + 0x162, src[1]); /* PS1-layout */
    /* the mode-0 defaults */
    put16(r + 0xB0, 0x50); /* PS1-layout */
    put16(r + 0x6E, 0x50); /* PS1-layout */
    r[0x16A] = 0; /* PS1-layout */
    r[0x16B] = 0; /* PS1-layout */
    r[0x16C] = 0; /* PS1-layout */
    r[0x170] = 0; /* PS1-layout */
    r[0x172] = 0; /* PS1-layout */
    r[0x171] = 0; /* PS1-layout */
    r[0x173] = 1; /* PS1-layout */
    r[0x44C] = 0; /* PS1-layout */
    r[0x44E] = 0; /* PS1-layout */
    put32(r + 0x450, 0); /* PS1-layout */
    /* Memory_range_zero(+0x454, +0x458): both ends; Memory_range_zero(+0x474, +0x4B0): both ends, the word at +0x4B4 stays */
    put32(r + 0x454, 0); /* PS1-layout */
    put32(r + 0x458, 0); /* PS1-layout */
    for (i = 0; i < 16; i++)
        put32(r + 0x474 + 4 * i, 0); /* PS1-layout */
    /* Player_reset_weapon_slots: slots at +0x4F4 + 8*i */
    for (i = 0; i < 16; i++) {
        u8 *s = r + 0x4F4 + 8 * i; /* PS1-layout */
        s[0] = 0; /* PS1-layout */
        s[1] = 0; /* PS1-layout */
        s[2] = 0; /* PS1-layout */
        s[3] = 0; /* PS1-layout */
        s[4] = 0; /* PS1-layout */
        put16(s + 6, arr_hw(i)); /* PS1-layout */
    }
}

static void run_case(u32 off, int bit80, const char *what) {
    u8 img[IMG], want[IMG];
    u8 *a = ps1ram + off - GUARD;
    u32 k;
    int ok;

    for (k = 0; k < IMG; k++)
        img[k] = (u8)(((k * 7u + 0x5Au) | 1u) & 0xFF); /* odd, so never zero */
    memcpy(want, img, IMG);
    construct(want, off == PLAYER_OFF, bit80);

    memcpy(a, img, IMG);
    put32(ps1ram + OFF_FLAG_888C, 0);
    ps1ram[OFF_C1B92] = bit80 ? 0x80 : 0x00;
    ps1ram[OFF_C1B64] = (u8)ROW;
    for (k = 0; k < 32; k++)
        put16(ps1ram + OFF_ROWS + 2 * k, row_hw(k));
    for (k = 0; k < 16; k++) {
        u32 j;
        put32(ps1ram + OFF_TAB + 4 * k, PS1_KSEG0_BASE + OFF_ARR + 16 * k);
        for (j = 0; j < 8; j++)
            put16(ps1ram + OFF_ARR + 16 * k + 2 * j, j == 1 ? arr_hw(k) : 0xBEEF);
    }

    Actor_stage_reset(ps1ram + off, 0);

    ok = memcmp(a, want, IMG) == 0;
    if (!ok)
        for (k = 0; k < IMG; k++)
            if (a[k] != want[k]) {
                fprintf(stderr, "Actor_stage_reset(%s): byte 0x%X of the record: got 0x%02X, want 0x%02X\n", what,
                        (unsigned)k - GUARD, a[k], want[k]);
                break;
            }
    FT_CHECK(ok);
    /* the word one past the last cleared one, by name */
    FT_CHECK(memcmp(a + GUARD + 0x4B4, want + GUARD + 0x4B4, 4) == 0);
    FT_CHECK(memcmp(a + GUARD + 0x4B4, img + GUARD + 0x4B4, 4) == 0);
    FT_CHECK(memcmp(a + GUARD + 0x4B8, img + GUARD + 0x4B8, 4) == 0);
    {
        u32 flag;
        memcpy(&flag, ps1ram + OFF_FLAG_888C, 4);
        FT_CHECK(flag == (1u << 31));
    }
}

void functest_Actor_stage_reset(void) {
    run_case(PLAYER_OFF, 0, "player record, bit 0x80 clear");
    run_case(PLAYER_OFF, 1, "player record, bit 0x80 set");
    run_case(OTHER_OFF, 0, "other record, bit 0x80 clear");
    run_case(OTHER_OFF, 1, "other record, bit 0x80 set");
    memset(ps1ram + OFF_TAB, 0, 0x40);
    memset(ps1ram + OFF_ARR, 0, 16 * 16);
    memset(ps1ram + OFF_ROWS, 0, 64);
    ps1ram[OFF_C1B64] = 0;
    ps1ram[OFF_C1B92] = 0;
    memset(ps1ram + OFF_FLAG_888C, 0, 4);
    memset(ps1ram + PLAYER_OFF - GUARD, 0, IMG);
    memset(ps1ram + OTHER_OFF - GUARD, 0, IMG);
}
