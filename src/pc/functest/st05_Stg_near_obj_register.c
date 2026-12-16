/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the symbols, record offsets and flag values derived by hand from the asm. */
/* Regression test of the MATCHING `st05:Stg_near_obj_register` (src/ovl/st05/text_8011A194.c; the C symbol of the PC build is st05__Stg_near_obj_register) through the REAL
 * `Nearobj_append_pair` (src/main/nearobj_table.c; no double). The overlay function builds the first source on its stack (three signed halfwords: twice the record's position at +0x14
 * minus its copy at +0x2C) and the helper copies EIGHT bytes from it (`*(NearSrc8 *)r = *(NearSrc8 *)a`): the stack array has a fourth halfword for that copy (PS1_RESIDUE zeroes
 * it on the host), so `make pc-san-test` (ASan) reports no stack over-read; with a three-halfword array it did. The table entry's halfword at +6 is overwritten by the flags store, so
 * the fourth halfword never reaches the table.
 * Expected values come from the description of the call, not from the C: entry 0 is the three halfwords 2 * pos - copy (the position halfwords and the copy are negative in some
 * cases), the halfword at +6 is (0x20 >> 2) | 0x200 | flag with flag 0xA000 (bit 6 of the byte +3), 0x6000 (the signed byte +0xC not 0) or 0x4000, entry 1 starts with the record's
 * own position +0x14, the link word of both entries is the tag (0x08000005, or the player's table value | 0x08000000: 0x1000 when D_800B5321 is 0), and the count becomes 2. The mask word
 * Nearobj_slot_mask is 0, so the helper stops after the two records. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "nearobj.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <string.h>

void st05__Stg_near_obj_register(StgRec *obj);

#define REC 0x00140000u       /* the stage record */
#define TAB_ROW 0x00141000u   /* the player's table row (Weapon_slot_stat_tables[2] points here) */
#define NEAR_TAB 0x000A2F48u  /* Nearobj_table */
#define LINKS 0x000A32E0u     /* Nearobj_entry_value */
#define COUNT 0x000988E0u     /* Nearobj_count */
#define MASK 0x00098798u      /* Nearobj_slot_mask */
#define SLOTS 0x00089EACu     /* Weapon_slot_stat_tables */
#define FLAG_5321 0x000B5321u /* D_800B5321 */
#define PLAYER 0x000B51B0u    /* Player_work */

static u16 hw(u32 off) {
    u16 v;

    memcpy(&v, ps1ram + off, 2);
    return v;
}
static u32 wd(u32 off) {
    u32 v;

    memcpy(&v, ps1ram + off, 4);
    return v;
}
static void put16(u32 off, s16 v) {
    memcpy(ps1ram + off, &v, 2);
}
static void put32(u32 off, u32 v) {
    memcpy(ps1ram + off, &v, 4);
}

void functest_st05_Stg_near_obj_register(void) {
    static u8 keep_rec[0x100], keep_tab[0x40], keep_links[0x10], keep_row[0x10], keep_player[0x20 + 0x520];
    u8 keep_count[4], keep_mask[4], keep_slots[0x10], keep_flag;
    static const s16 POS[3] = {10, -20, 30}, COPY[3] = {3, -5, -7};
    static const struct {
        u8 f03, f0C, flag5321;
        u16 flag;
        u32 tag;
    } C[] = {
        {0x40, 0, 1, 0xA000, 0x08000005},
        {0x00, 1, 1, 0x6000, 0x1234 | 0x08000000},
        {0x00, 0xFF, 1, 0x6000, 0x1234 | 0x08000000},
        {0x00, 0, 1, 0x4000, 0x1234 | 0x08000000},
        {0x00, 0, 0, 0x4000, 0x1000 | 0x08000000},
    };
    u32 i, k;

    memcpy(keep_rec, ps1ram + REC, sizeof(keep_rec));
    memcpy(keep_tab, ps1ram + NEAR_TAB, sizeof(keep_tab));
    memcpy(keep_links, ps1ram + LINKS, sizeof(keep_links));
    memcpy(keep_row, ps1ram + TAB_ROW, sizeof(keep_row));
    memcpy(keep_player, ps1ram + PLAYER, sizeof(keep_player));
    memcpy(keep_count, ps1ram + COUNT, 4);
    memcpy(keep_mask, ps1ram + MASK, 4);
    memcpy(keep_slots, ps1ram + SLOTS, sizeof(keep_slots));
    keep_flag = ps1ram[FLAG_5321];

    for (i = 0; i < sizeof(C) / sizeof(C[0]); i++) {
        memset(ps1ram + REC, 0xA5, sizeof(keep_rec));
        memset(ps1ram + NEAR_TAB, 0xCC, sizeof(keep_tab));
        memset(ps1ram + LINKS, 0xCC, sizeof(keep_links));
        memset(ps1ram + PLAYER, 0, sizeof(keep_player)); /* the slot byte (Player_work + 0x504) is 0: the row's first halfword */
        memset(ps1ram + TAB_ROW, 0, sizeof(keep_row));
        put16(TAB_ROW, 0x1234);
        put32(SLOTS + 8, PS1_KSEG0_BASE | TAB_ROW); /* Weapon_slot_stat_tables[2] */
        put32(COUNT, 0);
        put32(MASK, 0);
        ps1ram[FLAG_5321] = C[i].flag5321;
        ps1ram[REC + 1] = 0x37;
        ps1ram[REC + 3] = C[i].f03;
        ps1ram[REC + 0xC] = C[i].f0C;
        for (k = 0; k < 3; k++) {
            put16(REC + 0x14 + 2 * k, POS[k]);
            put16(REC + 0x2C + 2 * k, COPY[k]);
        }
        put16(REC + 0x1A, 0x5A5A);

        st05__Stg_near_obj_register((StgRec *)(ps1ram + REC));

        FT_CHECK(wd(COUNT) == 2);
        for (k = 0; k < 3; k++) {
            FT_CHECK((s16)hw(NEAR_TAB + 2 * k) == (s16)(POS[k] * 2 - (u16)COPY[k]));
            FT_CHECK((s16)hw(NEAR_TAB + 12 + 2 * k) == POS[k]);
        }
        FT_CHECK(hw(NEAR_TAB + 6) == (u16)(0x08 | 0x200 | C[i].flag));
        FT_CHECK(hw(NEAR_TAB + 12 + 6) == (u16)(0x08 | 0x200 | C[i].flag));
        FT_CHECK(wd(LINKS) == C[i].tag && wd(LINKS + 4) == C[i].tag);
        FT_CHECK(ps1ram[NEAR_TAB + 24] == 0xCC); /* nothing past the two records */
    }

    memcpy(ps1ram + REC, keep_rec, sizeof(keep_rec));
    memcpy(ps1ram + NEAR_TAB, keep_tab, sizeof(keep_tab));
    memcpy(ps1ram + LINKS, keep_links, sizeof(keep_links));
    memcpy(ps1ram + TAB_ROW, keep_row, sizeof(keep_row));
    memcpy(ps1ram + PLAYER, keep_player, sizeof(keep_player));
    memcpy(ps1ram + COUNT, keep_count, 4);
    memcpy(ps1ram + MASK, keep_mask, 4);
    memcpy(ps1ram + SLOTS, keep_slots, sizeof(keep_slots));
    ps1ram[FLAG_5321] = keep_flag;
}
