/* DATA-OK: test fixtures, not game data. The hex literals are record offsets and table addresses read off the asm; the table bytes are made-up indices and halfwords. */
/* Equivalence test of `St17_orbit_actor_append_near_points` (MATCHING since m7-stagesingle3 r4, FUNCTIONAL before) of the st17 overlay (src/ovl/st17/text_80109334.c; the C symbol of the PC build is st17__St17_orbit_actor_append_near_points). The expectation comes from the original
 * asm, read instruction by instruction: eight rounds i = 0..7. The word at St17_orbit_near_hit_entries + 8 * i is zeroed; the 8-byte vector rec[0x180 + 8 * St17_orbit_near_joint_indices[i]] (the byte is signed) is copied to St17_orbit_near_point_slots + 8 * i;
 * then Nearobj_append_single(St17_orbit_near_point_slots + 8 * i, St17_orbit_near_point_radii[i], 0, 0x8000, rec[1], St17_orbit_near_hit_entries + 8 * i, 0x04080000, 0, i == 0 ? 0 : 0x80). Nearobj_append_single is C (the real one runs, with the near-object mask
 * Nearobj_slot_mask set to 0): record n of the near-object table Nearobj_table gets the copied vector (bytes 0..5), the flags halfword (b >> 2) | 0x8000 and the link word (rec[1] << 24) | the entry's address;
 * Nearobj_entry_value[n] = 0x04080000; the word at entry + 4 becomes the argument i (0 for the first round, 0x80 for the rest); the count Nearobj_count ends at 8. */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <string.h>

void st17__St17_orbit_actor_append_near_points(StgRec *r);

#define REC 0x00140000u
#define SLOT 0x00122A88u /* St17_orbit_near_point_slots: eight 8-byte vector slots */
#define ENT 0x00122AC8u  /* St17_orbit_near_hit_entries: eight 8-byte entries */
#define TIDX 0x0011BCF0u /* St17_orbit_near_joint_indices: eight signed index bytes */
#define T16 0x0011BCF8u  /* St17_orbit_near_point_radii: eight halfwords */
#define COUNT 0x000988E0u /* Nearobj_count */
#define MASK 0x00098798u  /* Nearobj_slot_mask */
#define TAB 0x000A2F48u   /* Nearobj_table: records of 12 bytes */
#define GT 0x000A32E0u    /* Nearobj_entry_value */
#define RECLEN 0x580u

static u32 rd32(u32 off) {
    u32 v;

    memcpy(&v, ps1ram + off, 4);
    return v;
}
static u16 rd16(u32 off) {
    u16 v;

    memcpy(&v, ps1ram + off, 2);
    return v;
}

void functest_st17_St17_orbit_actor_append_near_points(void) {
    /* two table sets: spread indices, and repeated ones with the largest index (the vector at rec + 0x180 + 8 * 10) */
    static const s8 IDX[2][8] = {{0, 1, 2, 3, 4, 5, 6, 7}, {10, 10, 3, 3, 0, 10, 9, 0}};
    static const u16 H16[2][8] = {{0x0010, 0x0123, 0x1FFC, 0x2468, 0x3000, 0x4567, 0x5A5A, 0x7FFF}, {0x0004, 0x0008, 0x000C, 0x0100, 0x0200, 0x0300, 0x0400, 0x0500}};
    static const u8 F1[3] = {0x00, 0x05, 0xE7};
    static u8 keep_rec[RECLEN], keep_slot[0x40], keep_ent[0x40], keep_t[0x20], keep_cnt[4], keep_mask[4], keep_tab[112], keep_gt[48];
    u32 set, fi, i, k;

    memcpy(keep_rec, ps1ram + REC, sizeof(keep_rec));
    memcpy(keep_slot, ps1ram + SLOT, sizeof(keep_slot));
    memcpy(keep_ent, ps1ram + ENT, sizeof(keep_ent));
    memcpy(keep_t, ps1ram + TIDX, sizeof(keep_t));
    memcpy(keep_cnt, ps1ram + COUNT, 4);
    memcpy(keep_mask, ps1ram + MASK, 4);
    memcpy(keep_tab, ps1ram + TAB, sizeof(keep_tab));
    memcpy(keep_gt, ps1ram + GT, sizeof(keep_gt));
    for (set = 0; set < 2; set++) {
        for (fi = 0; fi < 3; fi++) {
            u16 vec[11][4];

            memset(ps1ram + REC, 0xA5, RECLEN);
            for (i = 0; i < 11; i++) {
                vec[i][0] = (u16)(0x1000 + 0x111 * i);
                vec[i][1] = (u16)(0x2000 + 0x37 * i);
                vec[i][2] = (u16)(0x3000 + 0x77 * i);
                vec[i][3] = (u16)(0x5A00 + i);
                memcpy(ps1ram + REC + 0x180 + 8 * i, vec[i], 8);
            }
            ps1ram[REC + 1] = F1[fi];
            memset(ps1ram + SLOT, 0xEE, 0x40);
            memset(ps1ram + ENT, 0xAA, 0x40);
            memset(ps1ram + TAB, 0xDD, sizeof(keep_tab));
            memset(ps1ram + GT, 0xCC, sizeof(keep_gt));
            for (i = 0; i < 8; i++) {
                ps1ram[TIDX + i] = (u8)IDX[set][i];
                memcpy(ps1ram + T16 + 2 * i, &H16[set][i], 2);
            }
            memset(ps1ram + COUNT, 0, 4);
            memset(ps1ram + MASK, 0, 4);
            st17__St17_orbit_actor_append_near_points((StgRec *)(ps1ram + REC));

            FT_CHECK(rd32(COUNT) == 8);
            for (i = 0; i < 8; i++) {
                u32 rec = TAB + 12 * i;
                const u16 *v = vec[IDX[set][i]];
                u32 link = ((u32)F1[fi] << 24) | (ENT + 8 * i);

                FT_CHECK(rd32(ENT + 8 * i) == 0);
                FT_CHECK(rd32(ENT + 8 * i + 4) == (i == 0 ? 0u : 0x80u));
                FT_CHECK(memcmp(ps1ram + SLOT + 8 * i, v, 8) == 0);
                FT_CHECK(memcmp(ps1ram + rec, v, 6) == 0);
                FT_CHECK(rd16(rec + 6) == (u16)((H16[set][i] >> 2) | 0x8000));
                FT_CHECK(rd32(rec + 8) == link);
                FT_CHECK(rd32(GT + 4 * i) == 0x04080000u);
            }
            /* beyond the eight records and words nothing changed; the record and the tables are only read */
            FT_CHECK(ps1ram[TAB + 96] == 0xDD && ps1ram[TAB + 111] == 0xDD && ps1ram[GT + 32] == 0xCC && ps1ram[GT + 47] == 0xCC);
            for (i = 0; i < 11; i++) {
                FT_CHECK(memcmp(ps1ram + REC + 0x180 + 8 * i, vec[i], 8) == 0);
            }
            FT_CHECK(ps1ram[REC] == 0xA5 && ps1ram[REC + 1] == F1[fi] && ps1ram[REC + 2] == 0xA5 && ps1ram[REC + 0x17F] == 0xA5 && ps1ram[REC + RECLEN - 1] == 0xA5);
            for (k = 0; k < 8; k++) {
                FT_CHECK((s8)ps1ram[TIDX + k] == IDX[set][k] && rd16(T16 + 2 * k) == H16[set][k]);
            }
        }
    }
    memcpy(ps1ram + REC, keep_rec, sizeof(keep_rec));
    memcpy(ps1ram + SLOT, keep_slot, sizeof(keep_slot));
    memcpy(ps1ram + ENT, keep_ent, sizeof(keep_ent));
    memcpy(ps1ram + TIDX, keep_t, sizeof(keep_t));
    memcpy(ps1ram + COUNT, keep_cnt, 4);
    memcpy(ps1ram + MASK, keep_mask, 4);
    memcpy(ps1ram + TAB, keep_tab, sizeof(keep_tab));
    memcpy(ps1ram + GT, keep_gt, sizeof(keep_gt));
}
