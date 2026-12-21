#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "ps1ops.h"
#include "gte.h"
#include "psyq/libgte.h"
#include "psyq/libetc.h"
#include "psyq/libc.h"
#include "actoranim.h"
#include "playerpos.h"
#include "movecheck.h"
#include "actorhelpers.h"
#include "plwork.h"
#include "nearobj.h"

extern s32 Nearobj_count[]; /* [] for the NON_MATCHING link (outside the gp window) */

extern s32 Nearobj_target;
extern u8 Nearobj_pair_records[], Nearobj_pair_class_masks[]; /* Nearobj_pair_records: the 12-byte records of the pairing below (PS1-layout) */
extern s32 Draw_timer_last[], Draw_elapsed_pool48_or_nearobj_pick[], Draw_elapsed_pool50_or_nearobj_total[];
void Nearobj_pick_screen_centre(void);
u32 Nearobj_pick_nearest(u8 *actor); /* the PS1 address of an object, 0 for none */
#ifdef NON_MATCHING
void Nearobj_pair_collide(u32 *pi, u32 *pj, s16 *keep); /* keep: the 4 halfwords of Nearobj_pair_collide's stack slots +8..+0xE, see there */

/* Runs Nearobj_pick_screen_centre and Nearobj_pick_nearest (its result goes to Nearobj_target), then, when Nearobj_count (the record count, cleared here) is 2 or more,
 * pairs every record i with every later j: when the table Nearobj_pair_class_masks lets the class (halfword +0 >> 13) of i, shifted by the class of j,
 * set bit 7 and the high bytes of the words at +2 differ, calls Nearobj_pair_collide with the two indices (it may move them). The frame counts
 * of the two passes (VSync(1) differences) go to Draw_elapsed_pool48_or_nearobj_pick and Draw_elapsed_pool50_or_nearobj_total. The loop calls Nearobj_pair_collide at one stack depth with no other call in between, so
 * the asm's call leaves its A1 slots (+8..+0xE of its frame, written only when the first record is merged) for the next call: keep carries them through the
 * loop; at the start of a pass they hold whatever the earlier callees at that depth (VSync, Nearobj_pick_screen_centre, Nearobj_pick_nearest) left, taken as 0 here. */
void Nearobj_collide_pairs(void) {
    u32 i, j;
    u32 n;
    s16 keep[4];

    Draw_timer_last[0] = VSync(1);
    Nearobj_pick_screen_centre();
    Nearobj_target = Nearobj_pick_nearest(Player_work);
    n = Nearobj_count[0];
    Nearobj_count[0] = 0;
    if (n < 2) {
        return;
    }
    Draw_elapsed_pool48_or_nearobj_pick[0] = (VSync(1) - Draw_timer_last[0]) & 0xFFFF;
    keep[0] = keep[1] = keep[2] = keep[3] = 0;
    for (i = 0; i < n - 1; i++) {
        for (j = i + 1; j < n; j++) {
            u32 ci = *(u16 *)(Nearobj_pair_records + i * 12) >> 13; /* PS1-layout */
            u32 cj = *(u16 *)(Nearobj_pair_records + j * 12) >> 13;

            if (((Nearobj_pair_class_masks[ci] << cj) & 0x80) == 0) {
                continue;
            }
            if ((*(u32 *)(Nearobj_pair_records + 2 + i * 12) >> 24) == (*(u32 *)(Nearobj_pair_records + 2 + j * 12) >> 24)) {
                continue;
            }
            Nearobj_pair_collide(&i, &j, keep);
        }
    }
    Draw_elapsed_pool50_or_nearobj_total[0] = (VSync(1) - Draw_timer_last[0]) & 0xFFFF;
}
#else
/* The PS1 callee uses its own stack slots across calls. Only the PC passes keep explicitly. */
void Nearobj_pair_collide(u32 *pi, u32 *pj);
extern s32 Nearobj_clear_count[] __asm__("Nearobj_count");
/* PS1EXACT(M11 / M10 / P5 / FM8-R R1): pass two indices, keep the ID mask in a local, read flag halfwords and clear through a count alias. */
void Nearobj_collide_pairs(void) {
    u32 i, j;
    u32 n;
    u32 id_mask = 0xFFu << 24; /* NearRec.link holds the object ID in its top byte. */

    PS1_DRAW_TIMER_LAST() = VSync(1);
    Nearobj_pick_screen_centre();
    Nearobj_target = Nearobj_pick_nearest(Player_work);
    n = Nearobj_count[0];
    Nearobj_clear_count[0] = 0;
    if (n < 2) {
        return;
    }
    Draw_elapsed_pool48_or_nearobj_pick[0] = (VSync(1) - PS1_DRAW_TIMER_LAST()) & 0xFFFF;
    for (i = 0; i < n - 1; i++) {
        for (j = i + 1; j < n; j++) {
            u32 ci = *(u16 *)(Nearobj_pair_records + i * 12) >> 13; /* PS1-layout */
            u32 cj = *(u16 *)(Nearobj_pair_records + j * 12) >> 13;

            if (((Nearobj_pair_class_masks[ci] << cj) & 0x80) != 0
                && ((Nearobj_table[i].link ^ Nearobj_table[j].link) & id_mask) != 0) {
                Nearobj_pair_collide(&i, &j);
            }
        }
    }
    Draw_elapsed_pool50_or_nearobj_total[0] = (VSync(1) - Draw_timer_last[0]) & 0xFFFF;
}
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by the pc_functest test of this function (model and literal rows over one memory image); no match was
 * found (docs/hard-ptrorder.md). The two records i = *pi and j = *pj of Nearobj_table (the second record of a pair is the next one when the flag halfword's bits 10..9
 * are set) are two spheres whose radius is the flag halfword's low 9 bits times 4. When the boxes of the first points do not overlap by the three unsigned
 * compares, each merged record's index is advanced and the function returns. Otherwise the segments (the record and, when merged, the next one) are walked in
 * eighths: first_end_weight (steps of 8 >> the first merge bits, or 9 for no merge) along the first, second_end_weight (steps of 8 >> the second merge bits) along the second, the interpolated centres' distance
 * (each component / 8, truncating) against the interpolated radius (/ 8); the first sample with radius^2 >= distance^2 (32-bit wrapping sums, signed compare)
 * ORs the other record's top byte into the word at the object address of the record (low 23 bits of its link word), adds the other's low halfword unless
 * bit (7 - class of the other) of the third byte of the own object's G word (Nearobj_entry_value[], first_gword / second_gword) is set, and, when the link has bit 0x800000, stores at +8, +0xA, +0xC the second
 * record's centre difference (merged) or the interpolated centre (halfwords) and at +0xE 0 / 1; then the same for the first record. The interpolated centre of
 * the second half uses the weights (second_start_weight, second_end_weight) of the SECOND record's walk for the first record's two points too, as the asm does. The first record's second point
 * (first_end) lives in stack slots +8..+0xE that the asm writes only when that record is merged and never clears: when it is not merged the slots keep what the
 * previous call at the same stack depth left (Nearobj_collide_pairs's loop makes no other call between two calls), and that is read in the centre when the second
 * record is merged and second_end_weight is not 0. `keep` stands for those slots (x, y, z, w; owned by the caller for the length of one pass of its loop): loaded into first_end at
 * entry, written where the asm writes the slots (the merged branch, not on the separated return and not by a miss), so a call without a merge sees the last
 * merged one's endpoint. Its value at the first call of a pass is stack residue of the earlier callees (not reproducible: it depends on the stack use of
 * VSync, Nearobj_pick_screen_centre, Nearobj_pick_nearest): the caller passes 0. The second record's slots (+0x18..) are never read with a nonzero weight when it is not merged. */
typedef struct {
    s16 x, y, z, w;
} NearPt;

void Nearobj_pair_collide(u32 *pi, u32 *pj, s16 *keep) {
    NearPt first_start, first_end, second_start, second_end;
    u32 first_flags, second_flags, first_merge, second_merge, lim, link, first_gword, second_gword, word, cls;
    s32 first_radius, second_radius, reach, first_step, second_step, first_end_weight, second_end_weight, second_start_weight, first_start_weight, dx, dy, dz, r;
    u8 *obj;

    memcpy(&first_end, keep, sizeof(first_end));
    second_end.x = second_end.y = second_end.z = second_end.w = 0;
    first_start = *(NearPt *)&Nearobj_table[*pi];
    second_start = *(NearPt *)&Nearobj_table[*pj];
    first_flags = (u16)first_start.w;
    second_flags = (u16)second_start.w;
    first_radius = first_flags & 0x1FF;
    second_radius = second_flags & 0x1FF;
    reach = (first_radius + second_radius) * 4;
    lim = (u32)reach * 2;
    first_merge = (first_flags & 0x600) >> 9;
    second_merge = (second_flags & 0x600) >> 9;
    first_start.w = first_radius * 4;
    second_start.w = second_radius * 4;
    if (lim < (u32)(first_start.x - second_start.x + reach) || lim < (u32)(first_start.y - second_start.y + reach) || lim < (u32)(first_start.z - second_start.z + reach)) {
        if (first_merge != 0) {
            *pi += 1;
        }
        if (second_merge != 0) {
            *pj += 1;
        }
        return;
    }
    first_step = 9;
    if (first_merge != 0) {
        first_end.x = Nearobj_table[*pi + 1].x;
        first_end.y = Nearobj_table[*pi + 1].y;
        first_end.z = Nearobj_table[*pi + 1].z;
        first_end.w = (Nearobj_table[*pi + 1].flags & 0x1FF) * 4;
        keep[0] = first_end.x;
        keep[1] = first_end.y;
        keep[2] = first_end.z;
        keep[3] = first_end.w;
        first_step = 8 >> first_merge;
        *pi += 1;
    }
    second_step = 9;
    if (second_merge != 0) {
        second_end.x = Nearobj_table[*pj + 1].x;
        second_end.y = Nearobj_table[*pj + 1].y;
        second_end.z = Nearobj_table[*pj + 1].z;
        second_end.w = (Nearobj_table[*pj + 1].flags & 0x1FF) * 4;
        second_step = 8 >> second_merge;
        *pj += 1;
    }
    for (first_end_weight = 0; first_end_weight < 9; first_end_weight += first_step) {
        first_start_weight = 8 - first_end_weight;
        second_start_weight = 8;
        for (second_end_weight = 0; second_end_weight < 9; second_end_weight += second_step, second_start_weight -= second_step) {
            dx = (first_start.x * first_start_weight + first_end.x * first_end_weight - (second_start.x * second_start_weight + second_end.x * second_end_weight)) / 8;
            dy = (first_start.y * first_start_weight + first_end.y * first_end_weight - (second_start.y * second_start_weight + second_end.y * second_end_weight)) / 8;
            dz = (first_start.z * first_start_weight + first_end.z * first_end_weight - (second_start.z * second_start_weight + second_end.z * second_end_weight)) / 8;
            r = (first_start.w * first_start_weight + first_end.w * first_end_weight + second_start.w * second_start_weight + second_end.w * second_end_weight) / 8;
            if ((s32)((u32)r * (u32)r) < (s32)((u32)dx * (u32)dx + (u32)dy * (u32)dy + (u32)dz * (u32)dz)) {
                continue;
            }
            link = Nearobj_table[*pi].link;
            second_gword = Nearobj_entry_value[*pj];
            first_gword = Nearobj_entry_value[*pi];
            obj = PS1_P(u8, (link & 0x7FFFFF) + PS1_KSEG0_BASE);
            memcpy(&word, obj, 4);
            word |= second_gword & (0xFFu << 24);
            cls = Nearobj_table[*pj].flags >> 13;
            if ((s32)((first_gword & 0xFF0000) << (cls + 8)) >= 0) {
                word += second_gword & 0xFFFF;
            }
            PS1_ORDER();
            memcpy(obj, &word, 4);
            PS1_ORDER();
            if ((link & 0x800000) != 0) {
                s16 hit_pos[4];

                if (second_merge != 0) {
                    hit_pos[0] = second_start.x - second_end.x;
                    hit_pos[1] = second_start.y - second_end.y;
                    hit_pos[2] = second_start.z - second_end.z;
                    hit_pos[3] = 0;
                } else {
                    hit_pos[0] = (second_start.x * second_start_weight + second_end.x * second_end_weight) / 8;
                    hit_pos[1] = (second_start.y * second_start_weight + second_end.y * second_end_weight) / 8;
                    hit_pos[2] = (second_start.z * second_start_weight + second_end.z * second_end_weight) / 8;
                    hit_pos[3] = 1;
                }
                memcpy(obj + 8, hit_pos, 8); /* PS1-layout */
            }
            PS1_ORDER();
            link = Nearobj_table[*pj].link;
            first_gword = Nearobj_entry_value[*pi];
            second_gword = Nearobj_entry_value[*pj];
            obj = PS1_P(u8, (link & 0x7FFFFF) + PS1_KSEG0_BASE);
            memcpy(&word, obj, 4);
            word |= first_gword & (0xFFu << 24);
            cls = Nearobj_table[*pi].flags >> 13;
            if ((s32)((second_gword & 0xFF0000) << (cls + 8)) >= 0) {
                word += first_gword & 0xFFFF;
            }
            PS1_ORDER();
            memcpy(obj, &word, 4);
            PS1_ORDER();
            if ((link & 0x800000) != 0) {
                s16 hit_pos[4];

                if (first_merge != 0) {
                    hit_pos[0] = first_start.x - first_end.x;
                    hit_pos[1] = first_start.y - first_end.y;
                    hit_pos[2] = first_start.z - first_end.z;
                    hit_pos[3] = 0;
                } else {
                    hit_pos[0] = (first_start.x * second_start_weight + first_end.x * second_end_weight) / 8;
                    hit_pos[1] = (first_start.y * second_start_weight + first_end.y * second_end_weight) / 8;
                    hit_pos[2] = (first_start.z * second_start_weight + first_end.z * second_end_weight) / 8;
                    hit_pos[3] = 1;
                }
                memcpy(obj + 8, hit_pos, 8); /* PS1-layout */
            }
            return;
        }
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/nearobj_collide", Nearobj_pair_collide);
#endif

typedef struct { s16 zmax, xmin, xmax, ymin, ymax, pad; } NearobjWindow; /* per mode: depth limit, then x min / max and y min / max of the window */
PS1_LAYOUT(NearobjWindow, 12);
extern NearobjWindow Nearobj_pick_windows[];
extern s8 D_800B5320[], Player_mode8_pick_window[]; /* [] for the NON_MATCHING link (outside the gp window) */
extern u8 Nearobj_class_mask_mode0, Nearobj_class_mask_mode1;
void Nearobj_project_and_clear_vertices(void);

#define SPAD(o) MEMMAP_PTR(SCRATCHPAD(o))
#define ABS(x) ((x) < 0 ? -(x) : (x))

/* For the player record (Player_work; the loop's own test stops it after one record, as the original's does) it projects the record's position
 * (+0x14) and, over the Nearobj_count near records (joined pairs, bits 10..9 of the flag halfword, are replaced by their midpoint), keeps the two
 * records whose projection lies closest to the screen's centre column (0xA0): the first with the depth under 0x500 inside the small window
 * (x 0x83..0xBD, y 1..0xEF), the second inside the window Nearobj_pick_windows for the mode (Player_mode8_pick_window while D_800B5320 is 8) -- both deeper than the
 * player plus 0x32 and not skipped by their link record's bit 7, and the class bit from Nearobj_class_mask_mode0 / Nearobj_class_mask_mode1. Then Player_start_hit_effect is told
 * about each choice (or none) under the record's flag bits 5 and 4. The call gets the last tested point, not the kept one (as in the original). */
#ifdef NON_MATCHING
void Nearobj_pick_screen_centre(void) {
    u32 off;  /* byte offset of the player record in Player_work (0 for the one record) */
    s8 *flp;  /* that record's flag byte f174: the loop's second walker, as in the asm */
    u32 n;
    s32 mode;
    s32 zbase, zcur, bestA, bestB, idxA, idxB;
    u32 j;
    u8 cls;
    SVECTOR unused[4]; /* never read or written: the original's frame has these 0x20 bytes below sxy */
    s16 sxy[2];
    SVECTOR keepA, keepB, cur;

    Nearobj_project_and_clear_vertices();
    n = Nearobj_count[0]; /* after the call, as the asm: it zeroes the two words at +0xBC / +0xC0 of the marked objects (the counter can be one) */
    if (D_800B5320[0] == 8) {
        mode = Player_mode8_pick_window[0];
    } else {
        mode = 0;
    }
    flp = (s8 *)&((PL_WORK *)Player_work)->f174;
    off = 0;
    do {
        if (((PL_WORK *)(Player_work + off))->f00 & 1) { /* PS1-layout: Player_work's record at byte offset off */
            bestB = 0x7FFFFFFF;
            bestA = 0x7FFFFFFF;
            idxB = -1;
            idxA = -1;
            gte_ctc2_rt(SPAD(0x08));
            gte_ctc2_tr(SPAD(0x08));
            if (flp != (s8 *)&((PL_WORK *)Player_work)->f174) {
                cls = Nearobj_class_mask_mode1;
            } else {
                cls = Nearobj_class_mask_mode0;
            }
            gte_ldv0(&((PL_WORK *)(Player_work + off))->pos); /* PS1-layout: as above */
            gte_ld_wait();
            gte_rtps();
            gte_mfc2_sz3q(&zbase);
            zbase += 0x32;
            j = 0;
            if (n != 0) {
                do {
                    u16 *fp = &Nearobj_table[j].flags; /* D7: the asm holds &flags in a register; the halfword is unsigned */
                    if ((((u32)cls << (*fp >> 13)) & 0x80) != 0) {
                        if ((Nearobj_table[j].flags & 0x600) != 0) {
                            cur.vx = (Nearobj_table[j].x + Nearobj_table[j + 1].x) >> 1;
                            cur.vy = (Nearobj_table[j].y + Nearobj_table[j + 1].y) >> 1;
                            cur.vz = (Nearobj_table[j].z + Nearobj_table[j + 1].z) >> 1;
                            j++;
                        } else {
                            cur = *(SVECTOR *)&Nearobj_table[j];
                        }
                        if (((PS1_KUSEG_P(u32, Nearobj_table[j].link & 0x7FFFFF)[1]) & 0x80) == 0) { /* PS1-layout: the link record's word +4 */
                            gte_ldv0(&cur);
                            gte_ld_wait();
                            gte_rtps();
                            gte_mfc2_sz3q(&zcur);
                            gte_swc2(14, sxy, 0);
                            if (zcur > zbase && zcur < 0x500 && (u32)((u16)sxy[0] - 0x83) < 0x3B && (u32)((u16)sxy[1] - 1) < 0xEF) {
                                if (ABS(0xA0 - bestA) > ABS(0xA0 - sxy[0])) {
                                    idxA = j;
                                    bestA = sxy[0];
                                    keepA = cur;
                                }
                            }
                            if (zcur > zbase && zcur < Nearobj_pick_windows[mode].zmax && sxy[0] > Nearobj_pick_windows[mode].xmin && sxy[0] < Nearobj_pick_windows[mode].xmax && sxy[1] > Nearobj_pick_windows[mode].ymin && sxy[1] < Nearobj_pick_windows[mode].ymax) {
                                if (ABS(0xA0 - bestB) > ABS(0xA0 - sxy[0])) {
                                    idxB = j;
                                    bestB = sxy[0];
                                    keepB = cur;
                                }
                            }
                        }
                    }
                    j++;
                } while (j < n);
            }
            if (idxA >= 0) {
                s32 pad_after[2]; /* frame-pad: 8 unused bytes, only for the original's frame */
                if (*flp & 0x20) {
                    Player_start_hit_effect(&cur, 1, Player_work + off /* PS1-layout */, idxA, 0);
                }
            } else if (*flp & 0x20) {
                Player_start_hit_effect(&cur, 0, Player_work + off /* PS1-layout */, -1, 0);
            }
            if (idxB >= 0) {
                if (*flp & 0x10) {
                    Player_start_hit_effect(&cur, 1, Player_work + off /* PS1-layout */, idxB, 1);
                }
            } else if (*flp & 0x10) {
                Player_start_hit_effect(&cur, 0, Player_work + off /* PS1-layout */, -1, 1);
            }
        }
        flp += sizeof(PL_WORK);
        off += sizeof(PL_WORK);
    } while (flp == (s8 *)&((PL_WORK *)Player_work)->f174);
}
#else
extern PL_WORK Player_work_arr[] __asm__("Player_work");
/* PS1EXACT(FM8-R R1 / D7): index a typed player alias and keep the one-use flags pointer and frame padding. */
void Nearobj_pick_screen_centre(void) {
    u32 i;
    u32 n;
    s32 mode;
    s32 zbase, zcur, bestA, bestB, idxA, idxB;
    u32 j;
    u8 cls;
    SVECTOR unused[4]; /* never read or written: the original's frame has these 0x20 bytes below sxy */
    s16 sxy[2];
    SVECTOR keepA, keepB, cur;

    Nearobj_project_and_clear_vertices();
    n = Nearobj_count[0]; /* after the call, as the asm: it zeroes the two words at +0xBC / +0xC0 of the marked objects (the counter can be one) */
    if (D_800B5320[0] == 8) {
        mode = Player_mode8_pick_window[0];
    } else {
        mode = 0;
    }
    for (i = 0; i < 1; i++) {
        if (Player_work_arr[i].f00 & 1) {
            bestB = 0x7FFFFFFF;
            bestA = 0x7FFFFFFF;
            idxB = -1;
            idxA = -1;
            gte_ctc2_rt(SPAD(0x08));
            gte_ctc2_tr(SPAD(0x08));
            if (i != 0) {
                cls = Nearobj_class_mask_mode1;
            } else {
                cls = Nearobj_class_mask_mode0;
            }
            gte_ldv0(&Player_work_arr[i].pos);
            gte_ld_wait();
            gte_rtps();
            gte_mfc2_sz3q(&zbase);
            zbase += 0x32;
            j = 0;
            if (n != 0) {
                do {
                    u16 *fp = &Nearobj_table[j].flags; /* D7: the asm holds &flags in a register; the halfword is unsigned */
                    if ((((u32)cls << (*fp >> 13)) & 0x80) != 0) {
                        if ((Nearobj_table[j].flags & 0x600) != 0) {
                            cur.vx = (Nearobj_table[j].x + Nearobj_table[j + 1].x) >> 1;
                            cur.vy = (Nearobj_table[j].y + Nearobj_table[j + 1].y) >> 1;
                            cur.vz = (Nearobj_table[j].z + Nearobj_table[j + 1].z) >> 1;
                            j++;
                        } else {
                            cur = *(SVECTOR *)&Nearobj_table[j];
                        }
                        if (((PS1_KUSEG_P(u32, Nearobj_table[j].link & 0x7FFFFF)[1]) & 0x80) == 0) { /* PS1-layout: the link record's word +4 */
                            gte_ldv0(&cur);
                            gte_ld_wait();
                            gte_rtps();
                            gte_mfc2_sz3q(&zcur);
                            gte_swc2(14, sxy, 0);
                            if (zcur > zbase && zcur < 0x500 && (u32)((u16)sxy[0] - 0x83) < 0x3B && (u32)((u16)sxy[1] - 1) < 0xEF) {
                                if (ABS(0xA0 - bestA) > ABS(0xA0 - sxy[0])) {
                                    idxA = j;
                                    bestA = sxy[0];
                                    keepA = cur;
                                }
                            }
                            if (zcur > zbase && zcur < Nearobj_pick_windows[mode].zmax && sxy[0] > Nearobj_pick_windows[mode].xmin && sxy[0] < Nearobj_pick_windows[mode].xmax && sxy[1] > Nearobj_pick_windows[mode].ymin && sxy[1] < Nearobj_pick_windows[mode].ymax) {
                                if (ABS(0xA0 - bestB) > ABS(0xA0 - sxy[0])) {
                                    idxB = j;
                                    bestB = sxy[0];
                                    keepB = cur;
                                }
                            }
                        }
                    }
                    j++;
                } while (j < n);
            }
            if (idxA >= 0) {
                s32 pad_after[2]; /* frame-pad: 8 unused bytes, only for the original's frame */
                if (Player_work_arr[i].f174 & 0x20) {
                    Player_start_hit_effect(&cur, 1, (u8 *)&Player_work_arr[i], idxA, 0);
                }
            } else if (Player_work_arr[i].f174 & 0x20) {
                Player_start_hit_effect(&cur, 0, (u8 *)&Player_work_arr[i], -1, 0);
            }
            if (idxB >= 0) {
                if (Player_work_arr[i].f174 & 0x10) {
                    Player_start_hit_effect(&cur, 1, (u8 *)&Player_work_arr[i], idxB, 1);
                }
            } else if (Player_work_arr[i].f174 & 0x10) {
                Player_start_hit_effect(&cur, 0, (u8 *)&Player_work_arr[i], -1, 1);
            }
        }
    }
}
#endif
#undef SPAD
#undef ABS
